// Akkubetrieb mit Deep Sleep. Schlafstrom, Pin-Pegel und Light Sleep nach den Messungen
// aus esp32c6-epaper-weather-calendar (docs/hardware.md).
#ifdef AKKU_BETRIEB

#include "akku.h"

#include <Preferences.h>
#include <SPI.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_sntp.h>
#include <time.h>

#include "ansicht.h"
#include "openmeteo.h"
#include "panel.h"

// Seengreat ESP32-C6: Akku ueber Teiler 1:2 an GPIO0, gruene LED an GPIO8 (LOW = an)
static constexpr int PIN_AKKU = 0;
static constexpr int PIN_LED = 8;
static constexpr float AKKU_TEILER = 2.0f;
static constexpr float AKKU_LEER_V = 3.30f;    // darunter: Bild "Akku leer", schlafen ohne Timer
static constexpr float AKKU_WARN_V = 3.50f;    // darunter rot
static constexpr float AKKU_VOLL_V = 4.15f;
static constexpr float AKKU_USB_AB_V = 4.25f;  // darueber: kein Akku, Versorgung ueber USB

static constexpr uint32_t RETRY_MIN = 30;      // nach Fehler erneut
static constexpr uint32_t MAGIC = 0x57455431;

// Bleibt im Deep Sleep erhalten (RTC-Speicher), wird beim Einschalten neu angelegt
struct RtcZustand {
    uint32_t magic;
    uint8_t fehler;          // Fehler in Folge
    uint32_t inhalt;         // Pruefsumme des zuletzt gezeichneten Inhalts, 0 = neu zeichnen
    time_t geplant;          // Termin, fuer den zuletzt schlafen gelegt wurde
    uint8_t panelTyp;        // erkanntes Panel, 0 = beim naechsten Mal erkennen
    uint32_t chipId;
    int16_t reinigungTag;    // tm_yday der letzten Reinigung
    bool leerAngezeigt;      // Bild "Akku leer" steht schon
    bool wlanGemerkt;        // Kanal und BSSID gueltig
    uint8_t bssid[6];
    int32_t kanal;
};
RTC_DATA_ATTR static RtcZustand rtc;

static void rtcPruefen() {
    if (rtc.magic == MAGIC) return;
    memset(&rtc, 0, sizeof rtc);
    rtc.magic = MAGIC;
    rtc.reinigungTag = -1;
}

// ---------- Fehlerprotokoll --------------------------------------------------------
// Die letzten Fehler beim Abruf, sichtbar nach Reset auf der Statusseite. Arbeitskopie im
// RTC-Speicher (RTC_NOINIT_ATTR, nach dem Einschalten steht darin Zufall, darum Pruefsumme),
// dazu eine Kopie im NVS: Die Reset-Taste zieht CHIP_EN auf LOW, das loescht auch den
// RTC-Speicher. Geschrieben wird nur bei einem Abruf, gut 20-mal am Tag.

static constexpr int PROT_EINTRAEGE = 5;
struct Protokoll {
    uint32_t magic;
    uint32_t pruef;
    time_t seit;                          // erster Abruf mit gueltiger Uhrzeit
    uint32_t abrufe, fehler;
    uint8_t pos;                          // naechster Eintrag
    char eintrag[PROT_EINTRAEGE][72];     // "24.11. 16:00 Wetter: ..."
};
RTC_NOINIT_ATTR static Protokoll prot;

static uint32_t protPruefsumme() {
    const uint8_t *b = (const uint8_t *)&prot + offsetof(Protokoll, seit);
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < sizeof prot - offsetof(Protokoll, seit); i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

static bool protGueltig() {
    return prot.magic == MAGIC && prot.pruef == protPruefsumme() && prot.pos < PROT_EINTRAEGE;
}

static void protSpeichern() {
    prot.pruef = protPruefsumme();
    Preferences p;
    if (p.begin("prot", false)) {
        p.putBytes("p", &prot, sizeof prot);
        p.end();
    }
}

static void protPruefen() {
    if (protGueltig()) return;
    Preferences p;
    if (p.begin("prot", true)) {
        const bool gelesen = p.getBytes("p", &prot, sizeof prot) == sizeof prot;
        p.end();
        if (gelesen && protGueltig()) return;
    }
    memset(&prot, 0, sizeof prot);
    prot.magic = MAGIC;
    prot.pruef = protPruefsumme();
}

static void protAbruf() {
    if (!prot.seit && time(nullptr) > 1700000000) prot.seit = time(nullptr);
    prot.abrufe++;
    protSpeichern();
}

static void protFehler(const String &text) {
    char *e = prot.eintrag[prot.pos];
    const time_t nun = time(nullptr);
    struct tm z;
    size_t n = 0;
    if (nun > 1700000000 && localtime_r(&nun, &z)) n = strftime(e, sizeof prot.eintrag[0], "%d.%m. %H:%M ", &z);
    snprintf(e + n, sizeof prot.eintrag[0] - n, "%s", text.c_str());
    prot.pos = (prot.pos + 1) % PROT_EINTRAEGE;
    prot.fehler++;
    protSpeichern();
}

void akkuProtokoll(JsonObject st) {
    protPruefen();
    char s[64];
    if (prot.seit) {
        struct tm z;
        localtime_r(&prot.seit, &z);
        char d[16];
        strftime(d, sizeof d, "%d.%m. %H:%M", &z);
        snprintf(s, sizeof s, tr("%lu von %lu Abrufen seit %s", "%lu of %lu fetches since %s"), (unsigned long)prot.fehler, (unsigned long)prot.abrufe, d);
    } else {
        snprintf(s, sizeof s, tr("%lu von %lu Abrufen", "%lu of %lu fetches"), (unsigned long)prot.fehler, (unsigned long)prot.abrufe);
    }
    st["abrufFehler"] = s;
    JsonArray a = st["abrufFehlerListe"].to<JsonArray>();
    for (int i = 1; i <= PROT_EINTRAEGE; i++) {   // neuester zuerst
        const char *e = prot.eintrag[(prot.pos + PROT_EINTRAEGE - i) % PROT_EINTRAEGE];
        if (*e) a.add(e);
    }
}

void akkuProtokollAusgeben() {
    JsonDocument d;
    akkuProtokoll(d.to<JsonObject>());
    Serial.printf("Abruf-Fehler im Akkubetrieb: %s\n", d["abrufFehler"].as<const char *>());
    for (const char *e : d["abrufFehlerListe"].as<JsonArray>()) Serial.printf("  %s\n", e);
}

// ---------- Akku -------------------------------------------------------------

AkkuStand akkuMessen() {
    uint32_t summe = 0;
    for (int i = 0; i < 16; i++) summe += analogReadMilliVolts(PIN_AKKU);
    AkkuStand a;
    a.volt = summe / 16.0f / 1000.0f * AKKU_TEILER;
    if (a.volt >= AKKU_USB_AB_V) {
        a.prozent = -1;
        a.warnung = a.leer = false;
        return a;
    }
    float p = (a.volt - AKKU_LEER_V) / (AKKU_VOLL_V - AKKU_LEER_V) * 100.0f;
    p = constrain(p, 0.0f, 100.0f);
    a.prozent = (int)lroundf(p / 5.0f) * 5;   // 5er-Schritte, damit nicht jedes Prozent neu zeichnet
    a.warnung = a.volt < AKKU_WARN_V;
    a.leer = a.volt < AKKU_LEER_V;
    return a;
}

String akkuText(const AkkuStand &a) {
    if (a.prozent < 0) return "USB";
    return tr("Akku ", "Battery ") + String(a.prozent) + " %";
}

// ---------- Schlaf -------------------------------------------------------------

void akkuStart() {
    rtcPruefen();
    protPruefen();
    // Hold aus dem letzten Deep Sleep loesen, sonst lassen sich Panel und LED nicht ansteuern
    EpdPins p = boardPins();
    for (int pin : {(int)p.cs, (int)p.rst, (int)p.dc, PIN_LED}) gpio_hold_dis((gpio_num_t)pin);
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, HIGH);   // LED aus
    analogReadResolution(12);
}

bool akkuTimerWeckruf() { return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER; }

static void wlanAus() {
    if (WiFi.getMode() == WIFI_OFF) return;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}

// Ein Befehl mit einem Datenbyte per Bit-Bang (SPI ist dann schon beendet)
static void panelBefehl(const EpdPins &p, uint8_t cmd, uint8_t daten) {
    for (int pin : {(int)p.cs, (int)p.dc, (int)p.sck, (int)p.din}) pinMode(pin, OUTPUT);
    auto sende = [&](uint8_t v) {
        for (int b = 7; b >= 0; b--) {
            digitalWrite(p.sck, LOW);
            digitalWrite(p.din, (v >> b) & 1);
            delayMicroseconds(1);
            digitalWrite(p.sck, HIGH);
            delayMicroseconds(1);
        }
        digitalWrite(p.sck, LOW);
    };
    digitalWrite(p.cs, LOW);
    digitalWrite(p.dc, LOW);
    sende(cmd);
    digitalWrite(p.dc, HIGH);
    sende(daten);
    digitalWrite(p.cs, HIGH);
    delay(5);
}

void tiefschlaf(uint64_t sekunden) {
    wlanAus();
    if (sekunden) Serial.printf("Deep Sleep fuer %llu s (%.1f h)\n", sekunden, sekunden / 3600.0);
    else Serial.println("Deep Sleep ohne Timer, Reset weckt");
    Serial.flush();

    // Pins fuer niedrigen, stabilen Schlafstrom:
    // Das Panel bekommt den Deep-Sleep-Befehl 07 A5. Nach powerOff() ist der Controller
    // durch den Reset-Puls wieder wach. PPK2 am 23.11.2026, 5,65" mit Timer, Median:
    // alle Pins HIGH ohne Befehl 1121 uA, RST LOW 336 uA, alle LOW 334 uA, Befehl 131 uA.
    // Danach MOSI/SCK/BUSY hochohmig (MOSI/SCK ziehen die Pull-ups des SD-Slots hoch, BUSY
    // haelt das Panel LOW). CS, RST, DC und LED per Hold auf HIGH: keine schwebenden
    // Eingaenge, kein Reset, LED aus.
    SPI.end();
    EpdPins p = boardPins();
    panelBefehl(p, 0x07, 0xA5);
    for (int pin : {(int)p.din, (int)p.sck, (int)p.busy}) pinMode(pin, INPUT);
    for (int pin : {(int)p.cs, (int)p.rst, (int)p.dc, PIN_LED}) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, HIGH);
        gpio_hold_en((gpio_num_t)pin);
    }
    if (sekunden) esp_sleep_enable_timer_wakeup(sekunden * 1000000ULL);
    esp_deep_sleep_start();
}

// Light Sleep, solange das Panel BUSY (LOW) meldet, hoechstens 1 s. CS, RST und DC
// bleiben dabei fest, damit der Refresh nicht gestoert wird.
static EpdPins schlafPins;

static void busySchlaf(void *) {
    const EpdPins &p = schlafPins;
    const gpio_num_t busy = (gpio_num_t)p.busy;
    for (int pin : {(int)p.cs, (int)p.rst, (int)p.dc}) gpio_hold_en((gpio_num_t)pin);
    gpio_sleep_set_direction(busy, GPIO_MODE_INPUT);
    gpio_sleep_set_pull_mode(busy, GPIO_PULLUP_ONLY);
    gpio_wakeup_enable(busy, GPIO_INTR_HIGH_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    esp_sleep_enable_timer_wakeup(1000000);
    esp_light_sleep_start();
    for (int pin : {(int)p.cs, (int)p.rst, (int)p.dc}) gpio_hold_dis((gpio_num_t)pin);
}

static void lightSleepAufraeumen() {
    gpio_wakeup_disable((gpio_num_t)schlafPins.busy);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
}

static bool zeigen(Panel *panel, const char *was) {
    Serial.flush();
    uint32_t t0 = millis();
    bool ok = panel->display();
    Serial.printf("%s: %s, Refresh %lu ms, gesamt %lu ms\n", was, ok ? "ok" : "BUSY-Timeout",
                  (unsigned long)panel->lastRefreshMs(), (unsigned long)(millis() - t0));
    return ok;
}

// ---------- Zeitplan -------------------------------------------------------------
// Die Schlaf-Uhr (RC-Oszillator) geht um etwa 0,7 % vor: nach 7 h Nachtpause wacht das
// Board einige Minuten zu frueh auf. Liegt der geplante Termin hoechstens 30 min in der
// Zukunft, gilt dieses Aufwachen als der Termin, sonst kaeme kurz darauf ein zweites.

static time_t terminBasis(time_t nun) {
    if (akkuTimerWeckruf() && rtc.geplant > nun && rtc.geplant - nun <= 30 * 60) return rtc.geplant;
    return nun;
}

// Sekunden bis zum naechsten Termin nach 'basis': aktivVon..aktivBis Uhr alle 'intervall' Minuten
static uint64_t sekundenBisTermin(const Einstellungen &cfg, time_t nun, time_t basis) {
    struct tm b;
    localtime_r(&basis, &b);
    const time_t fruehestens = basis + 60;
    time_t best = 0;
    for (int tag = 0; tag <= 1; tag++) {
        for (int m = cfg.aktivVon * 60; m <= cfg.aktivBis * 60; m += cfg.intervall) {
            struct tm k = b;
            k.tm_mday += tag;
            k.tm_hour = m / 60;
            k.tm_min = m % 60;
            k.tm_sec = 0;
            k.tm_isdst = -1;
            time_t kt = mktime(&k);
            if (kt >= fruehestens && (best == 0 || kt < best)) best = kt;
        }
    }
    rtc.geplant = best;
    struct tm z;
    localtime_r(&best, &z);
    Serial.printf("Naechster Termin %02d:%02d\n", z.tm_hour, z.tm_min);
    return best > nun ? (uint64_t)(best - nun) : 60;
}

// ---------- WLAN und Uhrzeit ---------------------------------------------------------

static bool warteAufWlan(uint32_t ms) {
    for (uint32_t t0 = millis(); millis() - t0 < ms; delay(50))
        if (WiFi.status() == WL_CONNECTED) return true;
    return false;
}

// Mit gemerktem Kanal und BSSID entfaellt die Suche nach dem Netz
static const char *wlanGrund = "";
static bool wlanVerbinden(const Einstellungen &cfg) {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    const uint32_t t0 = millis();
    bool ok = false;
    if (rtc.wlanGemerkt) {
        WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str(), rtc.kanal, rtc.bssid);
        ok = warteAufWlan(8000);
        if (!ok) WiFi.disconnect();
    }
    if (!ok) {
        WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
        ok = warteAufWlan(15000);
    }
    if (!ok) {
        rtc.wlanGemerkt = false;
        wlanGrund = WiFi.status() == WL_NO_SSID_AVAIL   ? tr(" (nicht gefunden)", " (not found)")
                    : WiFi.status() == WL_CONNECT_FAILED ? tr(" (Anmeldung abgelehnt)", " (login rejected)")
                                                         : tr(" (keine Antwort)", " (no response)");
        return false;
    }
    memcpy(rtc.bssid, WiFi.BSSID(), 6);
    rtc.kanal = WiFi.channel();
    rtc.wlanGemerkt = true;
    Serial.printf("WLAN nach %lu ms, Kanal %ld, RSSI %d dBm\n", (unsigned long)(millis() - t0),
                  (long)rtc.kanal, WiFi.RSSI());
    return true;
}

// Die Systemuhr laeuft im Deep Sleep weiter, aber ungenau. Darum auf NTP warten.
static bool zeitHolen(const Einstellungen &cfg, struct tm &t) {
    const time_t vorher = time(nullptr);
    const uint32_t t0 = millis();
    sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
    configTzTime(posixZone(cfg.zone), "pool.ntp.org", "time.nist.gov");
    while (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED && millis() - t0 < 10000) delay(20);
    if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
        if (vorher > 1700000000)
            Serial.printf("NTP: Uhr ging %ld s vor\n", (long)(vorher + (millis() - t0) / 1000) - (long)time(nullptr));
    } else {
        Serial.println("NTP nicht erreicht, nutze die Schlaf-Uhr");
    }
    return getLocalTime(&t, 1000) && t.tm_year > 2024 - 1900;
}

// ---------- Inhalt -------------------------------------------------------------
// Pruefsumme ueber alles, was angezeigt wird, ohne die Uhrzeit der Aktualisierung

static uint32_t fnv(uint32_t h, int32_t v) {
    for (int i = 0; i < 4; i++) {
        h ^= (uint8_t)(v >> (8 * i));
        h *= 16777619u;
    }
    return h;
}

static uint32_t fnv(uint32_t h, const char *s) {
    for (; *s; s++) {
        h ^= (uint8_t)*s;
        h *= 16777619u;
    }
    return h;
}

static int32_t r10(float v) { return isnan(v) ? INT32_MIN : (int32_t)lroundf(v * 10); }

static uint32_t inhaltPruefsumme(const Wetter &w, const struct tm &t, const Einstellungen &cfg, const AkkuStand &a) {
    uint32_t h = 2166136261u;
    h = fnv(h, cfg.ort.c_str());
    h = fnv(h, cfg.sprache);
    h = fnv(h, t.tm_yday);
    h = fnv(h, a.prozent);
    h = fnv(h, a.warnung);
    h = fnv(h, r10(w.temp));
    h = fnv(h, r10(w.gefuehlt));
    h = fnv(h, w.feuchte);
    h = fnv(h, w.code);
    h = fnv(h, w.tag);
    h = fnv(h, lroundf(w.wind));
    h = fnv(h, lroundf(w.boeen));
    h = fnv(h, w.windRichtung / 45);
    h = fnv(h, w.nh);
    for (int i = 0; i < w.nh; i++) {
        h = fnv(h, r10(w.hTemp[i]));
        h = fnv(h, r10(w.hRegen[i]));
        h = fnv(h, w.hStunde[i]);
    }
    h = fnv(h, w.nd);
    for (int i = 0; i < w.nd; i++) {
        h = fnv(h, w.dCode[i]);
        h = fnv(h, w.dRisiko[i]);
        h = fnv(h, lroundf(w.dMax[i]));
        h = fnv(h, lroundf(w.dMin[i]));
        h = fnv(h, r10(w.dRegen[i]));
        h = fnv(h, lroundf(w.dUv[i]));
        h = fnv(h, w.dAufgang[i]);
        h = fnv(h, w.dUntergang[i]);
    }
    return h ? h : 1;   // 0 heisst "neu zeichnen"
}

// ---------- Zyklus -------------------------------------------------------------

static Wetter wetter;

void akkuZyklus(Einstellungen &cfg) {
    setenv("TZ", posixZone(cfg.zone), 1);
    tzset();
    const AkkuStand akku = akkuMessen();
    Serial.printf("Weckruf per Timer, %s (%.2f V), Fehler in Folge %u\n", akkuText(akku).c_str(), akku.volt, rtc.fehler);

    // Panel: Einstellung, sonst gemerkt, sonst erkennen
    schlafPins = boardPins();
    PanelTyp typ = cfg.panel ? (PanelTyp)cfg.panel : (PanelTyp)rtc.panelTyp;
    if (typ == PanelTyp::Keins) {
        for (int i = 0; i < 3 && typ == PanelTyp::Keins; i++) {
            rtc.chipId = leseChipId(schlafPins);
            typ = panelAusChipId(rtc.chipId);
        }
        rtc.panelTyp = (uint8_t)typ;
    }
    Panel *panel = erzeugePanel(typ, schlafPins);
    if (panel && !panel->begin()) {
        Serial.println(panel->idOk() ? "Panel: kein Speicher oder OTP nicht lesbar"
                                     : "Panel: Chip-ID passt nicht, kein Bildaufbau");
        delete panel;
        panel = nullptr;
        rtc.panelTyp = 0;
    }
    if (!panel) {
        Serial.println("Kein Panel, neuer Versuch spaeter");
        protFehler("Kein Panel");
        rtc.geplant = 0;
        tiefschlaf(RETRY_MIN * 60ULL);
    }
    Adafruit_GFX &g = panel->gfx();
    g.setRotation(panelRotation(typ, cfg.drehen));
    ansichtMitGelb(panelMitGelb(typ));
    panel->setTemperature(cfg.panelTemp);
    // Beim 5,81" kein Light Sleep waehrend des Refresh: ein kurzer BUSY-Puls weckte den
    // ESP, der Refresh brach mittendrin ab (SesEpaper bis 2.1.0), danach fiel das Testpanel
    // aus. Bis das geklaert ist, wartet der ESP hier wach.
    if (typ != PanelTyp::P581) panel->setBusyCallback(busySchlaf, nullptr);
    const String ort = ortName(cfg);

    // Akku leer: einmal Hinweis zeichnen, dann ohne Timer schlafen (Reset weckt)
    if (akku.leer) {
        if (!rtc.leerAngezeigt) {
            char s[32];
            snprintf(s, sizeof s, tr("Akku leer (%.2f V)", "Battery empty (%.2f V)"), akku.volt);
            if (!englisch())
                for (char *c = s; *c; c++) if (*c == '.') *c = ',';
            zeichneFehler(g, ort.c_str(), s, tr("Bitte laden, danach Reset drücken", "Please charge, then press Reset"),
                          tr("Wetterstation pausiert", "Weather station paused"));
            zeigen(panel, "Akku leer");
            rtc.leerAngezeigt = true;
            rtc.inhalt = 0;
        }
        tiefschlaf(0);
    }
    rtc.leerAngezeigt = false;

    // Daten holen, danach sofort Funk aus (zieht sonst waehrend des Refresh Strom)
    String fehler;
    struct tm t;
    protAbruf();
    if (!wlanVerbinden(cfg)) fehler = tr("WLAN \"", "Wi-Fi \"") + cfg.ssid + tr("\" nicht erreichbar", "\" unreachable") + wlanGrund;
    else if (!zeitHolen(cfg, t)) fehler = tr("Keine Uhrzeit (NTP)", "No time (NTP)");
    else if (!holeWetter(wetter, cfg, fehler)) fehler = tr("Wetter: ", "Weather: ") + fehler;
    wlanAus();

    // Bei einzelnen Aussetzern bleibt das alte Bild stehen, Meldung erst beim 3. Fehler
    if (fehler.length()) {
        Serial.println(fehler);
        protFehler(fehler);
        if (++rtc.fehler >= 3) {
            zeichneFehler(g, ort.c_str(), fehler.c_str(), tr("Neuer Versuch alle 30 Minuten. Einstellungen: Reset drücken",
                                                                  "Retrying every 30 minutes. Settings: press Reset"));
            zeigen(panel, "Fehlerbild");
            rtc.inhalt = 0;
        }
        lightSleepAufraeumen();
        rtc.geplant = 0;
        tiefschlaf(RETRY_MIN * 60ULL);
    }
    rtc.fehler = 0;

    const time_t nun = time(nullptr);
    const time_t basis = terminBasis(nun);
    if (basis != nun) Serial.printf("%ld s vor dem Termin aufgewacht\n", (long)(basis - nun));

    // Reinigung einmal pro Woche: sonntags beim ersten Termin ab der eingestellten Stunde
    if (cfg.reinigung >= 0 && t.tm_wday == 0 && t.tm_hour >= cfg.reinigung && rtc.reinigungTag != t.tm_yday) {
        rtc.reinigungTag = t.tm_yday;
        g.fillScreen(EPD_BLACK); zeigen(panel, "Reinigung schwarz");
        g.fillScreen(EPD_RED);   zeigen(panel, "Reinigung rot");
        if (panelMitGelb(typ)) { g.fillScreen(EPD_YELLOW); zeigen(panel, "Reinigung gelb"); }
        g.fillScreen(EPD_WHITE); zeigen(panel, "Reinigung weiss");
        rtc.inhalt = 0;
    }

    // Nur neu zeichnen, wenn sich der Inhalt geaendert hat
    const uint32_t inhalt = inhaltPruefsumme(wetter, t, cfg, akku);
    if (inhalt != rtc.inhalt) {
        // mit Akku Symbol und Prozent, an USB nur "USB"
        zeichneWetter(g, wetter, t, ort.c_str(), akku.prozent < 0 ? "USB" : "", akku.warnung, akku.prozent);
        if (zeigen(panel, "Wetter")) rtc.inhalt = inhalt;
        else protFehler("Panel: BUSY-Timeout");
    } else {
        Serial.println("Inhalt unveraendert, Panel bleibt wie es ist");
    }
    lightSleepAufraeumen();
    Serial.printf("Wach %lu ms\n", (unsigned long)millis());
    tiefschlaf(sekundenBisTermin(cfg, nun, basis));
}

void akkuSchlafen(const Einstellungen &cfg, bool neuZeichnen) {
    if (neuZeichnen) rtc.inhalt = 0;
    rtc.fehler = 0;
    rtc.panelTyp = 0;   // nach Reset ggf. anderes Panel oder andere Einstellung
    if (!cfg.hatWlan() || !cfg.hatOrt()) tiefschlaf(0);
    setenv("TZ", posixZone(cfg.zone), 1);
    tzset();
    const time_t nun = time(nullptr);
    if (nun < 1700000000) {   // Uhrzeit unbekannt: der naechste Weckruf holt sie
        rtc.geplant = 0;
        tiefschlaf(RETRY_MIN * 60ULL);
    }
    tiefschlaf(sekundenBisTermin(cfg, nun, nun));
}

#endif

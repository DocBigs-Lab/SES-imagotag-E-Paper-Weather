// SPDX-License-Identifier: MIT
// Wetterstation mit Open-Meteo fuer die SES-imagotag-BWR-Panels 7,4", 5,65" und 4,2".
// Panel wird per Chip-ID erkannt, alle Einstellungen ueber die Weboberflaeche.
//
// Einrichtungs-WLAN "Wetterstation-XXXX" oeffnet sich, wenn noch nichts eingerichtet ist,
// das WLAN nicht erreichbar ist, die BOOT-Taste 3 s gehalten wird oder das Board
// dreimal kurz hintereinander neu gestartet wird (Reset-Taste oder Strom).
//
// Serieller Monitor (115200): u = sofort aktualisieren, c = Reinigung, p = Einrichtungs-WLAN,
// i = Info, r = Neustart, s = Deep Sleep bis Reset (nur Akku-Build, zum Messen)
//
// Akku-Build (-DAKKU_BETRIEB, Seengreat C6): Aufwachen per Timer laeuft komplett in
// akkuZyklus() und endet im Deep Sleep. Nach Reset oder Einschalten startet die Station wie
// hier beschrieben und geht nach 2 Minuten ohne Zugriff auf die Weboberflaeche schlafen.
#include <Arduino.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_system.h>
#include <time.h>

#include "ansicht.h"
#include "einstellungen.h"
#include "openmeteo.h"
#include "panel.h"
#include "portal.h"
#ifdef AKKU_BETRIEB
#include "akku.h"
#endif

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

#if defined(BOARD_SEENGREAT_C6)
static constexpr int PIN_TASTE = 9;   // BOOT
#else
static constexpr int PIN_TASTE = 0;   // BOOT
#endif

static constexpr uint32_t RETRY_S = 300;           // nach Fehler erneut
static constexpr uint32_t AP_NACHLAUF_MS = 120000; // AP schliessen nach 2 min ohne Geraet
static constexpr uint32_t AP_NACHLAUF_PHYSISCH_MS = 600000;
static constexpr uint32_t WLAN_WEG_MS = 300000;    // nach 5 min ohne WLAN den AP oeffnen
#ifdef AKKU_BETRIEB
static constexpr uint32_t WACH_MS = 120000;           // Wachfenster nach Reset ohne Zugriff
static constexpr uint32_t WACH_UNEINGERICHTET_MS = 900000;   // ohne WLAN/Ort, dann ohne Timer
#endif

static Einstellungen cfg;
static Panel *panel = nullptr;
static PanelTyp erkannt = PanelTyp::Keins;
static uint32_t chipId = 0;
static char hostname[32];
static char erkanntText[64];

static Wetter wetter;
static time_t naechstes = 0, letzteAnzeige = 0;
static int letzteReinigung = -1;    // tm_yday
static bool sofort = false;         // so bald wie moeglich aktualisieren
static String letzterFehler;
static const char *panelFehler = nullptr;   // Grund, wenn beim Start kein Panel angelegt wurde
static uint8_t offen = 0;           // Auftraege aus der Weboberflaeche

enum class Bild : uint8_t { Keins, Wetter, Fehler, Einrichtung };
static Bild bild = Bild::Keins;
static String einrichtungGrund;
static Sprache einrichtungSprache;  // Sprache, in der einrichtungGrund verfasst ist
static bool einrichtungZeigen = false;

// Stoerung: seit wann keine neuen Daten kommen (WLAN weg oder Abruf fehlgeschlagen).
// Stufe 1: rote Zeile in der Fusszeile, Stufe 2: Fehler- bzw. Einrichtungsbild.
static constexpr time_t STOERUNG_HINWEIS_S = 300;
static constexpr time_t STOERUNG_VERALTET_S = 6 * 3600;
static time_t stoerungSeit = 0;
static uint8_t stoerungStufe = 0;
static struct tm datenStand;        // Uhrzeit der angezeigten Daten

static bool apPhysisch = false;
static uint32_t apLetzterKunde = 0, letzterWlanVersuch = 0, wlanWegSeit = 0;

// ---------- Refresh im Hintergrund -------------------------------------------------
// Ein Refresh dauert 25-55 s. Er laeuft in einer eigenen Task, damit Weboberflaeche
// und Captive Portal in der Zeit erreichbar bleiben.

enum class Job : uint8_t { Anzeigen, Reinigen };
static volatile bool beschaeftigt = false;
static volatile bool busyTimeout = false;   // von der Task gesetzt, in loop() ausgewertet
static volatile uint32_t anzeigeEnde = 0;   // millis() am Ende des letzten Refresh

static bool refresh(const char *was) {
    bool ok = panel->display();
    Serial.printf("%s: %s, %lu ms\n", was, ok ? "ok" : "BUSY-Timeout", (unsigned long)panel->lastRefreshMs());
    return ok;
}

static void anzeigeTask(void *arg) {
    Job job = (Job)(uintptr_t)arg;
    // 7,4" BWRY: Hochspannung und WLAN-Sendespitzen zusammen liessen am Seengreat C6
    // die Versorgung einbrechen, der ESP startete beim Einschalten der Hochspannung
    // neu (Reset-Grund USB, einmal Brownout). Mit 2 dBm lief der Refresh durch.
    const bool leise = panelMitGelb(panel->typ()) && WiFi.getMode() != WIFI_OFF;
    const wifi_power_t sendeleistung = leise ? WiFi.getTxPower() : WIFI_POWER_19_5dBm;
    if (leise) WiFi.setTxPower(WIFI_POWER_2dBm);
    if (job == Job::Reinigen) {
        Adafruit_GFX &g = panel->gfx();
        g.fillScreen(EPD_BLACK); refresh("Reinigung schwarz");
        g.fillScreen(EPD_RED);   refresh("Reinigung rot");
        if (panelMitGelb(panel->typ())) { g.fillScreen(EPD_YELLOW); refresh("Reinigung gelb"); }
        g.fillScreen(EPD_WHITE); refresh("Reinigung weiss");
    } else {
        if (!refresh("Anzeige")) busyTimeout = true;
    }
    if (leise) WiFi.setTxPower(sendeleistung);
    anzeigeEnde = millis();
    beschaeftigt = false;
    vTaskDelete(nullptr);
}

// Nach Brownout, Absturz oder Watchdog nicht von selbst zeichnen: Kam der Neustart
// beim Einschalten der Hochspannung, endet ein neuer Versuch in einer Schleife aus
// Neustarts mit abgebrochenem Bildaufbau. Freigabe ueber 'u' (seriell) oder Reset.
static bool brownoutSperre = false;

static bool starteJob(Job job) {
    if (!panel || beschaeftigt) return false;
    if (brownoutSperre) {
        Serial.println("Unerwarteter Neustart: kein Bildaufbau, 'u' gibt frei");
        return false;
    }
    panel->setTemperature(cfg.panelTemp);
    beschaeftigt = true;
    if (xTaskCreate(anzeigeTask, "epd", 6144, (void *)(uintptr_t)job, 1, nullptr) != pdPASS) {
        beschaeftigt = false;
        return false;
    }
    return true;
}

// ---------- Bilder -------------------------------------------------------------

static String hinweisText() {
    if (apAktiv()) return String(tr("Einstellungen: WLAN \"", "Settings: Wi-Fi \"")) + apName() + "\", http://192.168.4.1";
    if (WiFi.status() == WL_CONNECTED) return tr("Einstellungen: http://", "Settings: http://") + WiFi.localIP().toString();
    return "";
}

static void zeigeEinrichtung(const String &grund) {
    einrichtungGrund = grund;
    einrichtungSprache = sprache();
    einrichtungZeigen = true;
    if (!panel || beschaeftigt) return;   // spaeter, wenn das Panel frei ist
    einrichtungZeigen = false;
    char fuss[96];
    snprintf(fuss, sizeof fuss, "%s, %s, Firmware %s", panelName(panel->typ()), boardName(), FW_VERSION);
    EinrichtungInfo info{apName(), "http://192.168.4.1", einrichtungGrund.c_str(), fuss};
    zeichneEinrichtung(panel->gfx(), info);
    starteJob(Job::Anzeigen);
    bild = Bild::Einrichtung;
}

static String wlanNichtErreichbar() {
    return tr("WLAN \"", "Wi-Fi \"") + cfg.ssid + tr("\" nicht erreichbar", "\" unreachable");
}

static void zeigeFehler(const String &text) {
    if (!panel || beschaeftigt) return;
    zeichneFehler(panel->gfx(), ortName(cfg).c_str(), text.c_str(), hinweisText().c_str());
    starteJob(Job::Anzeigen);
    bild = Bild::Fehler;
}

// ---------- Stoerung ------------------------------------------------------------

static void stoerungBeginnt() {
    const time_t nun = time(nullptr);
    if (!stoerungSeit && nun > 1600000000) stoerungSeit = nun;
}

static String stoerungText(bool lang) {
    struct tm t;
    localtime_r(&stoerungSeit, &t);
    char hm[8];
    snprintf(hm, sizeof hm, "%02d:%02d", t.tm_hour, t.tm_min);
    const bool wlan = WiFi.status() != WL_CONNECTED;
    if (lang)
        return wlan ? tr("WLAN \"", "Wi-Fi \"") + cfg.ssid + tr("\" nicht erreichbar seit ", "\" unreachable since ") + hm
                    : String(tr("Keine Wetterdaten seit ", "No weather data since ")) + hm;
    return String(wlan ? tr("Kein WLAN seit ", "No Wi-Fi since ") : tr("Keine Daten seit ", "No data since ")) + hm;
}

// In loop(), wenn das Panel frei ist
static void pruefeStoerung() {
    static bool warVerbunden = true;
    const bool verbunden = WiFi.status() == WL_CONNECTED;
    if (!verbunden && cfg.hatWlan()) stoerungBeginnt();
    if (verbunden && !warVerbunden && stoerungStufe > 0) sofort = true;   // wieder da: Hinweis ersetzen
    warVerbunden = verbunden;
    if (!stoerungSeit) return;
    if (verbunden && stoerungStufe == 0 && letzterFehler.isEmpty()) {   // kurzer Aussetzer, vorbei
        stoerungSeit = 0;
        return;
    }
    const time_t dauer = time(nullptr) - stoerungSeit;
    if (dauer >= STOERUNG_VERALTET_S && stoerungStufe < 2) {
        stoerungStufe = 2;
        Serial.println("Stoerung: " + stoerungText(true) + ", Daten veraltet");
        if (apAktiv()) zeigeEinrichtung(stoerungText(true));
        else zeigeFehler(stoerungText(true));
    } else if (dauer >= STOERUNG_HINWEIS_S && stoerungStufe < 1) {
        stoerungStufe = 1;
        Serial.println("Stoerung: " + stoerungText(true));
        if (panel && bild == Bild::Wetter) {
            String m = stoerungText(false);
            zeichneWetter(panel->gfx(), wetter, datenStand, ortName(cfg).c_str(), m.c_str(), true);
            starteJob(Job::Anzeigen);
        }
    }
}

// ---------- Ablauf -------------------------------------------------------------

enum class Ergebnis : uint8_t { Fehler, Ok, Reinigung };

static Ergebnis aktualisieren() {
    if (!panel) {
        letzterFehler = panelFehler ? panelFehler : tr("Kein Panel", "No panel");
        return Ergebnis::Fehler;
    }
    setenv("TZ", posixZone(cfg.zone), 1);
    tzset();
    struct tm t;
    if (!getLocalTime(&t, 10000)) {
        letzterFehler = tr("Keine Uhrzeit (NTP)", "No time (NTP)");
        return Ergebnis::Fehler;
    }
#ifndef AKKU_BETRIEB   // im Akkubetrieb reinigt akkuZyklus() einmal pro Woche
    if (cfg.reinigung >= 0 && t.tm_hour == cfg.reinigung && t.tm_yday != letzteReinigung) {
        letzteReinigung = t.tm_yday;
        starteJob(Job::Reinigen);
        return Ergebnis::Reinigung;
    }
#endif

    String fehler;
    if (!holeWetter(wetter, cfg, fehler)) {
        letzterFehler = tr("Wetter: ", "Weather: ") + fehler;
        Serial.println(letzterFehler);
        stoerungBeginnt();
        if (bild != Bild::Wetter) zeigeFehler(fehler);
        return Ergebnis::Fehler;
    }
    Serial.printf("Wetter: %.1f C, Code %d, %d Stunden, %d Tage\n", wetter.temp, wetter.code, wetter.nh, wetter.nd);
    getLocalTime(&t, 1000);
    String ip = WiFi.localIP().toString();
    zeichneWetter(panel->gfx(), wetter, t, ortName(cfg).c_str(), ip.c_str());
    starteJob(Job::Anzeigen);
    bild = Bild::Wetter;
    letzteAnzeige = time(nullptr);
    letzterFehler = "";
    datenStand = t;
    stoerungSeit = 0;
    stoerungStufe = 0;
    return Ergebnis::Ok;
}

static void planeNaechstes(bool ok) {
    time_t jetzt = time(nullptr);
    const time_t iv = cfg.intervall * 60;
    naechstes = ok ? (jetzt / iv + 1) * iv + 60 : jetzt + RETRY_S;
    struct tm t;
    localtime_r(&naechstes, &t);
    Serial.printf("Naechste Aktualisierung %02d:%02d\n", t.tm_hour, t.tm_min);
}

static bool wlanVerbinden(uint32_t wartenMs) {
    if (!cfg.hatWlan()) return false;
    Serial.printf("WLAN \"%s\" verbinden", cfg.ssid.c_str());
    WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
    letzterWlanVersuch = millis();
    for (uint32_t t0 = millis(); millis() - t0 < wartenMs && WiFi.status() != WL_CONNECTED;) {
        delay(250);
        portalLoop();
    }
    bool ok = WiFi.status() == WL_CONNECTED;
    Serial.println(ok ? " ok, " + WiFi.localIP().toString() : String(" fehlgeschlagen"));
    return ok;
}

static void oeffneAp(bool physisch, const String &grund) {
    apStarten(physisch);
    apPhysisch = apPhysisch || physisch;
    apLetzterKunde = millis();
    if (bild != Bild::Wetter || physisch) zeigeEinrichtung(grund);
}

// WLAN und Einrichtungs-AP pflegen
static void wlanPflege() {
    // Bei offenem AP selbst neu verbinden (s. u.), sonst uebernimmt das der WLAN-Treiber
    static bool autoReconnect = true;
    if (autoReconnect == apAktiv()) {
        autoReconnect = !apAktiv();
        WiFi.setAutoReconnect(autoReconnect);
    }
    bool verbunden = WiFi.status() == WL_CONNECTED;
    if (apAktiv()) {
        if (apKunden() > 0) apLetzterKunde = millis();
        uint32_t nachlauf = apPhysisch ? AP_NACHLAUF_PHYSISCH_MS : AP_NACHLAUF_MS;
        if (verbunden && cfg.hatOrt() && millis() - apLetzterKunde > nachlauf) {
            apStoppen();
            apPhysisch = false;
            if (bild != Bild::Wetter) sofort = true;   // Einrichtungsbild durch das Wetter ersetzen
        }
        // Verbindungsversuche nur, wenn niemand im Einrichtungs-WLAN ist: die Kanalsuche stoert den AP
        if (!verbunden && cfg.hatWlan() && apKunden() == 0 && millis() - letzterWlanVersuch > 60000) {
            WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
            letzterWlanVersuch = millis();
        }
        wlanWegSeit = 0;
    } else if (!verbunden && cfg.hatWlan()) {
        if (!wlanWegSeit) wlanWegSeit = millis();
        else if (millis() - wlanWegSeit > WLAN_WEG_MS) oeffneAp(false, wlanNichtErreichbar());
    } else {
        wlanWegSeit = 0;
    }
}

// BOOT-Taste 3 s halten: Einrichtungs-WLAN
static void taste() {
    static uint32_t gedrueckt = 0;
    if (digitalRead(PIN_TASTE) == LOW) {
        if (!gedrueckt) gedrueckt = millis();
        else if (gedrueckt != 1 && millis() - gedrueckt > 3000) {
            Serial.println("Taste: Einrichtungs-WLAN");
            oeffneAp(true, "");
            gedrueckt = 1;   // erst nach dem Loslassen wieder
        }
    } else {
        gedrueckt = 0;
    }
}

// Dreimal Reset innerhalb von je 10 s: Einrichtungs-WLAN. Zaehler im NVS.
static bool dreifachReset() {
    esp_reset_reason_t r = esp_reset_reason();
    if (r != ESP_RST_POWERON && r != ESP_RST_EXT) return false;
    Preferences p;
    p.begin("sys", false);
    uint8_t n = p.getUChar("resets", 0) + 1;
    p.putUChar("resets", n >= 3 ? 0 : n);
    p.end();
    Serial.printf("Start Nr. %u in Folge\n", n);
    return n >= 3;
}

static void resetZaehlerLoeschen() {
    static bool erledigt = false;
    if (erledigt || millis() < 10000) return;
    erledigt = true;
    Preferences p;
    p.begin("sys", false);
    if (p.getUChar("resets", 0)) p.putUChar("resets", 0);
    p.end();
}

static void fuelleStatus(JsonObject st) {
    st["version"] = FW_VERSION;
    st["board"] = boardName();
    char id[16];
    snprintf(id, sizeof id, "%06lX", (unsigned long)chipId);
    st["panel"] = String(panel ? panelName(panel->typ()) : tr("kein Panel", "no panel")) + ", Chip-ID " + id;
    st["ort"] = ortName(cfg);
    st["ssid"] = cfg.ssid;
    bool v = WiFi.status() == WL_CONNECTED;
    st["verbunden"] = v;
    if (v) {
        st["ip"] = WiFi.localIP().toString();
        st["rssi"] = WiFi.RSSI();
    }
    st["host"] = hostname;
    if (letzteAnzeige) st["letzte"] = (uint32_t)letzteAnzeige;
    if (naechstes > 1600000000) st["naechste"] = (uint32_t)naechstes;
    st["beschaeftigt"] = (bool)beschaeftigt;
    st["fehler"] = letzterFehler;
    if (stoerungSeit) st["stoerung"] = stoerungText(true);
    st["heap"] = ESP.getFreeHeap();
#ifdef AKKU_BETRIEB
    AkkuStand a = akkuMessen();
    char at[32];
    snprintf(at, sizeof at, "%s (%.2f V)", akkuText(a).c_str(), a.volt);
    st["akku"] = at;
    st["akkuWarnung"] = a.warnung;
    akkuProtokoll(st);
    uint32_t grenze = (cfg.hatWlan() && cfg.hatOrt()) ? WACH_MS : WACH_UNEINGERICHTET_MS;
    uint32_t seit = millis() - max(portalLetzteAnfrage(), (uint32_t)anzeigeEnde);
    st["schlafIn"] = seit < grenze ? (grenze - seit) / 1000 : 0;
#endif
}

static void info() {
    Serial.printf("Firmware %s, %s\n", FW_VERSION, boardName());
    Serial.printf("Chip-ID 0x70: %06lX -> %s\n", (unsigned long)chipId, panelName(erkannt));
    Serial.printf("Panel: %s (Einstellung %u)\n", panel ? panelName(panel->typ()) : "keins", cfg.panel);
    Serial.printf("Ort: %s (%.4f, %.4f), %s\n", ortName(cfg).c_str(), cfg.lat, cfg.lon, cfg.zone.c_str());
    Serial.printf("WLAN: %s, %s\n", cfg.ssid.c_str(),
                  WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "nicht verbunden");
    Serial.printf("AP: %s, Heap frei %u\n", apAktiv() ? apName() : "aus", ESP.getFreeHeap());
#ifdef AKKU_BETRIEB
    akkuProtokollAusgeben();
#endif
}

#ifdef AKKU_BETRIEB
// Nach Reset: wach bleiben, solange die Weboberflaeche benutzt wird, dann schlafen
static void wachfenster() {
    if (beschaeftigt || updateLaeuft() || einrichtungZeigen || offen || apKunden() > 0) return;
    const bool eingerichtet = cfg.hatWlan() && cfg.hatOrt();
    if (sofort && eingerichtet && WiFi.status() == WL_CONNECTED) return;   // Wetter kommt gleich
    const uint32_t grenze = eingerichtet ? WACH_MS : WACH_UNEINGERICHTET_MS;
    if (millis() - max(portalLetzteAnfrage(), (uint32_t)anzeigeEnde) < grenze) return;
    Serial.println("Wachfenster vorbei");
    akkuSchlafen(cfg, true);
}
#endif

// ---------- setup / loop ---------------------------------------------------------

void setup() {
    Serial.begin(115200);
#ifdef AKKU_BETRIEB
    akkuStart();
    if (akkuTimerWeckruf()) {   // Normalfall im Akkubetrieb, kehrt nicht zurueck
        ladeEinstellungen(cfg);
        akkuZyklus(cfg);
    }
#endif
    delay(300);
    Serial.printf("\n=== Wetterstation %s (%s) ===\n", FW_VERSION, boardName());
    pinMode(PIN_TASTE, INPUT_PULLUP);
    ladeEinstellungen(cfg);
    bool zwang = dreifachReset();
    {
        const esp_reset_reason_t r = esp_reset_reason();
        Serial.printf("Reset-Grund %d\n", (int)r);
        // Brownout, Absturz oder Watchdog: nicht gleich wieder zeichnen
        if (r == ESP_RST_BROWNOUT || r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT ||
            r == ESP_RST_WDT) {
            brownoutSperre = true;
            Serial.println("Unerwarteter Neustart, kein Bildaufbau bis 'u'");
        }
    }

    // Panel erkennen und Bildpuffer anlegen, vor WLAN und Webserver
    EpdPins pins = boardPins();
    for (int i = 0; i < 3 && erkannt == PanelTyp::Keins; i++) {
        chipId = leseChipId(pins);
        erkannt = panelAusChipId(chipId);
    }
    snprintf(erkanntText, sizeof erkanntText, "%s", erkannt == PanelTyp::Keins ? tr("nichts erkannt", "nothing detected") : panelName(erkannt));
    PanelTyp typ = cfg.panel ? (PanelTyp)cfg.panel : erkannt;
    Serial.printf("Chip-ID %06lX -> %s, verwendet: %s\n", (unsigned long)chipId, panelName(erkannt), panelName(typ));
    panel = erzeugePanel(typ, pins);
    if (panel && !panel->begin()) {
        if (!panel->idOk()) {
            // SesEpaper ab 2.2.0: falsches Panel bekommt keine Hochspannung
            Serial.println("Panel: Chip-ID passt nicht zum gewaehlten Panel, kein Bildaufbau");
            panelFehler = tr("Panel passt nicht zur Einstellung, bitte \"automatisch erkennen\" wählen",
                             "Panel does not match the setting, please select \"detect automatically\"");
        } else {
            Serial.println("Panel: kein Speicher fuer die Bildpuffer oder OTP nicht lesbar");
            panelFehler = tr("Panel: kein Speicher oder OTP nicht lesbar", "Panel: out of memory or OTP not readable");
        }
        delete panel;
        panel = nullptr;
    } else if (!panel) {
        panelFehler = tr("Kein Panel erkannt, bitte in den Einstellungen wählen", "No panel detected, please select one in the settings");
    }
    if (panel) {
        panel->gfx().setRotation(panelRotation(panel->typ(), cfg.drehen));
        ansichtMitGelb(panelMitGelb(panel->typ()));
    }
    else letzterFehler = panelFehler;

    // WLAN und Webserver
    uint64_t mac = ESP.getEfuseMac();
    snprintf(hostname, sizeof hostname, "wetterstation-%02x%02x", (unsigned)(mac >> 32) & 0xFF,
             (unsigned)(mac >> 40) & 0xFF);
    WiFi.persistent(false);
    WiFi.setHostname(hostname);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    portalStart(cfg, hostname, erkanntText, fuelleStatus);
    if (MDNS.begin(hostname)) MDNS.addService("http", "tcp", 80);
    configTzTime(posixZone(cfg.zone), "pool.ntp.org", "time.nist.gov");

    if (zwang) {
        oeffneAp(true, tr("Einrichtung per Reset geöffnet", "Setup opened by reset"));
        if (cfg.hatWlan()) WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
    } else if (!cfg.hatWlan()) {
        oeffneAp(false, tr("Noch nicht eingerichtet", "Not set up yet"));
    } else if (!wlanVerbinden(20000)) {
        oeffneAp(false, wlanNichtErreichbar());
    } else if (!cfg.hatOrt()) {
        oeffneAp(false, tr("Ort fehlt. Im Heimnetz: http://", "Location missing. On your home network: http://") +
                            WiFi.localIP().toString());
    }
    info();
}

void loop() {
    portalLoop();
    taste();
    resetZaehlerLoeschen();
    wlanPflege();
#ifdef AKKU_BETRIEB
    wachfenster();
#endif

    if (Serial.available()) {
        const int c = Serial.read();
        switch (c) {
            case 'u':
                if (brownoutSperre && bild != Bild::Wetter) einrichtungZeigen = true;
                brownoutSperre = false;
                sofort = true;
                break;
            case 'c': offen |= AUFTRAG_REINIGEN; break;
            case 'p': oeffneAp(true, ""); break;
            case 'i': info(); break;
            case 'r': offen |= AUFTRAG_NEUSTART; break;
#ifdef AKKU_BETRIEB
            case 's': tiefschlaf(0); break;
#endif
            default: break;
        }
    }

    if (busyTimeout) {
        busyTimeout = false;
        letzterFehler = tr("Panel antwortet nicht (BUSY-Timeout)", "Panel does not respond (BUSY timeout)");
    }
    offen |= holeAuftraege();
    if ((offen & AUFTRAG_NEUSTART) && !beschaeftigt && !updateLaeuft()) {
        Serial.println("Neustart");
        delay(500);
        ESP.restart();
    }
    if (offen & AUFTRAG_WLAN) {
        offen &= ~AUFTRAG_WLAN;
        WiFi.disconnect();
        WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
        letzterWlanVersuch = millis();
    }
    if (offen & AUFTRAG_AKTUALISIEREN) {
        offen &= ~AUFTRAG_AKTUALISIEREN;
        sofort = true;
    }
    if (beschaeftigt || updateLaeuft()) {
        delay(2);
        return;
    }

    if (offen & AUFTRAG_REINIGEN) {
        offen &= ~AUFTRAG_REINIGEN;
        if (starteJob(Job::Reinigen)) {
            // danach wieder das Einrichtungsbild, sonst das Wetter (ohne WLAN und Ort blieb das Panel weiss)
            if (bild == Bild::Einrichtung) einrichtungZeigen = true;
            bild = Bild::Keins;
            sofort = true;
        }
        return;
    }
    // Sprache gewechselt: Einrichtungsbild neu, ohne den Grund (der steht in der alten Sprache)
    if (einrichtungSprache != sprache() && (einrichtungZeigen || bild == Bild::Einrichtung)) {
        zeigeEinrichtung("");
        return;
    }
    if (einrichtungZeigen) {
        zeigeEinrichtung(einrichtungGrund);
        return;
    }

#ifndef AKKU_BETRIEB   // im Akkubetrieb meldet akkuZyklus() Fehler selbst
    pruefeStoerung();
    if (beschaeftigt) return;
#endif
    if (cfg.hatOrt() && WiFi.status() == WL_CONNECTED && (sofort || time(nullptr) >= naechstes)) {
        sofort = false;
        Ergebnis e = aktualisieren();
        if (e == Ergebnis::Reinigung) sofort = true;
        else planeNaechstes(e == Ergebnis::Ok);
    }
    delay(2);
}

#include "portal.h"

#include <DNSServer.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>

#include "openmeteo.h"
#include "panel.h"
#include "webseite.h"

static WebServer server(80);
static DNSServer dns;
static Einstellungen *cfg = nullptr;
static StatusFn statusFn = nullptr;
static const char *erkanntesPanel = "";
static const char *host = "";

static bool apAn = false, apPhysisch = false;
static char apNameBuf[32];
static volatile uint8_t auftraege = 0;
static volatile uint32_t letzteAnfrageMs = 0;

// ---------- Hilfen -------------------------------------------------------------

static void sendeJson(int code, JsonDocument &doc) {
    String s;
    serializeJson(doc, s);
    server.send(code, "application/json", s);
}

static void sendeFehler(int code, const String &text) {
    JsonDocument d;
    d["fehler"] = text;
    sendeJson(code, d);
}

static void sendeMeldung(const String &text) {
    JsonDocument d;
    d["ok"] = true;
    d["meldung"] = text;
    sendeJson(200, d);
}

static bool vomAp() {
    IPAddress c = server.client().remoteIP(), a = WiFi.softAPIP();
    return apAn && c[0] == a[0] && c[1] == a[1] && c[2] == a[2];
}

// Passwortschutz: ohne Passwort offen. Ueber das per Taste/Reset geoeffnete
// Einrichtungs-WLAN geht es ohne Passwort (Rettungsweg bei vergessenem Passwort).
static bool angemeldet() {
    letzteAnfrageMs = millis();
    if (cfg->webPass.isEmpty()) return true;
    if (apPhysisch && vomAp()) return true;
    return server.authenticate("admin", cfg->webPass.c_str());
}

static bool erlaubt() {
    if (angemeldet()) return true;
    server.requestAuthentication(BASIC_AUTH, "Wetterstation");
    return false;
}

// ---------- Seiten -------------------------------------------------------------

static void seite() {
    if (!erlaubt()) return;
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", WEBSEITE);
}

static void apiStatus() {
    if (!erlaubt()) return;
    JsonDocument d;
    JsonObject st = d.to<JsonObject>();
    if (statusFn) statusFn(st);
    st["ap"] = apAn;
    st["apName"] = apNameBuf;
    sendeJson(200, d);
}

static void apiConfigGet() {
    if (!erlaubt()) return;
    JsonDocument d;
    d["ssid"] = cfg->ssid;
    d["passGesetzt"] = cfg->pass.length() > 0;
    d["ort"] = cfg->ort;
    if (cfg->hatOrt()) {
        d["lat"] = serialized(String(cfg->lat, 4));
        d["lon"] = serialized(String(cfg->lon, 4));
    }
    d["zone"] = cfg->zone;
    d["panel"] = cfg->panel;
    d["drehen"] = cfg->drehen;
    d["panelTemp"] = cfg->panelTemp;
    d["sprache"] = cfg->sprache;
    d["intervall"] = cfg->intervall;
    d["reinigung"] = cfg->reinigung;
    d["webPassGesetzt"] = cfg->webPass.length() > 0;
    d["aktivVon"] = cfg->aktivVon;
    d["aktivBis"] = cfg->aktivBis;
#ifdef AKKU_BETRIEB
    d["akku"] = true;
#else
    d["akku"] = false;
#endif
    d["erkannt"] = erkanntesPanel;
#if defined(BOARD_SEENGREAT_C6)
    d["board"] = "Seengreat ESP32-C6";
#else
    d["board"] = "Waveshare ESP32";
#endif
    JsonArray z = d["zonen"].to<JsonArray>();
    for (size_t i = 0; i < ANZAHL_ZONEN; i++) z.add(ZONEN[i].iana);
    sendeJson(200, d);
}

static void apiConfigPost() {
    if (!erlaubt()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) return sendeFehler(400, tr("Ungültige Daten", "Invalid data"));

    Einstellungen neu = *cfg;
    neu.ssid = d["ssid"] | cfg->ssid;
    if (d["pass"].is<const char *>()) neu.pass = d["pass"].as<const char *>();
    neu.ort = d["ort"] | cfg->ort;
    // Ort ist optional: beim ersten Einrichten erst das WLAN, dann die Ortssuche
    if (!d["lat"].isNull() || !d["lon"].isNull()) {
        neu.lat = d["lat"] | NAN;
        neu.lon = d["lon"] | NAN;
    }
    neu.zone = d["zone"] | cfg->zone;
    neu.panel = d["panel"] | cfg->panel;
    neu.drehen = d["drehen"] | cfg->drehen;
    neu.panelTemp = d["panelTemp"] | cfg->panelTemp;
    neu.sprache = d["sprache"] | cfg->sprache;
    neu.intervall = d["intervall"] | cfg->intervall;
    neu.reinigung = d["reinigung"] | cfg->reinigung;
    neu.aktivVon = d["aktivVon"] | cfg->aktivVon;
    neu.aktivBis = d["aktivBis"] | cfg->aktivBis;
    if (d["webPass"].is<const char *>()) neu.webPass = d["webPass"].as<const char *>();

    if (neu.ssid.length() > 32 || neu.pass.length() > 63) return sendeFehler(400, tr("WLAN-Name oder Passwort zu lang", "Wi-Fi name or password too long"));
    if (neu.pass.length() > 0 && neu.pass.length() < 8) return sendeFehler(400, tr("WLAN-Passwort zu kurz (mind. 8 Zeichen)", "Wi-Fi password too short (at least 8 characters)"));
    if (isnan(neu.lat) != isnan(neu.lon) || fabsf(neu.lat) > 90 || fabsf(neu.lon) > 180)
        return sendeFehler(400, tr("Koordinaten ungültig (Breite und Länge eintragen)", "Invalid coordinates (enter latitude and longitude)"));
    if (!zoneBekannt(neu.zone)) return sendeFehler(400, tr("Zeitzone unbekannt", "Unknown time zone"));
    if (neu.panel > PANEL_TYP_MAX) neu.panel = 0;
    if (neu.sprache > 1) neu.sprache = 0;
    if (!intervallGueltig(neu.intervall)) neu.intervall = 30;
    if (neu.aktivVon > 23 || neu.aktivBis > 23 || neu.aktivVon > neu.aktivBis)
        return sendeFehler(400, tr("Zeitfenster ungültig (von muss vor bis liegen)", "Invalid time window (from must be before until)"));
    if (neu.reinigung < -1 || neu.reinigung > 23) neu.reinigung = -1;
    if (isnan(neu.panelTemp) || neu.panelTemp < 0 || neu.panelTemp > 50) neu.panelTemp = 21;
    if (neu.ort.length() > 40) neu.ort = neu.ort.substring(0, 40);

    bool wlanNeu = neu.ssid != cfg->ssid || neu.pass != cfg->pass;
    bool neustart = neu.panel != cfg->panel || neu.drehen != cfg->drehen;
    *cfg = neu;
    speichereEinstellungen(neu);
    setzeSprache((Sprache)neu.sprache);

    if (neustart) {
        auftraege |= AUFTRAG_NEUSTART;
        sendeMeldung(tr("Gespeichert. Die Wetterstation startet neu.", "Saved. The weather station restarts."));
    } else if (wlanNeu) {
        auftraege |= AUFTRAG_WLAN | AUFTRAG_AKTUALISIEREN;
        sendeMeldung(tr("Gespeichert. Die Wetterstation verbindet sich jetzt mit \"", "Saved. The weather station now connects to \"") +
                     neu.ssid + "\"." +
                     (neu.hatOrt() ? "" : tr(" Sobald der Status \"verbunden\" zeigt, den Ort suchen und erneut speichern.",
                                             " As soon as the status shows \"connected\", search for the location and save again.")));
    } else {
        auftraege |= AUFTRAG_AKTUALISIEREN;
        sendeMeldung(tr("Gespeichert. Die Anzeige wird aktualisiert.", "Saved. The display is being updated."));
    }
}

static void apiAktion() {
    if (!erlaubt()) return;
    String was = server.arg("was");
    if (was == "aktualisieren") {
        auftraege |= AUFTRAG_AKTUALISIEREN;
        sendeMeldung(tr("Die Anzeige wird aktualisiert (dauert etwa eine halbe Minute).", "The display is being updated (takes about half a minute)."));
    } else if (was == "reinigen") {
        auftraege |= AUFTRAG_REINIGEN;
        sendeMeldung(tr("Reinigung startet (drei Durchgänge, etwa 1,5 Minuten).", "Cleaning starts (three passes, about 1.5 minutes)."));
    } else if (was == "neustart") {
        auftraege |= AUFTRAG_NEUSTART;
        sendeMeldung(tr("Neustart …", "Restarting …"));
    } else if (was == "zuruecksetzen") {
        loescheEinstellungen();
        auftraege |= AUFTRAG_NEUSTART;
        sendeMeldung(tr("Einstellungen gelöscht. Neustart im Einrichtungsmodus.", "Settings deleted. Restarting in setup mode."));
    } else {
        sendeFehler(400, tr("Unbekannte Aktion", "Unknown action"));
    }
}

static void apiScan() {
    if (!erlaubt()) return;
    int n = WiFi.scanComplete();
    JsonDocument d;
    if (n == WIFI_SCAN_FAILED) {
        WiFi.scanNetworks(true);
        d["laeuft"] = true;
    } else if (n == WIFI_SCAN_RUNNING) {
        d["laeuft"] = true;
    } else {
        // nach Staerke sortiert, jeder Name nur einmal
        std::vector<int> idx;
        for (int i = 0; i < n; i++) idx.push_back(i);
        std::sort(idx.begin(), idx.end(), [](int a, int b) { return WiFi.RSSI(a) > WiFi.RSSI(b); });
        JsonArray netze = d["netze"].to<JsonArray>();
        std::vector<String> gesehen;
        for (int i : idx) {
            String s = WiFi.SSID(i);
            if (s.isEmpty() || std::find(gesehen.begin(), gesehen.end(), s) != gesehen.end()) continue;
            gesehen.push_back(s);
            JsonObject o = netze.add<JsonObject>();
            o["ssid"] = s;
            o["rssi"] = WiFi.RSSI(i);
            o["offen"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
        }
        WiFi.scanDelete();
    }
    sendeJson(200, d);
}

static void apiOrt() {
    if (!erlaubt()) return;
    String json, fehler;
    String name = server.arg("name");
    name.trim();
    if (name.length() < 2) return sendeFehler(400, tr("Bitte mindestens zwei Buchstaben eingeben", "Please enter at least two letters"));
    if (!sucheOrt(name, json, fehler)) return sendeFehler(502, fehler);
    server.send(200, "application/json", json);
}

// ---------- Update -------------------------------------------------------------
// Angenommen wird die App-.bin oder die komplette .bin zum Erstflashen (App ab 0x10000).

static constexpr size_t APP_OFFSET = 0x10000;
static size_t upGesehen = 0, upSkip = 0, kopfN = 0;
static uint8_t kopf[64];
static bool upGestartet = false, upAktiv = false, upNichtAngemeldet = false;
static String upFehler;

// Erstes Segment einer App: Bildkopf (24 Byte) + Segmentkopf (8 Byte), dann esp_app_desc_t
static bool istApp(const uint8_t *d) {
    return d[0] == 0xE9 && d[32] == 0x32 && d[33] == 0x54 && d[34] == 0xCD && d[35] == 0xAB;
}

static void appDaten(const uint8_t *d, size_t n) {
    if (upFehler.length()) return;
    if (!upGestartet) {
        size_t k = min(n, sizeof kopf - kopfN);
        memcpy(kopf + kopfN, d, k);
        kopfN += k;
        d += k;
        n -= k;
        if (kopfN < sizeof kopf) return;
        if (!istApp(kopf)) {
            upFehler = tr("Keine Firmware für die Wetterstation", "Not a firmware for the weather station");
            return;
        }
#ifdef CONFIG_IDF_FIRMWARE_CHIP_ID
        uint16_t chip = kopf[12] | (kopf[13] << 8);
        if (chip != CONFIG_IDF_FIRMWARE_CHIP_ID) {
            upFehler = tr("Firmware für einen anderen Chip (falsches Board?)", "Firmware for a different chip (wrong board?)");
            return;
        }
#endif
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            upFehler = Update.errorString();
            return;
        }
        upGestartet = true;
        if (Update.write(kopf, sizeof kopf) != sizeof kopf) {
            upFehler = Update.errorString();
            return;
        }
    }
    if (n && Update.write(const_cast<uint8_t *>(d), n) != n) upFehler = Update.errorString();
}

static void updateDaten() {
    HTTPUpload &u = server.upload();
    if (u.status == UPLOAD_FILE_START) {
        upGesehen = upSkip = kopfN = 0;
        upGestartet = false;
        upAktiv = true;
        upNichtAngemeldet = !angemeldet();
        upFehler = upNichtAngemeldet ? tr("Nicht angemeldet", "Not logged in") : "";
        Serial.printf("Update: %s\n", u.filename.c_str());
    } else if (u.status == UPLOAD_FILE_WRITE) {
        const uint8_t *d = u.buf;
        size_t n = u.currentSize, pos = upGesehen;
        if (pos == 0) upSkip = (n >= 36 && istApp(d)) ? 0 : APP_OFFSET;
        upGesehen += n;
        if (pos + n <= upSkip) return;
        if (pos < upSkip) {
            d += upSkip - pos;
            n -= upSkip - pos;
        }
        appDaten(d, n);
    } else if (u.status == UPLOAD_FILE_END) {
        if (upFehler.isEmpty() && !upGestartet) upFehler = tr("Datei zu kurz", "File too short");
        if (upGestartet && upFehler.isEmpty() && !Update.end(true)) upFehler = Update.errorString();
        if (upGestartet && upFehler.length()) Update.abort();
        upAktiv = false;
        Serial.printf("Update: %s\n", upFehler.length() ? upFehler.c_str() : "ok");
    } else if (u.status == UPLOAD_FILE_ABORTED) {
        if (upGestartet) Update.abort();
        upFehler = tr("Hochladen abgebrochen", "Upload aborted");
        upAktiv = false;
    }
}

static void updateFertig() {
    if (upFehler.length()) return sendeFehler(upNichtAngemeldet ? 401 : 400, upFehler);
    sendeMeldung(tr("Update fertig, Neustart …", "Update done, restarting …"));
    auftraege |= AUFTRAG_NEUSTART;
}

bool updateLaeuft() { return upAktiv; }

uint32_t portalLetzteAnfrage() { return letzteAnfrageMs; }

// ---------- Captive Portal ---------------------------------------------------------

static void zumPortal() {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
}

static void nichtGefunden() {
    // Im Einrichtungs-WLAN jede fremde Adresse auf die Einstellungsseite lenken
    String h = server.hostHeader();
    if (apAn && vomAp() && h != WiFi.softAPIP().toString()) return zumPortal();
    server.send(404, "text/plain", "Nicht gefunden");
}

// ---------- oeffentlich ------------------------------------------------------------

void portalStart(Einstellungen &c, const char *hostname, const char *erkannt, StatusFn status) {
    cfg = &c;
    host = hostname;
    erkanntesPanel = erkannt;
    statusFn = status;

    uint64_t mac = ESP.getEfuseMac();   // Byte 0 = erstes Byte der MAC
    snprintf(apNameBuf, sizeof apNameBuf, "Wetterstation-%02X%02X", (unsigned)(mac >> 32) & 0xFF,
             (unsigned)(mac >> 40) & 0xFF);

    const char *frage[] = {"/generate_204", "/gen_204", "/hotspot-detect.html", "/library/test/success.html",
                           "/connecttest.txt", "/ncsi.txt", "/redirect", "/canonical.html", "/success.txt", "/fwlink"};
    for (const char *f : frage) server.on(f, zumPortal);

    server.on("/", HTTP_GET, seite);
    server.on("/api/status", HTTP_GET, apiStatus);
    server.on("/api/config", HTTP_GET, apiConfigGet);
    server.on("/api/config", HTTP_POST, apiConfigPost);
    server.on("/api/aktion", HTTP_POST, apiAktion);
    server.on("/api/scan", HTTP_GET, apiScan);
    server.on("/api/ort", HTTP_GET, apiOrt);
    server.on("/update", HTTP_POST, updateFertig, updateDaten);
    server.onNotFound(nichtGefunden);
    server.begin();
}

void portalLoop() {
    if (apAn) dns.processNextRequest();
    server.handleClient();
}

void apStarten(bool physisch) {
    apPhysisch = apPhysisch || physisch;
    if (apAn) return;
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apNameBuf);
    delay(100);
    dns.setErrorReplyCode(DNSReplyCode::NoError);
    dns.start(53, "*", WiFi.softAPIP());
    apAn = true;
    Serial.printf("Einrichtungs-WLAN \"%s\" offen, http://%s/\n", apNameBuf, WiFi.softAPIP().toString().c_str());
}

void apStoppen() {
    if (!apAn) return;
    dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apAn = false;
    apPhysisch = false;
    Serial.println("Einrichtungs-WLAN geschlossen");
}

bool apAktiv() { return apAn; }
const char *apName() { return apNameBuf; }
int apKunden() { return apAn ? WiFi.softAPgetStationNum() : 0; }

uint8_t holeAuftraege() {
    uint8_t a = auftraege;
    auftraege = 0;
    return a;
}

#include "einstellungen.h"

#include <Preferences.h>

#include "panel.h"

static const char *NS = "wetter";

static const char *MEZ = "CET-1CEST,M3.5.0,M10.5.0/3";
static const char *OEZ = "EET-2EEST,M3.5.0/3,M10.5.0/4";
static const char *WEZ = "WET0WEST,M3.5.0/1,M10.5.0";

const Zone ZONEN[] = {
    {"Europe/Berlin", MEZ},     {"Europe/Vienna", MEZ},     {"Europe/Zurich", MEZ},
    {"Europe/Busingen", MEZ},   {"Europe/Vaduz", MEZ},      {"Europe/Luxembourg", MEZ},
    {"Europe/Amsterdam", MEZ},  {"Europe/Brussels", MEZ},   {"Europe/Paris", MEZ},
    {"Europe/Monaco", MEZ},     {"Europe/Copenhagen", MEZ}, {"Europe/Oslo", MEZ},
    {"Europe/Stockholm", MEZ},  {"Europe/Warsaw", MEZ},     {"Europe/Prague", MEZ},
    {"Europe/Bratislava", MEZ}, {"Europe/Budapest", MEZ},   {"Europe/Ljubljana", MEZ},
    {"Europe/Zagreb", MEZ},     {"Europe/Belgrade", MEZ},   {"Europe/Rome", MEZ},
    {"Europe/Malta", MEZ},      {"Europe/Madrid", MEZ},     {"Europe/Andorra", MEZ},
    {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0"},
    {"Europe/Dublin", "IST-1GMT0,M10.5.0,M3.5.0/1"},
    {"Europe/Lisbon", WEZ},     {"Atlantic/Canary", WEZ},   {"Atlantic/Madeira", WEZ},
    {"Europe/Helsinki", OEZ},   {"Europe/Tallinn", OEZ},    {"Europe/Riga", OEZ},
    {"Europe/Vilnius", OEZ},    {"Europe/Athens", OEZ},     {"Europe/Bucharest", OEZ},
    {"Europe/Sofia", OEZ},      {"Europe/Kyiv", OEZ},
    {"Europe/Istanbul", "<+03>-3"},
    {"Europe/Moscow", "MSK-3"},
    {"America/New_York", "EST5EDT,M3.2.0,M11.1.0"},
    {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0"},
    {"America/Denver", "MST7MDT,M3.2.0,M11.1.0"},
    {"America/Los_Angeles", "PST8PDT,M3.2.0,M11.1.0"},
    {"UTC", "UTC0"},
};
const size_t ANZAHL_ZONEN = sizeof(ZONEN) / sizeof(ZONEN[0]);

bool zoneBekannt(const String &iana) {
    for (size_t i = 0; i < ANZAHL_ZONEN; i++)
        if (iana == ZONEN[i].iana) return true;
    return false;
}

const char *posixZone(const String &iana) {
    for (size_t i = 0; i < ANZAHL_ZONEN; i++)
        if (iana == ZONEN[i].iana) return ZONEN[i].posix;
    return MEZ;
}

String ortName(const Einstellungen &e) {
    if (e.ort.length()) return e.ort;
    if (e.hatOrt()) return String(e.lat, 2) + ", " + String(e.lon, 2);
    return tr("Wetterstation", "Weather Station");
}

bool intervallGueltig(uint16_t m) { return m == 15 || m == 30 || m == 60 || m == 120; }

void ladeEinstellungen(Einstellungen &e) {
    Preferences p;
    if (!p.begin(NS, true)) return;   // noch nie gespeichert: Standardwerte
    e.ssid = p.getString("ssid", "");
    e.pass = p.getString("pass", "");
    e.ort = p.getString("ort", "");
    e.lat = p.getFloat("lat", NAN);
    e.lon = p.getFloat("lon", NAN);
    e.zone = p.getString("zone", "Europe/Berlin");
    e.panel = p.getUChar("panel", 0);
    e.drehen = p.getBool("drehen", false);
    e.panelTemp = p.getFloat("ptemp", 21);
    // vor 1.3.0 eingerichtet (WLAN gespeichert, keine Sprache): Deutsch wie bisher
    e.sprache = p.isKey("sprache") ? p.getUChar("sprache", SPRACHE_STANDARD) : (p.isKey("ssid") ? 0 : SPRACHE_STANDARD);
    e.intervall = p.getUShort("intervall", e.intervall);
    e.reinigung = p.getChar("reinigung", 3);
    e.webPass = p.getString("webpass", "");
    e.aktivVon = p.getUChar("von", 5);
    e.aktivBis = p.getUChar("bis", 22);
    p.end();

    if (e.panel > PANEL_TYP_MAX) e.panel = 0;
    if (e.sprache > 1) e.sprache = 0;
    if (!intervallGueltig(e.intervall)) e.intervall = 30;
    if (e.aktivVon > 23 || e.aktivBis > 23 || e.aktivVon > e.aktivBis) {
        e.aktivVon = 5;
        e.aktivBis = 22;
    }
    if (e.reinigung < -1 || e.reinigung > 23) e.reinigung = 3;
    if (isnan(e.panelTemp) || e.panelTemp < 0 || e.panelTemp > 50) e.panelTemp = 21;
    setzeSprache((Sprache)e.sprache);
}

void speichereEinstellungen(const Einstellungen &e) {
    Preferences p;
    p.begin(NS, false);
    p.putString("ssid", e.ssid);
    p.putString("pass", e.pass);
    p.putString("ort", e.ort);
    p.putFloat("lat", e.lat);
    p.putFloat("lon", e.lon);
    p.putString("zone", e.zone);
    p.putUChar("panel", e.panel);
    p.putBool("drehen", e.drehen);
    p.putFloat("ptemp", e.panelTemp);
    p.putUChar("sprache", e.sprache);
    p.putUShort("intervall", e.intervall);
    p.putChar("reinigung", e.reinigung);
    p.putString("webpass", e.webPass);
    p.putUChar("von", e.aktivVon);
    p.putUChar("bis", e.aktivBis);
    p.end();
}

void loescheEinstellungen() {
    Preferences p;
    p.begin(NS, false);
    p.clear();
    p.end();
}

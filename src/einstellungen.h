// Einstellungen der Wetterstation, gespeichert im NVS (Preferences)
#pragma once

#include <Arduino.h>

#include "sprache.h"

struct Einstellungen {
    // WLAN
    String ssid, pass;

    // Ort: Anzeigename (UTF-8) und Koordinaten in Grad
    String ort;
    float lat = NAN, lon = NAN;
    String zone = "Europe/Berlin";   // IANA-Name, siehe ZONEN

    // Anzeige
    uint8_t panel = 0;               // 0 = automatisch, sonst PanelTyp
    bool drehen = false;             // 180 Grad, Flexkabel oben (beim 5,81" links)
    float panelTemp = 21;            // Temperatur am Aufstellort (Ansteuerkurve)
    uint8_t sprache = SPRACHE_STANDARD;   // Display und Weboberflaeche: 0 = Deutsch, 1 = Englisch

    // Ablauf
#ifdef AKKU_BETRIEB
    uint16_t intervall = 60;         // Minuten: 30, 60 oder 120 (15 geht, kostet aber viel Akku)
#else
    uint16_t intervall = 30;         // Minuten: 15, 30, 60 oder 120
#endif
    int8_t reinigung = 3;            // Stunde der naechtlichen Reinigung, -1 = aus
                                     // (Akkubetrieb: sonntags ab dieser Stunde)
    uint8_t aktivVon = 5;            // Akkubetrieb: Aktualisierungen von ... bis ... Uhr
    uint8_t aktivBis = 22;

    // Passwort fuer die Weboberflaeche (Benutzer "admin"), leer = keins
    String webPass;

    bool hatWlan() const { return ssid.length() > 0; }
    bool hatOrt() const { return !isnan(lat) && !isnan(lon); }
};

// Anzeigename des Ortes, ersatzweise die Koordinaten
String ortName(const Einstellungen &e);

bool intervallGueltig(uint16_t minuten);

void ladeEinstellungen(Einstellungen &e);
void speichereEinstellungen(const Einstellungen &e);
void loescheEinstellungen();

struct Zone {
    const char *iana;    // fuer Open-Meteo
    const char *posix;   // fuer die Uhr des ESP32
};
extern const Zone ZONEN[];
extern const size_t ANZAHL_ZONEN;

// POSIX-Regel zum IANA-Namen, Mitteleuropa wenn unbekannt
const char *posixZone(const String &iana);
bool zoneBekannt(const String &iana);

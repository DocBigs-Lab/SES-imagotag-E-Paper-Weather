// Weboberflaeche, Einrichtungs-WLAN (Access Point mit Captive Portal) und Update
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "einstellungen.h"

// Auftraege aus der Weboberflaeche, abgearbeitet in loop()
enum Auftrag : uint8_t {
    AUFTRAG_AKTUALISIEREN = 1 << 0,
    AUFTRAG_REINIGEN      = 1 << 1,
    AUFTRAG_WLAN          = 1 << 2,   // neue WLAN-Daten: neu verbinden
    AUFTRAG_NEUSTART      = 1 << 3,
};

// Fuellt das Objekt fuer /api/status (Zustand aus main.cpp)
using StatusFn = void (*)(JsonObject st);

void portalStart(Einstellungen &cfg, const char *hostname, const char *erkannt, StatusFn status);
void portalLoop();

// Einrichtungs-WLAN. 'physisch': per Taste oder Reset geoeffnet, dann ist auf
// diesem Weg kein Passwort fuer die Seite noetig.
void apStarten(bool physisch);
void apStoppen();
bool apAktiv();
const char *apName();
int apKunden();

// Auftraege abholen (und loeschen)
uint8_t holeAuftraege();

// true waehrend ein Update hochgeladen wird
bool updateLaeuft();

// millis() der letzten Anfrage an die Weboberflaeche (Akkubetrieb: Wachfenster)
uint32_t portalLetzteAnfrage();

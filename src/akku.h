// Akkubetrieb mit Deep Sleep (nur Seengreat ESP32-C6, Build mit -DAKKU_BETRIEB)
//
// Aufwachen per Timer: WLAN, Wetter, WLAN aus, ggf. neu zeichnen (Light Sleep waehrend
// des Refresh), Deep Sleep bis zum naechsten Termin. Webserver und AP laufen dabei nicht.
// Reset oder Einschalten: normaler Start mit Weboberflaeche, nach 2 Minuten ohne Zugriff
// geht die Station schlafen (siehe main.cpp).
#pragma once

#ifdef AKKU_BETRIEB

#include <Arduino.h>
#include <ArduinoJson.h>

#include "einstellungen.h"

struct AkkuStand {
    float volt;     // gemessene Spannung
    int prozent;    // 0..100 in 5er-Schritten, -1 = kein Akku (USB)
    bool warnung;   // unter AKKU_WARN_V
    bool leer;      // unter AKKU_LEER_V
};

// Pins nach dem Aufwachen freigeben (Hold aus dem Deep Sleep), LED aus
void akkuStart();

// true, wenn der ESP per Timer aus dem Deep Sleep geweckt wurde
bool akkuTimerWeckruf();

// Ein Zyklus nach Weckruf per Timer, endet immer im Deep Sleep
[[noreturn]] void akkuZyklus(Einstellungen &cfg);

// Aus der Weboberflaeche heraus schlafen gehen: bis zum naechsten Termin, oder ohne
// Timer (nur Reset weckt), wenn die Station nicht fertig eingerichtet ist.
// 'neuZeichnen': beim naechsten Aufwachen auf jeden Fall zeichnen (IP-Fusszeile ersetzen).
[[noreturn]] void akkuSchlafen(const Einstellungen &cfg, bool neuZeichnen);

// Deep Sleep; 0 Sekunden = ohne Timer
[[noreturn]] void tiefschlaf(uint64_t sekunden);


// Fehlerprotokoll der Weckrufe (bleibt bei Reset erhalten, nicht beim Ausschalten):
// "abrufFehler" = Zusammenfassung, "abrufFehlerListe" = letzte Fehler, neuester zuerst
void akkuProtokoll(JsonObject st);
void akkuProtokollAusgeben();   // dasselbe seriell

AkkuStand akkuMessen();
String akkuText(const AkkuStand &a);   // z. B. "Akku 80 %" oder "USB"

#endif

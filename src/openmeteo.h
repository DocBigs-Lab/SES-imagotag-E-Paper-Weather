// Abfrage von Open-Meteo (https://open-meteo.com), ohne API-Schluessel
#pragma once

#include <Arduino.h>

constexpr int STUNDEN = 48;
constexpr int TAGE = 7;

struct Wetter {
    // jetzt
    float temp = NAN, gefuehlt = NAN;
    int feuchte = 0, code = 0, windRichtung = 0;
    bool tag = true;
    float wind = 0, boeen = 0;

    // naechste 48 Stunden, ab der aktuellen Stunde
    int nh = 0;
    float hTemp[STUNDEN], hRegen[STUNDEN];
    uint8_t hStunde[STUNDEN], hWochentag[STUNDEN];

    // 7 Tage, Index 0 = heute
    int nd = 0;
    int dCode[TAGE], dRisiko[TAGE];
    float dMax[TAGE], dMin[TAGE], dRegen[TAGE], dUv[TAGE];
    char dAufgang[TAGE][6], dUntergang[TAGE][6];
    uint8_t dWochentag[TAGE];
};

struct Einstellungen;

// Holt die Daten fuer Ort und Zeitzone aus den Einstellungen.
// Bei Fehler false und Grund in 'fehler'.
bool holeWetter(Wetter &w, const Einstellungen &e, String &fehler);

// Ortssuche ueber die Geocoding-API von Open-Meteo. Liefert die JSON-Antwort
// (Feld "results") unveraendert, bei Fehler false und Grund in 'fehler'.
bool sucheOrt(const String &name, String &json, String &fehler);

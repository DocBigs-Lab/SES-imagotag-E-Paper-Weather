// Bildaufbau der Wetterstation. Das Layout richtet sich nach der Panelgroesse:
// 800 x 480 (7,4"), 600 x 448 (5,65") und abgespeckt 400 x 300 (4,2").
#pragma once

#include <Adafruit_GFX.h>
#include <time.h>

#include "openmeteo.h"

// Panel mit Gelb (7,4" BWRY): Sonne und Blitz gelb statt rot. Warnungen bleiben rot.
void ansichtMitGelb(bool an);

// 'mitte' erscheint klein in der Mitte der Fusszeile (z. B. IP oder "USB"), darf leer
// sein; 'mitteRot' hebt ihn hervor. 'akku' 0..100: statt 'mitte' Batteriesymbol mit Prozent
// (rot bei 'mitteRot'), -1 = kein Symbol
void zeichneWetter(Adafruit_GFX &g, const Wetter &w, const struct tm &jetzt, const char *ort,
                   const char *mitte, bool mitteRot = false, int akku = -1);

// Fehlerbild, wenn noch nie Wetterdaten angezeigt wurden; titel nullptr = "Keine Wetterdaten"
void zeichneFehler(Adafruit_GFX &g, const char *ort, const char *text, const char *hinweis,
                   const char *titel = nullptr);

struct EinrichtungInfo {
    const char *apName;    // offenes WLAN der Wetterstation
    const char *url;       // Adresse der Einstellungsseite
    const char *grund;     // warum die Einrichtung angezeigt wird, darf leer sein
    const char *fuss;      // z. B. Panel und Version
};

// Anleitung mit QR-Code zum Verbinden
void zeichneEinrichtung(Adafruit_GFX &g, const EinrichtungInfo &info);

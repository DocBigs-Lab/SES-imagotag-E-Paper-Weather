// Sprache der Texte auf dem Display: Deutsch oder Englisch.
// Die Texte stehen an ihrer Verwendungsstelle, tr() waehlt den passenden.
#pragma once

#include <stdint.h>

// Voreinstellung fuer neue Geraete (Build mit -DSPRACHE_STANDARD=0: Deutsch). Geraete, die
// schon vor der Spracheinstellung eingerichtet waren, bleiben auf Deutsch (einstellungen.cpp).
#ifndef SPRACHE_STANDARD
#define SPRACHE_STANDARD 1
#endif

enum class Sprache : uint8_t { De = 0, En = 1 };

void setzeSprache(Sprache s);
Sprache sprache();

inline bool englisch() { return sprache() == Sprache::En; }
inline const char *tr(const char *de, const char *en) { return englisch() ? en : de; }

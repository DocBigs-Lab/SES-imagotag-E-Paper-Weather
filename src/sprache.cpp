#include "sprache.h"

static Sprache aktuell = (Sprache)SPRACHE_STANDARD;

void setzeSprache(Sprache s) { aktuell = s; }
Sprache sprache() { return aktuell; }

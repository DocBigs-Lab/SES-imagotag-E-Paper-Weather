#include "ansicht.h"

#include <EpdCommon.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <math.h>
#include <qrcode.h>

#include "icons.h"
#include "sprache.h"
#include "textde.h"

void ansichtMitGelb(bool an) { symboleMitGelb(an); }

static const char *const WT_KURZ_DE[7] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
static const char *const WT_LANG_DE[7] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
static const char *const MONAT_DE[12] = {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli",
                                         "August", "September", "Oktober", "November", "Dezember"};
static const char *const WT_KURZ_EN[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
static const char *const WT_LANG_EN[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *const MONAT_EN[12] = {"January", "February", "March", "April", "May", "June", "July",
                                         "August", "September", "October", "November", "December"};

static const char *wtKurz(int t) { return (englisch() ? WT_KURZ_EN : WT_KURZ_DE)[t % 7]; }
static const char *wtLang(int t) { return (englisch() ? WT_LANG_EN : WT_LANG_DE)[t % 7]; }
static const char *monat(int m) { return (englisch() ? MONAT_EN : MONAT_DE)[m % 12]; }

static const GFXfont *const S9 = &FreeSans9pt7b;
static const GFXfont *const S12 = &FreeSans12pt7b;
static const GFXfont *const B9 = &FreeSansBold9pt7b;
static const GFXfont *const B12 = &FreeSansBold12pt7b;
static const GFXfont *const B18 = &FreeSansBold18pt7b;
static const GFXfont *const B24 = &FreeSansBold24pt7b;

// ---------- Layout je Panelgroesse ------------------------------------------------
// y-Werte von Texten sind Grundlinien, ausser bei der Standardschrift (nullptr): obere Kante.

struct Layout {
    int16_t w, h, rand;

    // Kopfzeile (rot): Ort links, Datum rechts
    int16_t kopfH;
    const GFXfont *fOrt; int16_t ortY;
    const GFXfont *fDatum; int16_t datumY;

    // Jetzt (links oben)
    int16_t obenY1;                          // Ende des oberen Bereichs
    int16_t symX, symY, symS;                // Wettersymbol: Mitte und Groesse
    const GFXfont *fTemp; int16_t tempX, tempY;
    const GFXfont *fJetzt; int16_t gefX, gefY, textX, textY;
    int16_t trennX;                          // senkrechte Linie zwischen Jetzt und Heute

    // Heute (rechts oben): Raster 2 x 3 oder kompakt 4 Zeilen
    bool kompakt;
    int16_t hx1, hx2, hy, hdy;
    const GFXfont *fTitel, *fWert; int16_t titelDy, wertDy;

    // Verlauf
    int16_t kurveY1; int stunden; int16_t kx0; float linie;

    // Tage
    int16_t tageY1; int tage;
    const GFXfont *fTag, *fTmax, *fTmin, *fRegen;   // fRegen nullptr: keine Regenzeile
    int16_t tagDy, symDy, symTS, tempDy, regenDy;

    // Fusszeile
    const GFXfont *fFuss; int16_t fussY;

    // Einrichtung
    const GFXfont *fGross, *fText, *fUrl; int16_t zeile, qrModul;

    // Breites Panel (5,81"): links Jetzt ueber Heute (Trennlinie bei obenY1, nur links),
    // rechts der Verlauf bis kurveY1 und darunter die Tage bis tageY1, getrennt bei trennX
    bool breit;
};

static const Layout L800 = {
    800, 480, 16,
    46, B18, 34, S12, 31,
    198, 82, 122, 124, B24, 162, 112, S12, 164, 148, 164, 180, 400,
    false, 424, 612, 52, 48, S9, B12, 16, 42,
    324, 48, 52, 3.0f,
    452, 6, B12, B12, S12, S9, 26, 60, 50, 106, 124,
    S9, 471,
    B18, S12, B12, 38, 7,
};

static const Layout L600 = {
    600, 448, 14,
    42, B18, 31, S12, 29,
    180, 56, 102, 88, B24, 112, 98, S12, 114, 134, 14, 168, 300,
    false, 314, 456, 46, 44, S9, B9, 15, 36,
    302, 48, 46, 2.5f,
    420, 5, B12, B12, S12, S9, 24, 54, 42, 94, 112,
    S9, 440,
    B18, S12, B12, 34, 5,
};

static const Layout L400 = {
    400, 300, 8,
    30, B12, 22, S9, 20,
    118, 34, 68, 52, B18, 70, 72, S9, 72, 94, 8, 113, 200,
    true, 208, 266, 50, 20, S9, B9, 0, 0,
    210, 24, 34, 2.0f,
    288, 4, B9, B9, S9, nullptr, 16, 40, 30, 72, 0,
    nullptr, 291,
    B12, S9, B9, 22, 3,
};

static const Layout L720 = {
    720, 256, 10,
    32, B12, 23, S9, 22,
    136, 44, 80, 60, B24, 88, 88, S9, 90, 110, 10, 128, 250,
    true, 10, 80, 156, 22, S9, B9, 0, 0,
    142, 24, 34, 2.0f,
    242, 4, B9, B9, S9, S9, 16, 41, 30, 72, 90,
    nullptr, 246,
    B18, S12, B12, 26, 5,
    true,
};

static const Layout &layoutFuer(const Adafruit_GFX &g) {
    if (g.width() >= 700 && g.height() < 300) return L720;
    if (g.width() >= 800) return L800;
    if (g.width() >= 600) return L600;
    return L400;
}

// ---------- Hilfen -------------------------------------------------------------

// Zahl mit Komma (Englisch: Punkt); nachkomma = 0 oder 1. "-0" wird zu "0".
static void zahl(char *buf, size_t n, float v, int nachkomma) {
    if (isnan(v)) {
        snprintf(buf, n, "--");
        return;
    }
    float f = nachkomma ? roundf(v * 10) / 10 : roundf(v);
    if (f == 0) f = 0;
    snprintf(buf, n, nachkomma ? "%.1f" : "%.0f", f);
    if (!englisch())
        for (char *p = buf; *p; p++) if (*p == '.') *p = ',';
}

static void grad(char *buf, size_t n, float v, int nachkomma) {
    char z[16];
    zahl(z, sizeof z, v, nachkomma);
    snprintf(buf, n, "%s°", z);
}

static const char *himmelsrichtung(int g) {
    static const char *const de[8] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
    static const char *const en[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    return (englisch() ? en : de)[((g % 360) + 360 + 22) / 45 % 8];
}

static void gestrichelt(Adafruit_GFX &g, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t f, int an = 4, int aus = 4) {
    if (y0 == y1) {
        for (int16_t x = x0; x <= x1; x += an + aus) g.drawFastHLine(x, y0, min<int16_t>(an, x1 - x + 1), f);
    } else {
        for (int16_t y = y0; y <= y1; y += an + aus) g.drawFastVLine(x0, y, min<int16_t>(an, y1 - y + 1), f);
    }
}

// Normale Schrift zur fetten gleicher Groesse, sonst die kleinere
static const GFXfont *schmaler(const GFXfont *f) {
    if (f == B9) return S9;
    if (f == B12) return S12;
    if (f == S12) return S9;
    if (f == B18) return B12;
    return f;
}

// Font setzen, bei zu breitem Text eine Stufe schmaler
static void passendeSchrift(Adafruit_GFX &g, const GFXfont *f, const char *s, int16_t maxW) {
    g.setFont(f);
    if (textBreite(g, s) > maxW) g.setFont(schmaler(f));
}

// Text am Ende kuerzen (ganze UTF-8-Zeichen), bis er in maxW passt
static void kuerzen(Adafruit_GFX &g, char *s, int16_t maxW) {
    size_t n = strlen(s);
    while (n > 0 && textBreite(g, s) > maxW) {
        do { n--; } while (n > 0 && ((uint8_t)s[n] & 0xC0) == 0x80);
        s[n] = 0;
    }
}

// "Samstag, 21. November 2026" bzw. "Saturday, 21 November 2026"
static void datumLang(char *s, size_t n, const struct tm &t) {
    snprintf(s, n, tr("%s, %d. %s %d", "%s, %d %s %d"), wtLang(t.tm_wday), t.tm_mday, monat(t.tm_mon), t.tm_year + 1900);
}

// "Sa, 21.11.2026" bzw. "Sat, 21 Nov 2026"
static void datumKurz(char *s, size_t n, const struct tm &t) {
    if (englisch()) snprintf(s, n, "%s, %d %.3s %d", wtKurz(t.tm_wday), t.tm_mday, monat(t.tm_mon), t.tm_year + 1900);
    else snprintf(s, n, "%s, %d.%d.%d", wtKurz(t.tm_wday), t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
}

// ---------- Bereiche -------------------------------------------------------------

static void kopf(Adafruit_GFX &e, const Layout &L, const char *ort, const struct tm *t) {
    e.fillRect(0, 0, L.w, L.kopfH, EPD_RED);
    char d[48] = "";
    int16_t dw = 0;
    if (t) {
        e.setFont(L.fDatum);
        datumLang(d, sizeof d, *t);
        e.setFont(L.fOrt);
        int16_t ow = textBreite(e, ort);
        e.setFont(L.fDatum);
        if (ow + 24 + textBreite(e, d) > L.w - 2 * L.rand)
            datumKurz(d, sizeof d, *t);
        dw = textBreite(e, d);
        textDe(e, L.w - L.rand, L.datumY, d, EPD_WHITE, RECHTS);
    }
    char o[64];
    snprintf(o, sizeof o, "%s", ort);
    e.setFont(L.fOrt);
    kuerzen(e, o, L.w - 2 * L.rand - (dw ? dw + 24 : 0));
    textDe(e, L.rand, L.ortY, o, EPD_WHITE);
}

static void jetzt(Adafruit_GFX &e, const Layout &L, const Wetter &w) {
    zeichneSymbol(e, w.code, w.tag, L.symX, L.symY, L.symS);
    char s[48], z[16];
    e.setFont(L.fTemp);
    grad(s, sizeof s, w.temp, 1);
    textDe(e, L.tempX, L.tempY, s, w.temp <= 0 ? EPD_RED : EPD_BLACK);

    e.setFont(L.fJetzt);
    grad(z, sizeof z, w.gefuehlt, 0);
    snprintf(s, sizeof s, tr("gefühlt %s", "feels like %s"), z);
    textDe(e, L.gefX, L.gefY, s, EPD_BLACK);

    const char *txt = wetterText(w.code);
    passendeSchrift(e, L.fJetzt, txt, L.trennX - 8 - L.textX);
    textDe(e, L.textX, L.textY, txt, EPD_BLACK);
}

// Ein Feld im Raster "Heute": kleine Bezeichnung, darunter der Wert fett
static void feld(Adafruit_GFX &e, const Layout &L, int16_t x, int16_t y, int16_t maxW, const char *titel,
                 const char *wert, uint16_t farbe = EPD_BLACK) {
    e.setFont(L.fTitel);
    textDe(e, x, y + L.titelDy, titel, EPD_BLACK);
    passendeSchrift(e, L.fWert, wert, maxW);
    textDe(e, x, y + L.wertDy, wert, farbe);
}

// Raster 2 Spalten x 3 Zeilen rechts oben (7,4" und 5,65")
static void heute(Adafruit_GFX &e, const Layout &L, const Wetter &w) {
    const int16_t x1 = L.hx1, x2 = L.hx2, y1 = L.hy, dy = L.hdy;
    const int16_t b1 = x2 - x1 - 8, b2 = L.w - 4 - x2;
    char s[48], a[16], b[16];

    grad(a, sizeof a, w.dMax[0], 0);
    grad(b, sizeof b, w.dMin[0], 0);
    snprintf(s, sizeof s, "%s / %s", a, b);
    feld(e, L, x1, y1, b1, tr("Heute max / min", "Today max / min"), s);

    snprintf(s, sizeof s, "%s - %s", w.dAufgang[0], w.dUntergang[0]);
    feld(e, L, x2, y1, b2, tr("Sonne", "Sun"), s);

    zahl(a, sizeof a, w.dRegen[0], 1);
    snprintf(s, sizeof s, "%s mm  %d %%", a, w.dRisiko[0]);
    feld(e, L, x1, y1 + dy, b1, tr("Regen, Risiko", "Rain, chance"), s, w.dRisiko[0] >= 70 ? EPD_RED : EPD_BLACK);

    snprintf(s, sizeof s, "%.0f / %.0f km/h %s", w.wind, w.boeen, himmelsrichtung(w.windRichtung));
    feld(e, L, x2, y1 + dy, b2, tr("Wind / Böen", "Wind / gusts"), s, w.boeen >= 60 ? EPD_RED : EPD_BLACK);

    snprintf(s, sizeof s, "%d %%", w.feuchte);
    feld(e, L, x1, y1 + 2 * dy, b1, tr("Luftfeuchte", "Humidity"), s);

    zahl(a, sizeof a, w.dUv[0], 0);
    feld(e, L, x2, y1 + 2 * dy, b2, tr("UV-Index", "UV index"), a, w.dUv[0] >= 6 ? EPD_RED : EPD_BLACK);
}

// Vier Zeilen "Bezeichnung  Wert" (4,2")
static void heuteKompakt(Adafruit_GFX &e, const Layout &L, const Wetter &w) {
    const int16_t maxW = (L.breit ? L.trennX - 8 : L.w - L.rand) - L.hx2;
    char s[48], a[16], b[16];
    auto zeile = [&](int i, const char *titel, const char *wert, uint16_t farbe) {
        int16_t y = L.hy + i * L.hdy;
        e.setFont(L.fTitel);
        textDe(e, L.hx1, y, titel, EPD_BLACK);
        passendeSchrift(e, L.fWert, wert, maxW);
        textDe(e, L.hx2, y, wert, farbe);
    };

    grad(a, sizeof a, w.dMax[0], 0);
    grad(b, sizeof b, w.dMin[0], 0);
    snprintf(s, sizeof s, "%s / %s", a, b);
    zeile(0, tr("Heute", "Today"), s, EPD_BLACK);
    if (w.dUv[0] >= 6) {   // hohen UV-Index rot hinter max/min
        zahl(a, sizeof a, w.dUv[0], 0);
        snprintf(b, sizeof b, "  UV %s", a);
        e.setFont(L.fTitel);
        textDe(e, b, EPD_RED);
    }

    zahl(a, sizeof a, w.dRegen[0], 1);
    snprintf(s, sizeof s, "%s mm  %d %%", a, w.dRisiko[0]);
    zeile(1, tr("Regen", "Rain"), s, w.dRisiko[0] >= 70 ? EPD_RED : EPD_BLACK);

    snprintf(s, sizeof s, "%.0f / %.0f km/h %s", w.wind, w.boeen, himmelsrichtung(w.windRichtung));
    zeile(2, "Wind", s, w.boeen >= 60 ? EPD_RED : EPD_BLACK);

    snprintf(s, sizeof s, "%s - %s", w.dAufgang[0], w.dUntergang[0]);
    zeile(3, tr("Sonne", "Sun"), s, EPD_BLACK);
}

// Temperaturkurve (schwarz) und Niederschlag (rote Balken)
// im Bereich x0..x1, y0..y1
static void verlauf(Adafruit_GFX &e, const Layout &L, const Wetter &w, int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    const int n = min(w.nh, L.stunden);
    if (n < 2) return;
    const int16_t py0 = y0 + 22, py1 = y1 - 22, px1 = x1 - L.rand;

    float tmin = 1e9, tmax = -1e9, pmax = 0;
    for (int i = 0; i < n; i++) {
        if (!isnan(w.hTemp[i])) {
            tmin = min(tmin, w.hTemp[i]);
            tmax = max(tmax, w.hTemp[i]);
        }
        pmax = max(pmax, w.hRegen[i]);
    }
    tmin = floorf(tmin) - 1;
    tmax = ceilf(tmax) + 1;
    const float spanne = py1 - py0 < 60 ? 4 : 6;   // Mindestspanne in Grad
    if (tmax - tmin < spanne) {
        float m = (tmax + tmin) / 2;
        tmin = floorf(m - spanne / 2);
        tmax = tmin + spanne;
    }
    float pskala = max(pmax, 1.0f);   // volle Hoehe = mind. 1 mm/h

    // linker Rand nach der breitesten Beschriftung, z. B. "-12°"
    e.setFont(S9);
    char a[12], b[12];
    grad(a, sizeof a, tmin, 0);
    grad(b, sizeof b, tmax, 0);
    const int16_t px0 = x0 + max<int16_t>(L.kx0, 4 + max(textBreite(e, a), textBreite(e, b)) + 8);
    const float schritt = (float)(px1 - px0) / (n - 1);

    auto xi = [&](int i) { return px0 + i * schritt; };
    auto yt = [&](float t) { return py1 - (t - tmin) / (tmax - tmin) * (py1 - py0); };

    // Regenbalken
    int16_t bw = max<int16_t>(2, (int16_t)schritt - 3);
    for (int i = 0; i < n; i++) {
        if (w.hRegen[i] < 0.05f) continue;
        int16_t h = max<int16_t>(2, lroundf(w.hRegen[i] / pskala * (py1 - py0) * 0.6f));
        e.fillRect(lroundf(xi(i)) - bw / 2, py1 - h, bw, h, EPD_RED);
    }

    // Temperatur-Raster und Beschriftung; Abstand der Linien mind. 14 px
    float raster = (tmax - tmin) > 16 ? 5 : ((tmax - tmin) > 8 ? 4 : 2);
    while ((py1 - py0) * raster / (tmax - tmin) < 14) raster *= 2;
    for (float t = ceilf(tmin / raster) * raster; t <= tmax; t += raster) {
        int16_t y = lroundf(yt(t));
        gestrichelt(e, px0, y, px1, y, EPD_BLACK, 1, 5);
        char s[12];
        grad(s, sizeof s, t, 0);
        textDe(e, px0 - 8, y + 6, s, EPD_BLACK, RECHTS);
    }
    if (tmin < 0 && tmax > 0) gestrichelt(e, px0, lroundf(yt(0)), px1, lroundf(yt(0)), EPD_RED, 6, 4);

    // Legende Regen rechts oben (Position vorab, damit Tagesnamen nicht hineinragen)
    char z[16], leg[40];
    zahl(z, sizeof z, pmax, 1);
    snprintf(leg, sizeof leg, L.kompakt ? "%s mm/h" : tr("Regen bis %s mm/h", "Rain up to %s mm/h"), z);
    int16_t legX = px1 - textBreite(e, leg) - 18;
    e.fillRect(legX, py0 - 16, 10, 10, EPD_RED);
    textDe(e, px1, py0 - 6, leg, EPD_RED, RECHTS);

    // Tagesgrenzen und Stunden
    // "Heute" nur, wenn es vor die erste Mitternachtslinie passt (abends kurz davor nicht)
    int16_t heuteBis = legX - 10;
    for (int i = 1; i < n; i++)
        if (w.hStunde[i] == 0) { heuteBis = lroundf(xi(i)) - 6; break; }
    const char *heute = tr("Heute", "Today");
    if (px0 + 4 + textBreite(e, heute) <= heuteBis) textDe(e, px0 + 4, py0 - 6, heute, EPD_BLACK);
    for (int i = 0; i < n; i++) {
        int16_t x = lroundf(xi(i));
        if (w.hStunde[i] == 0 && i > 0) {
            gestrichelt(e, x, py0 - 18, x, py1, EPD_BLACK, 3, 3);
            const char *name = wtLang(w.hWochentag[i]);
            if (x + 5 + textBreite(e, name) > legX - 10) name = wtKurz(w.hWochentag[i]);
            if (x + 5 + textBreite(e, name) <= legX - 10) textDe(e, x + 5, py0 - 6, name, EPD_BLACK);
        }
        if (w.hStunde[i] % 6 == 0) {
            char s[8];
            snprintf(s, sizeof s, tr("%d Uhr", "%d:00"), w.hStunde[i]);
            e.drawFastVLine(x, py1, 4, EPD_BLACK);
            int16_t sb = textBreite(e, s);
            if (x - sb / 2 >= x0 && x + sb / 2 <= x1 - 2) textDe(e, x, py1 + 18, s, EPD_BLACK, MITTE);
        }
    }
    e.drawFastHLine(px0, py1, px1 - px0 + 1, EPD_BLACK);

    // Kurve
    for (int i = 1; i < n; i++) {
        if (isnan(w.hTemp[i - 1]) || isnan(w.hTemp[i])) continue;
        dickeLinie(e, xi(i - 1), yt(w.hTemp[i - 1]), xi(i), yt(w.hTemp[i]), L.linie, EPD_BLACK);
    }
}

// Spalten im Bereich x0..x1, y0..y1
static void tage(Adafruit_GFX &e, const Layout &L, const Wetter &w, int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    const int anzahl = min(L.tage, w.nd - 1);
    if (anzahl < 1) return;
    const int16_t spalte = (x1 - x0) / anzahl;
    for (int k = 0; k < anzahl; k++) {
        int d = k + 1;
        int16_t cx = x0 + k * spalte + spalte / 2;
        if (k > 0) gestrichelt(e, x0 + k * spalte, y0 + 10, x0 + k * spalte, y1 - 8, EPD_BLACK, 2, 4);

        e.setFont(L.fTag);
        textDe(e, cx, y0 + L.tagDy, wtKurz(w.dWochentag[d]), w.dWochentag[d] == 0 ? EPD_RED : EPD_BLACK, MITTE);

        zeichneSymbol(e, w.dCode[d], true, cx, y0 + L.symDy, L.symTS);

        // "13° / 5°": max fett, min normal (rot bei Frost)
        char mx[16], mn[16];
        grad(mx, sizeof mx, w.dMax[d], 0);
        grad(mn, sizeof mn, w.dMin[d], 0);
        e.setFont(L.fTmax);
        int16_t b1 = textBreite(e, mx);
        e.setFont(L.fTmin);
        int16_t b2 = textBreite(e, " / "), b3 = textBreite(e, mn);
        int16_t x = cx - (b1 + b2 + b3) / 2;
        e.setFont(L.fTmax);
        textDe(e, x, y0 + L.tempDy, mx, w.dMax[d] <= 0 ? EPD_RED : EPD_BLACK);
        e.setFont(L.fTmin);
        textDe(e, " / ", EPD_BLACK);
        textDe(e, mn, w.dMin[d] < 0 ? EPD_RED : EPD_BLACK);

        if (L.fRegen) {
            char z[16], s[32];
            zahl(z, sizeof z, w.dRegen[d], w.dRegen[d] < 10 ? 1 : 0);
            snprintf(s, sizeof s, spalte < 130 ? "%s mm %d %%" : "%s mm  %d %%", z, w.dRisiko[d]);
            e.setFont(L.fRegen);
            textDe(e, cx, y0 + L.regenDy, s, w.dRisiko[d] >= 70 ? EPD_RED : EPD_BLACK, MITTE);
        }
    }
}

// Batteriesymbol wie im Projekt esp32c6-epaper-weather-calendar: Rahmen mit Pluspol, Fuellung
// nach Ladestand. (x, y) = links oben, Breite inklusive Pol.
static int16_t akkuSymbolB(bool klein) { return klein ? 18 : 25; }

static void akkuSymbol(Adafruit_GFX &e, int16_t x, int16_t y, bool klein, int prozent, uint16_t f) {
    const int16_t bw = klein ? 16 : 22, bh = klein ? 8 : 12, pol = klein ? 2 : 3;
    e.drawRect(x, y, bw, bh, f);
    e.fillRect(x + bw, y + bh / 3, pol, bh - 2 * (bh / 3), f);
    const int16_t voll = (bw - 4) * (prozent < 0 ? 0 : prozent > 100 ? 100 : prozent) / 100;
    if (voll > 0) e.fillRect(x + 2, y + 2, voll, bh - 4, f);
}

static void fuss(Adafruit_GFX &e, const Layout &L, const struct tm &t, const char *adresse, bool rot, int akku) {
    e.drawFastHLine(0, L.tageY1, L.w, EPD_BLACK);
    e.setFont(L.fFuss);
    e.setTextSize(1);
    const char *quelle = L.fFuss ? tr("Daten: Open-Meteo.com", "Data: Open-Meteo.com") : "Open-Meteo.com";
    char s[32];
    snprintf(s, sizeof s, L.fFuss ? tr("aktualisiert %02d:%02d", "updated %02d:%02d") : "%02d:%02d", t.tm_hour, t.tm_min);
    int16_t links = textBreite(e, quelle), rechts = textBreite(e, s);
    textDe(e, L.rand, L.fussY, quelle, EPD_BLACK);
    textDe(e, L.w - L.rand, L.fussY, s, EPD_BLACK, RECHTS);
    if (akku >= 0) {
        // "80 %" und Symbol als Gruppe in der Bildmitte; Standardschrift: y ist die Oberkante
        const bool klein = !L.fFuss;
        char p[8];
        snprintf(p, sizeof p, "%d %%", akku);
        const int16_t pw = textBreite(e, p), gw = pw + 5 + akkuSymbolB(klein), x = L.w / 2 - gw / 2;
        const uint16_t f = rot ? EPD_RED : EPD_BLACK;
        textDe(e, x, L.fussY, p, f);
        akkuSymbol(e, x + pw + 5, klein ? L.fussY - 1 : L.fussY - 12, klein, akku, f);
    } else if (adresse && *adresse) {
        // In der Bildmitte, sonst mittig in der Luecke zwischen links und rechts
        int16_t aw = textBreite(e, adresse);
        int16_t x0 = L.rand + links + 20, x1 = L.w - L.rand - rechts - 20;
        int16_t x = L.w / 2;
        if (x - aw / 2 < x0 || x + aw / 2 > x1) x = (x0 + x1) / 2;
        if (aw <= x1 - x0) textDe(e, x, L.fussY, adresse, rot ? EPD_RED : EPD_BLACK, MITTE);
    }
}

// ---------- oeffentlich ------------------------------------------------------------

void zeichneWetter(Adafruit_GFX &g, const Wetter &w, const struct tm &t, const char *ort, const char *mitte,
                   bool mitteRot, int akku) {
    const Layout &L = layoutFuer(g);
    g.setTextWrap(false);
    g.fillScreen(EPD_WHITE);
    kopf(g, L, ort, &t);
    jetzt(g, L, w);
    if (L.kompakt) heuteKompakt(g, L, w);
    else heute(g, L, w);
    if (L.breit) {
        g.drawFastVLine(L.trennX, L.kopfH, L.tageY1 - L.kopfH, EPD_BLACK);
        g.drawFastHLine(L.rand, L.obenY1, L.trennX - 2 * L.rand, EPD_BLACK);
        verlauf(g, L, w, L.trennX, L.kopfH, L.w, L.kurveY1);
        g.drawFastHLine(L.trennX, L.kurveY1, L.w - L.trennX, EPD_BLACK);
        tage(g, L, w, L.trennX, L.kurveY1, L.w, L.tageY1);
    } else {
        g.drawFastVLine(L.trennX, L.kopfH + 10, L.obenY1 - L.kopfH - 18, EPD_BLACK);
        g.drawFastHLine(0, L.obenY1, L.w, EPD_BLACK);
        verlauf(g, L, w, 0, L.obenY1, L.w, L.kurveY1);
        g.drawFastHLine(0, L.kurveY1, L.w, EPD_BLACK);
        tage(g, L, w, 0, L.kurveY1, L.w, L.tageY1);
    }
    fuss(g, L, t, mitte, mitteRot, akku);
}

void zeichneFehler(Adafruit_GFX &g, const char *ort, const char *text, const char *hinweis, const char *titel) {
    const Layout &L = layoutFuer(g);
    g.setTextWrap(false);
    g.fillScreen(EPD_WHITE);
    if (!titel) titel = tr("Keine Wetterdaten", "No weather data");
    kopf(g, L, ort, nullptr);
    int16_t mitte = (L.kopfH + L.h) / 2;
    g.setFont(L.fText);
    textDe(g, L.w / 2, mitte - L.zeile, titel, EPD_BLACK, MITTE);
    passendeSchrift(g, L.fText, text, L.w - 2 * L.rand);
    textDe(g, L.w / 2, mitte, text, EPD_RED, MITTE);
    if (hinweis && *hinweis) {
        passendeSchrift(g, L.fText, hinweis, L.w - 2 * L.rand);
        textDe(g, L.w / 2, mitte + 2 * L.zeile, hinweis, EPD_BLACK, MITTE);
    }
}

void zeichneEinrichtung(Adafruit_GFX &g, const EinrichtungInfo &info) {
    const Layout &L = layoutFuer(g);
    g.setTextWrap(false);
    g.fillScreen(EPD_WHITE);
    kopf(g, L, tr("Wetterstation einrichten", "Weather station setup"), nullptr);

    // QR-Code zum Verbinden mit dem offenen WLAN (Version 3, 29 x 29 Module)
    char wifi[80];
    snprintf(wifi, sizeof wifi, "WIFI:T:nopass;S:%s;;", info.apName);
    QRCode qr;
    uint8_t daten[qrcode_getBufferSize(3)];
    qrcode_initText(&qr, daten, 3, ECC_LOW, wifi);
    const int16_t m = L.qrModul, qs = qr.size * m;
    const int16_t fussH = L.fFuss ? L.h - L.tageY1 : 12;
    const int16_t qx = 2 * L.rand, qy = L.kopfH + (L.h - L.kopfH - fussH - qs) / 2;
    for (uint8_t y = 0; y < qr.size; y++)
        for (uint8_t x = 0; x < qr.size; x++)
            if (qrcode_getModule(&qr, x, y)) g.fillRect(qx + x * m, qy + y * m, m, m, EPD_BLACK);

    // Anleitung rechts daneben, senkrecht mittig zum QR-Code
    const int16_t tx = qx + qs + 2 * L.rand, z = L.zeile, maxW = L.w - L.rand - tx;
    int16_t y = qy + qs / 2 - 2 * z;
    g.setFont(L.fText);
    textDe(g, tx, y, tr("1. Mit diesem WLAN verbinden:", "1. Connect to this Wi-Fi:"), EPD_BLACK);
    passendeSchrift(g, L.fGross, info.apName, maxW);
    textDe(g, tx, y + z + z / 4, info.apName, EPD_RED);
    g.setFont(L.fText);
    textDe(g, tx, y + 2 * z + z / 2, tr("2. Die Einstellungen öffnen sich,", "2. The settings page opens,"), EPD_BLACK);
    textDe(g, tx, y + 3 * z + z / 2, tr("sonst im Browser aufrufen:", "if not, open in a browser:"), EPD_BLACK);
    passendeSchrift(g, L.fUrl, info.url, maxW);
    textDe(g, tx, y + 4 * z + z / 2, info.url, EPD_BLACK);

    // Grund oberhalb der Fusszeile, Fusszeile mit Panel und Version
    if (info.grund && *info.grund) {
        passendeSchrift(g, L.fText, info.grund, L.w - 2 * L.rand);
        textDe(g, L.w / 2, L.h - fussH - z / 2, info.grund, EPD_RED, MITTE);
    }
    g.drawFastHLine(0, L.h - fussH, L.w, EPD_BLACK);
    g.setFont(L.fFuss);
    g.setTextSize(1);
    if (info.fuss) textDe(g, L.rand, L.fussY, info.fuss, EPD_BLACK);
}

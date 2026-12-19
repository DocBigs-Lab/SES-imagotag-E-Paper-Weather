// Vorschau des Layouts auf dem Rechner: zeichnet alle Bilder fuer die vier
// Panelgroessen als BMP (7,4" zusaetzlich mit Gelb), auf Deutsch und Englisch (Dateiname mit -en). Aufruf: tools/vorschau/vorschau.sh
#include <Adafruit_GFX.h>
#include <EpdCommon.h>
#include <vector>

#include "ansicht.h"
#include "sprache.h"

class Leinwand : public Adafruit_GFX {
public:
    Leinwand(int16_t w, int16_t h) : Adafruit_GFX(w, h), px(w * h, 0) {}
    void drawPixel(int16_t x, int16_t y, uint16_t c) override {
        if (x >= 0 && y >= 0 && x < width() && y < height()) px[y * width() + x] = c;
    }
    void speichere(const char *datei) {
        int w = width(), h = height(), zeile = (w * 3 + 3) & ~3;
        FILE *f = fopen(datei, "wb");
        uint32_t groesse = 54 + zeile * h;
        uint8_t k[54] = {'B', 'M'};
        memcpy(k + 2, &groesse, 4);
        k[10] = 54; k[14] = 40;
        memcpy(k + 18, &w, 4); memcpy(k + 22, &h, 4);
        k[26] = 1; k[28] = 24;
        fwrite(k, 1, 54, f);
        std::string z(zeile, 0);
        for (int y = h - 1; y >= 0; y--) {
            for (int x = 0; x < w; x++) {
                uint16_t c = px[y * w + x];
                uint8_t r = c == EPD_BLACK ? 0x20 : c == EPD_RED ? 0xC8 : c == EPD_YELLOW ? 0xF0 : 0xF2;
                uint8_t g = c == EPD_BLACK ? 0x20 : c == EPD_RED ? 0x18 : c == EPD_YELLOW ? 0xC0 : 0xF0;
                uint8_t b = c == EPD_BLACK ? 0x20 : c == EPD_RED ? 0x20 : c == EPD_YELLOW ? 0x10 : 0xE8;
                z[x * 3] = b; z[x * 3 + 1] = g; z[x * 3 + 2] = r;
            }
            fwrite(z.data(), 1, zeile, f);
        }
        fclose(f);
    }
    std::vector<uint16_t> px;
};

static Wetter beispiel(int variante) {
    Wetter w;
    w.temp = variante ? -12.3f : 4.3f;
    w.gefuehlt = variante ? -18 : 1;
    w.feuchte = 87;
    w.code = variante ? 86 : 61;
    w.tag = !variante;
    w.wind = 23; w.boeen = variante ? 74 : 41; w.windRichtung = 230;
    w.nh = 48;
    for (int i = 0; i < 48; i++) {
        int std = (14 + i) % 24;
        w.hStunde[i] = std;
        w.hWochentag[i] = (std + i < 10 + i) ? 0 : 0;
        w.hWochentag[i] = i < 10 ? 6 : (i < 34 ? 0 : 1);   // Sa, So, Mo
        float basis = variante ? -14 : 3;
        w.hTemp[i] = basis + 5 * sinf((std - 9) / 24.0f * 2 * (float)M_PI);
        w.hRegen[i] = (i > 4 && i < 12) ? 0.3f * (i - 4) : (i > 30 && i < 34 ? 0.4f : 0);
    }
    const int codes[7] = {61, 3, 95, 0, 71, 45, 2};
    const int wt[7] = {6, 0, 1, 2, 3, 4, 5};
    w.nd = 7;
    for (int d = 0; d < 7; d++) {
        w.dCode[d] = codes[d];
        w.dWochentag[d] = wt[d];
        w.dMax[d] = (variante ? -8 : 8) + d;
        w.dMin[d] = (variante ? -19 : -2) + d;
        w.dRegen[d] = d == 2 ? 12.4f : d * 0.7f;
        w.dRisiko[d] = d == 2 ? 90 : d * 10;
        w.dUv[d] = variante ? 7 : 2;
        strcpy(w.dAufgang[d], "07:48");
        strcpy(w.dUntergang[d], "16:12");
    }
    return w;
}

int main(int argc, char **argv) {
    const char *ziel = argc > 1 ? argv[1] : ".";
    const int16_t groessen[4][2] = {{800, 480}, {720, 256}, {600, 448}, {400, 300}};
    struct tm t = {};
    t.tm_year = 2026 - 1900; t.tm_mon = 10; t.tm_mday = 21; t.tm_wday = 6; t.tm_hour = 14; t.tm_min = 1;
    char datei[256];
    for (Sprache sp : {Sprache::De, Sprache::En}) {
    setzeSprache(sp);
    const char *en = englisch() ? "-en" : "";
    const bool e = englisch();
    for (auto &g : groessen) {
        Leinwand l(g[0], g[1]);
        Wetter w = beispiel(0);
        zeichneWetter(l, w, t, "Hamburg", "192.168.178.42");
        snprintf(datei, sizeof datei, "%s/wetter-%d%s.bmp", ziel, g[0], en); l.speichere(datei);
        if (g[0] == 800) {   // 7,4" BWRY: Sonne und Blitz gelb
            ansichtMitGelb(true);
            zeichneWetter(l, w, t, "Hamburg", "192.168.178.42");
            snprintf(datei, sizeof datei, "%s/wetter-800y%s.bmp", ziel, en); l.speichere(datei);
            Wetter w3 = beispiel(0);
            w3.code = 1;
            zeichneWetter(l, w3, t, "Hamburg", "192.168.178.42");
            snprintf(datei, sizeof datei, "%s/sonne-800y%s.bmp", ziel, en); l.speichere(datei);
            ansichtMitGelb(false);
        }

        Wetter w2 = beispiel(1);
        zeichneWetter(l, w2, t, "Garmisch-Partenkirchen", "192.168.178.42");
        snprintf(datei, sizeof datei, "%s/frost-%d%s.bmp", ziel, g[0], en); l.speichere(datei);
        zeichneWetter(l, w, t, "Hamburg", e ? "No data since 14:30" : "Keine Daten seit 14:30", true);
        snprintf(datei, sizeof datei, "%s/stoerung-%d%s.bmp", ziel, g[0], en); l.speichere(datei);
        zeichneWetter(l, w, t, "Hamburg", "", false, 60);
        snprintf(datei, sizeof datei, "%s/akkusymbol-%d%s.bmp", ziel, g[0], en); l.speichere(datei);

        zeichneFehler(l, "Hamburg", e ? "Server unreachable" : "Server nicht erreichbar",
                      e ? "Settings: http://192.168.178.42" : "Einstellungen: http://192.168.178.42");
        snprintf(datei, sizeof datei, "%s/fehler-%d%s.bmp", ziel, g[0], en); l.speichere(datei);

        if (g[0] == 600) {
            zeichneWetter(l, w, t, "HomeSweetHome", "", true, 25);
            snprintf(datei, sizeof datei, "%s/akku-600%s.bmp", ziel, en); l.speichere(datei);
            if (e) zeichneFehler(l, "HomeSweetHome", "Battery empty (3.28 V)", "Please charge, then press Reset",
                                 "Weather station paused");
            else zeichneFehler(l, "HomeSweetHome", "Akku leer (3,28 V)", "Bitte laden, danach Reset drücken",
                               "Wetterstation pausiert");
            snprintf(datei, sizeof datei, "%s/akkuleer-600%s.bmp", ziel, en); l.speichere(datei);
        }

        EinrichtungInfo info{"Wetterstation-A1B2", "http://192.168.4.1", e ? "Wi-Fi \"FRITZ!Box 7590 XY\" unreachable" : "WLAN \"FRITZ!Box 7590 XY\" nicht erreichbar",
                             "7,4\" 800x480 (E2741ES083), Waveshare ESP32, Firmware 1.0.1"};
        zeichneEinrichtung(l, info);
        snprintf(datei, sizeof datei, "%s/einrichtung-%d%s.bmp", ziel, g[0], en); l.speichere(datei);
    }
    }
    return 0;
}

// Gemeinsame Schnittstelle fuer Epd74, Epd581, Epd565 und Epd42 und Erkennung des Panels
#pragma once

#include <Adafruit_GFX.h>
#include <EpdCommon.h>

enum class PanelTyp : uint8_t { Keins = 0, P74 = 1, P565 = 2, P42 = 3, P581 = 4 };

const char *panelName(PanelTyp t);

// Pins des Boards, fuer das gebaut wurde
EpdPins boardPins();
const char *boardName();

// Antwort auf Befehl 0x70 (24 Bit), gelesen per Bit-Bang ohne Treiber und Bildpuffer
uint32_t leseChipId(const EpdPins &pins);

// Panel zur Chip-ID, Keins wenn unbekannt. Gleiche Werte, die auch begin() der Bibliothek
// verlangt (SesEpaper ab 2.2.0), sonst bleibt die Hochspannung aus.
PanelTyp panelAusChipId(uint32_t id);

class Panel {
public:
    virtual ~Panel() = default;
    virtual Adafruit_GFX &gfx() = 0;
    // false: kein Speicher, OTP nicht lesbar oder Chip-ID passt nicht (dann idOk() false)
    virtual bool begin() = 0;
    // nach begin(): Chip-ID passt zur Klasse
    virtual bool idOk() const = 0;
    virtual bool display() = 0;
    virtual void setTemperature(float celsius) = 0;
    virtual uint32_t lastRefreshMs() const = 0;
    virtual PanelTyp typ() const = 0;
    // statt delay(10) beim Warten auf BUSY, fuer Light Sleep im Akkubetrieb
    virtual void setBusyCallback(EpdBusyCallback cb, void *ctx) = 0;
};

// Treiber fuer das Panel anlegen (Bildpuffer erst in begin()), nullptr bei Keins
Panel *erzeugePanel(PanelTyp t, const EpdPins &pins);

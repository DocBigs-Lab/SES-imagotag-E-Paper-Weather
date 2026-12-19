#include "panel.h"

#include <Arduino.h>
#include <Epd42.h>
#include <Epd565.h>
#include <Epd581.h>
#include <Epd74.h>
#include <Epd74Y.h>

#include "sprache.h"

const char *panelName(PanelTyp t) {
    switch (t) {
        case PanelTyp::P74:  return tr("7,4\" 800x480 (E2741ES083)", "7.4\" 800x480 (E2741ES083)");
        case PanelTyp::P74Y: return tr("7,4\" 800x480 BWRY (E2741QS0B3)", "7.4\" 800x480 BWRY (E2741QS0B3)");
        case PanelTyp::P565: return tr("5,65\" 600x448 (E2565JS0B1)", "5.65\" 600x448 (E2565JS0B1)");
        case PanelTyp::P42:  return tr("4,2\" 400x300 (E2417JS0D1)", "4.2\" 400x300 (E2417JS0D1)");
        case PanelTyp::P581: return tr("5,81\" 720x256 (E2581JS061/0G1)", "5.81\" 720x256 (E2581JS061/0G1)");
        default:             return tr("kein Panel erkannt", "no panel detected");
    }
}

EpdPins boardPins() {
#if defined(BOARD_SEENGREAT_C6)
    EpdPins p = epdPinsSeengreatC6();
#ifdef AKKU_BETRIEB
    p.busyPullup = true;   // fuer den Schlafstrom wird R2 (Pull-up an BUSY) ausgeloetet
#endif
    return p;
#else
    return EpdPins();
#endif
}

const char *boardName() {
#if defined(BOARD_SEENGREAT_C6)
    return "Seengreat ESP32-C6";
#else
    return "Waveshare ESP32";
#endif
}

// Wie readChipId() der Bibliothek und die Diagnosefirmware: Reset, warten bis BUSY
// frei ist, 0x70 senden, dann 24 Bit auf der bidirektionalen Datenleitung lesen.
uint32_t leseChipId(const EpdPins &p) {
#ifdef AKKU_BETRIEB
    pinMode(p.busy, p.busyPullup ? INPUT_PULLUP : INPUT);
#else
    pinMode(p.busy, INPUT);
#endif
    pinMode(p.rst, OUTPUT);
    pinMode(p.dc, OUTPUT);
    pinMode(p.cs, OUTPUT);
    pinMode(p.sck, OUTPUT);
    pinMode(p.din, OUTPUT);
    digitalWrite(p.cs, HIGH);
    digitalWrite(p.sck, LOW);

    digitalWrite(p.rst, HIGH); delay(5);
    digitalWrite(p.rst, LOW);  delay(10);
    digitalWrite(p.rst, HIGH); delay(10);
    // Das BWRY (Spectra 4) haelt BUSY nach dem Reset etwa 50 ms tief und antwortet
    // vorher nur mit Nullen. Die BWR-Panels sind nach unter 1 ms frei. Hoechstens
    // 200 ms, wie die Servicestation.
    for (uint32_t t = millis(); digitalRead(p.busy) == LOW && millis() - t < 200;) delay(1);

    digitalWrite(p.cs, LOW);
    digitalWrite(p.dc, LOW);
    for (int b = 7; b >= 0; b--) {
        digitalWrite(p.sck, LOW);
        digitalWrite(p.din, (0x70 >> b) & 1);
        delayMicroseconds(1);
        digitalWrite(p.sck, HIGH);
        delayMicroseconds(1);
    }
    digitalWrite(p.sck, LOW);
    digitalWrite(p.dc, HIGH);

    pinMode(p.din, INPUT_PULLUP);
    delayMicroseconds(2);
    uint32_t id = 0;
    for (int i = 0; i < 24; i++) {
        digitalWrite(p.sck, LOW);  delayMicroseconds(1);
        digitalWrite(p.sck, HIGH); delayMicroseconds(1);
        id = (id << 1) | (uint32_t)digitalRead(p.din);
    }
    digitalWrite(p.sck, LOW);
    digitalWrite(p.cs, HIGH);
    pinMode(p.din, OUTPUT);
    return id;
}

PanelTyp panelAusChipId(uint32_t id) {
    if (id == Epd74::CHIP_ID) return PanelTyp::P74;     // 71 32 5A
    if (id == Epd74Y::CHIP_ID) return PanelTyp::P74Y;   // 0D 04 01
    if (id == Epd565::CHIP_ID) return PanelTyp::P565;   // 71 36 5A
    if (id == Epd42::CHIP_ID) return PanelTyp::P42;     // 00 07 FF
    if (id == Epd581::ID70_GEN06 || id == Epd581::ID70_GEN0G) return PanelTyp::P581;   // 16 87 05, 71 38 5A
    return PanelTyp::Keins;
}

template <class E, PanelTyp T>
class PanelMit : public Panel {
public:
    explicit PanelMit(const EpdPins &pins) : _e(pins) {}
    Adafruit_GFX &gfx() override { return _e; }
    bool begin() override { return _e.begin(); }
    bool idOk() const override { return _e.idOk(); }
    bool display() override { return _e.display(); }
    void setTemperature(float c) override { _e.setTemperature(c); }
    uint32_t lastRefreshMs() const override { return _e.lastRefreshMs(); }
    PanelTyp typ() const override { return T; }
    void setBusyCallback(EpdBusyCallback cb, void *ctx) override { _e.setBusyCallback(cb, ctx); }

private:
    E _e;
};

Panel *erzeugePanel(PanelTyp t, const EpdPins &pins) {
    switch (t) {
        case PanelTyp::P74:  return new PanelMit<Epd74, PanelTyp::P74>(pins);
        case PanelTyp::P74Y: return new PanelMit<Epd74Y, PanelTyp::P74Y>(pins);
        case PanelTyp::P565: return new PanelMit<Epd565, PanelTyp::P565>(pins);
        case PanelTyp::P42:  return new PanelMit<Epd42, PanelTyp::P42>(pins);
        case PanelTyp::P581: return new PanelMit<Epd581, PanelTyp::P581>(pins);
        default:             return nullptr;
    }
}

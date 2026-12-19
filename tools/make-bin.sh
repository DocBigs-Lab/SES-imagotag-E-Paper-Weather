#!/bin/sh
# Baut die Firmware fuer beide Boards und fasst Bootloader, Partitionstabelle
# und App zu je einer .bin fuer Adresse 0x0 zusammen. Dieselbe Datei geht auch
# als Update ueber die Weboberflaeche (die App liegt darin ab 0x10000).
# Ergebnis: bin/wetterstation-waveshare-esp32.bin, bin/wetterstation-seengreat-esp32c6.bin,
#           bin/wetterstation-seengreat-esp32c6-akku.bin
#           bin/manifest.json, bin/manifest-akku.json fuer den Webflasher (ESP Web Tools),
#           https://flasher.docbigs-lab.de/wetterstation/ holt sie samt .bin von GitHub
set -e
cd "$(dirname "$0")/.."

pio run -e waveshare -e seengreat -e seengreat-akku

B=.pio/build
A0="$HOME/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
mkdir -p bin

esptool --chip esp32 merge-bin -o bin/wetterstation-waveshare-esp32.bin \
    --flash-size 4MB \
    0x1000 $B/waveshare/bootloader.bin 0x8000 $B/waveshare/partitions.bin \
    0xe000 "$A0" 0x10000 $B/waveshare/firmware.bin

esptool --chip esp32c6 merge-bin -o bin/wetterstation-seengreat-esp32c6.bin \
    --flash-size 4MB \
    0x0 $B/seengreat/bootloader.bin 0x8000 $B/seengreat/partitions.bin \
    0xe000 "$A0" 0x10000 $B/seengreat/firmware.bin


esptool --chip esp32c6 merge-bin -o bin/wetterstation-seengreat-esp32c6-akku.bin \
    --flash-size 4MB \
    0x0 $B/seengreat-akku/bootloader.bin 0x8000 $B/seengreat-akku/partitions.bin \
    0xe000 "$A0" 0x10000 $B/seengreat-akku/firmware.bin

# Manifeste fuer ESP Web Tools. Die Pfade sind relativ zum Manifest, die Seite
# laedt Manifest und .bin von raw.githubusercontent.com. ESP Web Tools waehlt
# den Build nach Chip, deshalb zwei Manifeste: Netzteil (ESP32 und C6) und Akku (C6).
V=$(sed -n 's/^version *= *//p' platformio.ini)
manifest() { # Datei, Name, Builds
    printf '{\n  "name": "%s",\n  "version": "%s",\n  "new_install_prompt_erase": true,\n  "new_install_improv_wait_time": 0,\n  "builds": [\n%s\n  ]\n}\n' "$2" "$V" "$3" > "$1"
}
build() { # Chip, Datei
    printf '    { "chipFamily": "%s", "parts": [ { "path": "%s", "offset": 0 } ] }' "$1" "$2"
}
manifest bin/manifest.json "Wetterstation" \
    "$(build ESP32 wetterstation-waveshare-esp32.bin),
$(build ESP32-C6 wetterstation-seengreat-esp32c6.bin)"
manifest bin/manifest-akku.json "Wetterstation (Akku)" \
    "$(build ESP32-C6 wetterstation-seengreat-esp32c6-akku.bin)"

ls -l bin/

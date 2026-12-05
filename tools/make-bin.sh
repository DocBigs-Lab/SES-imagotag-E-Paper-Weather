#!/bin/sh
# Baut die Firmware fuer beide Boards und fasst Bootloader, Partitionstabelle
# und App zu je einer .bin fuer Adresse 0x0 zusammen. Dieselbe Datei geht auch
# als Update ueber die Weboberflaeche (die App liegt darin ab 0x10000).
# Ergebnis: bin/wetterstation-waveshare-esp32.bin, bin/wetterstation-seengreat-esp32c6.bin,
#           bin/wetterstation-seengreat-esp32c6-akku.bin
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

ls -l bin/

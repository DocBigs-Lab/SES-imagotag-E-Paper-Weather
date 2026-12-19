#!/bin/sh
# Baut die Layout-Vorschau fuer den Rechner und schreibt PNGs nach tools/vorschau/build/
# Voraussetzung: einmal "pio run -e waveshare" (laedt Adafruit GFX, SesEpaper und QRCode)
# SES=/pfad/zu/ses-imagotag-bwr-epaper: SesEpaper aus einem lokalen Repo statt aus .pio
set -e
cd "$(dirname "$0")"
R=../..
L=$R/.pio/libdeps/waveshare
S=${SES:-$L/SesEpaper}
B=build
mkdir -p $B
cc -c -O1 -I$L/QRCode/src $L/QRCode/src/qrcode.c -o $B/qrcode.o
c++ -std=c++17 -O1 -w -DARDUINO=100 -Istub -I$R/src "-I$L/Adafruit GFX Library" "-I$S/src" -I$L/QRCode/src \
    vorschau.cpp $R/src/ansicht.cpp $R/src/icons.cpp $R/src/textde.cpp $R/src/sprache.cpp "$L/Adafruit GFX Library/Adafruit_GFX.cpp" \
    $B/qrcode.o -o $B/vorschau
$B/vorschau $B
for f in $B/*.bmp; do sips -s format png "$f" --out "${f%.bmp}.png" >/dev/null && rm "$f"; done
ls $B/*.png

![SES-imagotag E-Paper Weather Station: ESP32 / ESP32-C6, SesEpaper, Open-Meteo, Web-Setup EN/DE, Akkubetrieb](doc/banner.jpg)

# Wetterstation für SES-imagotag-E-Paper

Wetterstation mit Daten von [Open-Meteo](https://open-meteo.com) für die E-Paper-Panels aus SES-imagotag-Preisschildern: 7,4", 5,81", 5,65" und 4,2" in Schwarz/Weiß/Rot sowie das 7,4" mit Gelb als vierter Farbe (BWRY). Das Panel wird beim Start erkannt, eingestellt wird alles im Browser. Man flasht die Firmware direkt im Browser über den **[Webflasher](https://flasher.docbigs-lab.de/wetterstation/)**, verbindet sich mit dem WLAN der Station und trägt WLAN und Ort ein. Eine Entwicklungsumgebung braucht man dafür nicht.

*Weather station for the e-paper panels from SES-imagotag shelf labels (black/white/red 7.4", 5.81", 5.65", 4.2" and black/white/red/yellow 7.4"), using Open-Meteo. Flash it from the browser with the [web flasher](https://flasher.docbigs-lab.de/wetterstation/), configure everything in the browser. Display and web interface in English (default) or German. Documentation is in German. The project is the reference application for the [SesEpaper](https://github.com/DocBigs-Lab/ses-imagotag-bwr-epaper) driver library.*

| 7,4" (800 × 480) | 5,65" (600 × 448) | 4,2" (400 × 300) |
|---|---|---|
| ![7,4"](doc/vorschau-wetter-800.png) | ![5,65"](doc/vorschau-wetter-600.png) | ![4,2"](doc/vorschau-wetter-400.png) |

| 5,81" (720 × 256) | 7,4" BWRY (800 × 480) |
|---|---|
| ![5,81"](doc/vorschau-wetter-720.png) | ![7,4" BWRY](doc/vorschau-wetter-800y.png) |

Die Bilder sind mit [tools/vorschau](tools/vorschau/) am Rechner gerendert, mit Beispieldaten.

## Referenzprojekt für den Treiber

Die Wetterstation ist das Referenzprojekt zu unserem Treiber [ses-imagotag-bwr-epaper](https://github.com/DocBigs-Lab/ses-imagotag-bwr-epaper) (Bibliothek `SesEpaper`). Sie nutzt alle fünf Panels mit einer Firmware und zeigt, wie man den Treiber in einem fertigen Gerät einsetzt. Neue Funktionen des Treibers laufen hier zuerst im Dauerbetrieb, zuletzt der Busy-Callback für den Light Sleep, das 5,81"-Panel (beide ab SesEpaper 2.1.0), das entprellte Warten auf BUSY (ab 2.1.1) die Prüfung der Chip-ID vor dem Einschalten der Hochspannung (ab 2.2.0) das 7,4" BWRY mit `Epd74Y` (ab 2.3.0) und dessen Ablauf nach Pervasive mit kontrolliertem Abbau der Hochspannung (ab 2.4.0) sowie die gleiche Lage wie beim 7,4" BWR (ab 2.5.0).

Wer den Treiber in ein eigenes Projekt einbauen will, findet hier:

- Erkennung des Panels über die Chip-ID (Befehl `0x70`) und eine gemeinsame Schnittstelle für `Epd74`, `Epd74Y`, `Epd581`, `Epd565` und `Epd42` in [src/panel.cpp](src/panel.cpp)
- Zeichnen mit Adafruit GFX für drei Auflösungen in [src/ansicht.cpp](src/ansicht.cpp)
- Refresh im Hintergrund, ohne dass Webserver und WLAN stehen bleiben, in [src/main.cpp](src/main.cpp)
- Akkubetrieb mit Light Sleep während des Refresh, Deep-Sleep-Befehl für den Panel-Controller und Pin-Pegeln im Schlaf, belegt mit Messungen, in [src/akku.cpp](src/akku.cpp) und unter [Verbrauch](#verbrauch)

## Anzeige

| Bereich | 7,4" (auch BWRY) und 5,65" | 5,81" | 4,2" |
|---|---|---|---|
| Kopfzeile | Ort und Datum | gleich | gleich |
| Jetzt | Wettersymbol, Temperatur, gefühlte Temperatur, Beschreibung | gleich | gleich |
| Heute | max/min, Sonnenauf- und -untergang, Regen und Risiko, Wind und Böen, Luftfeuchte, UV-Index | max/min, Regen, Wind, Sonne; UV-Index nur ab 6 | wie 5,81" |
| Verlauf | 48 Stunden: Temperaturkurve, Niederschlag als rote Balken, Tagesgrenzen, rote 0°-Linie bei Frost | 24 Stunden | 24 Stunden |
| Tage | 6 (7,4") bzw. 5 (5,65") Tage: Symbol, max/min, Regenmenge und Risiko | 4 Tage mit Regenmenge und Risiko | 4 Tage: Symbol, max/min |

Das 5,81" ist sehr breit und niedrig. Links stehen „Jetzt“ und „Heute“ untereinander, rechts der Verlauf und darunter die Tage. Ein Refresh dauert dort etwa 52 Sekunden.

Rot hebt hervor: Sonntag, Frost, Regenrisiko ab 70 %, Böen ab 60 km/h, UV-Index ab 6.

Auf dem 7,4" BWRY sind Sonne und Blitz gelb mit dünnem schwarzem Rand, weil Gelb auf Weiß allein schwer zu erkennen ist. Alles andere sieht aus wie auf dem dreifarbigen 7,4".

## Hardware

| Board | Schalter | Datei |
|---|---|---|
| Waveshare e-Paper ESP32 Driver Board (SKU 15823) | 1 = **B**, 2 = **ON** | `bin/wetterstation-waveshare-esp32.bin` |
| Seengreat ESP32-C6 E-Paper Driver Board | S1 = **ON**, S2 = **ON** | `bin/wetterstation-seengreat-esp32c6.bin` |
| Seengreat ESP32-C6 mit Akku | wie oben | `bin/wetterstation-seengreat-esp32c6-akku.bin`, siehe [Akkubetrieb](#akkubetrieb) |

Jede Datei läuft mit allen fünf Panels. Pro Board gibt es eine eigene Datei, weil ESP32 und ESP32-C6 verschiedene Chips sind. Welches Panel man hat, steht in der [Tabelle der Treiber-Bibliothek](https://github.com/DocBigs-Lab/ses-imagotag-bwr-epaper#welches-panel-habe-ich). Pins und Flexkabel: [boards.md](https://github.com/DocBigs-Lab/ses-imagotag-bwr-epaper/blob/main/doc/boards.md).

Die Firmware erkennt das Panel an der Antwort auf Befehl `0x70`: `71 32 5A` ist das 7,4", `0D 04 01` das 7,4" BWRY (E2741QS0B3), `16 87 05` oder `71 38 5A` das 5,81" (E2581JS061 oder E2581JS0G1), `71 36 5A` das 5,65", `00 07 FF` das 4,2". Klappt das nicht, lässt sich das Panel auf der Einstellungsseite fest wählen. Ab Firmware 1.3.1 prüft der Treiber die Chip-ID trotzdem: Passt das gewählte Panel nicht zum angeschlossenen, gibt es keinen Bildaufbau und keine Hochspannung, die Station meldet „Panel passt nicht zur Einstellung“.

Das BWRY hält BUSY nach dem Reset etwa 50 ms tief und antwortet so lange nicht. Die Erkennung wartet deshalb ab Firmware 1.4.0 nach dem Reset, bis BUSY frei ist (höchstens 200 ms). Wie die anderen Panels steht es mit dem Flexkabel unten richtig herum, „um 180° drehen“ wirkt gleich. Bis Firmware 1.4.1 drehte die Firmware das Bild selbst, weil der Treiber es mit dem Kabel oben zeichnete; ab 1.4.2 (SesEpaper 2.5.0) macht das der Treiber. Ab Firmware 1.4.1 (SesEpaper 2.4.0) baut das BWRY nach jedem Bild die Hochspannung so ab, wie Pervasive es vorgibt, und wartet danach 6 s, bevor die Station weitermacht oder schlafen geht. Ein Bild dauert dadurch rund 30 s statt 24 s.

**BWRY und WLAN:** Beim Einschalten der Hochspannung zieht das BWRY mehr Strom als die anderen Panels. Am Seengreat C6 startete der ESP deshalb bei jedem Bildaufbau neu, solange das WLAN mit voller Leistung sendete. Ab Firmware 1.4.0 sendet das WLAN beim BWRY während des Refresh nur mit 2 dBm, danach wieder normal. Die Einstellungsseite bleibt erreichbar, in der Zeit aber mit geringerer Reichweite. Startet die Station durch Brownout, Absturz oder Watchdog neu, zeichnet sie nicht von selbst, damit kein Kreislauf aus abgebrochenen Refreshes entsteht. Freigabe mit Reset oder `u` im seriellen Monitor.

## Flashen

Am einfachsten über den Webflasher: **[flasher.docbigs-lab.de/wetterstation](https://flasher.docbigs-lab.de/wetterstation/)** (Chrome oder Edge auf einem Rechner). Variante wählen (Netzteil oder Akku), Board anschließen, „Installieren“. Der Installer erkennt den Chip und holt die passende `.bin` aus diesem Repo.

Ohne Webflasher: Die `.bin` enthält Bootloader, Partitionstabelle und Programm und wird an Adresse **`0x0`** geschrieben. Im Browser geht das mit [ESPConnect](https://thelastoutpostworkshop.github.io/ESPConnect/) (Chrome, Edge oder ein anderer Chromium-Browser):

1. Board per USB anschließen, **Connect** klicken, Port wählen.
2. Unter **Flash** → **Flash Firmware** die `.bin` für das Board laden, Offset `0x0`, flashen.
3. Board neu starten (RESET-Taste oder USB kurz trennen).

Klappt die Verbindung nicht: **BOOT** gedrückt halten, kurz **RESET** drücken, BOOT gedrückt lassen und dabei **Connect** klicken.

Mit esptool: `esptool write-flash 0x0 wetterstation-waveshare-esp32.bin`

Beim ersten Flashen löscht die Datei auch alte Einstellungen, weil sie den Bereich ab `0x0` komplett beschreibt.

## Einrichten

| Deutsch | Englisch |
|---|---|
| ![Einrichtungsbild auf dem 7,4"](doc/vorschau-einrichtung-800.png) | ![Einrichtungsbild auf Englisch](doc/vorschau-einrichtung-800-en.png) |

1. Nach dem Start zeigt das Panel einen QR-Code und den Namen des Einrichtungs-WLANs, z. B. `Wetterstation-A1B2`. Das WLAN ist offen. Ein neues Gerät zeigt das Einrichtungsbild und die Einstellungsseite auf Englisch, umstellen lässt sich das unter **Display** → **Language / Sprache**.
2. Mit dem Handy den QR-Code scannen oder das WLAN von Hand wählen. Die Einstellungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen.
3. **WLAN:** Netz suchen und wählen, Passwort eintragen, **Speichern**. Die Station verbindet sich und hat danach Internet.
4. **Ort:** Namen eingeben und **Suchen**. Ein Treffer übernimmt Name, Koordinaten und Zeitzone. Koordinaten lassen sich auch von Hand eintragen.
5. **Speichern.** Nach etwa einer halben Minute zeigt das Panel das Wetter.

Das Einrichtungs-WLAN schließt sich zwei Minuten, nachdem das letzte Gerät es verlassen hat. Danach ist die Seite im Heimnetz erreichbar, unter der IP aus der Fußzeile des Panels oder unter `http://wetterstation-xxxx.local`. Die vier Zeichen sind dieselben wie im Namen des Einrichtungs-WLANs, nur klein geschrieben.

### Einstellungen

| Bereich | Einstellung |
|---|---|
| WLAN | Netz und Passwort |
| Ort | Anzeigename, Breite, Länge, Zeitzone (Europa, USA, UTC) |
| Anzeige | Panel (automatisch oder fest), um 180° drehen, Sprache, Temperatur am Aufstellort |
| Ablauf | Aktualisierung alle 15, 30 oder 60 Minuten, Stunde der nächtlichen Reinigung oder aus |
| Zugang | Passwort für die Seite, Benutzer `admin` |

Die Temperatur am Aufstellort wählt die Ansteuerkurve des Panels, sie hat mit der Außentemperatur nichts zu tun. Bleibt Schwarz grau, den Wert senken. Beim 4,2" brauchte ein Exemplar 5 °C ([Details](https://github.com/DocBigs-Lab/ses-imagotag-bwr-epaper/blob/main/doc/panel-4.2-zoll.md#temperatur-und-schwarz)).

Die Sprache (Deutsch oder Englisch) gilt für das Display und die Einstellungsseite. Die Seite schaltet beim Auswählen sofort um, das Display nach dem Speichern. Neue Geräte und Geräte nach einem Werksreset starten auf Englisch. Wer von einer Firmware vor 1.3.0 aktualisiert, behält Deutsch. Auf Englisch zeigt das Display Dezimalpunkt statt Komma und Uhrzeiten wie „6:00“, die Einheiten bleiben metrisch (°C, km/h, mm).

Unter **Aktionen** gibt es *Jetzt aktualisieren*, *Panel reinigen*, *Neustart* und *Werkseinstellungen*.

### Einrichtungs-WLAN später wieder öffnen

- automatisch, wenn das Heim-WLAN beim Start nicht erreichbar ist oder im Betrieb länger als 5 Minuten weg ist
- **BOOT**-Taste 3 Sekunden halten
- dreimal kurz hintereinander neu starten (RESET-Taste oder Strom), jeweils innerhalb von 10 Sekunden
- serieller Monitor: `p`

Bei BOOT-Taste und dreifachem Reset ist über das Einrichtungs-WLAN kein Passwort nötig. Das ist der Weg, wenn das Passwort der Seite vergessen ist. Dieses WLAN bleibt bis zu 10 Minuten nach dem letzten Gerät offen.

## Update

Unter **Firmware** auf der Einstellungsseite die neue `.bin` für das Board hochladen (Download auch auf dem [Webflasher](https://flasher.docbigs-lab.de/wetterstation/)). Das ist dieselbe Datei wie zum Flashen. Die Firmware nimmt daraus nur das Programm, die Einstellungen bleiben erhalten. Eine Datei für das andere Board lehnt sie ab.

Mit Kabel geht es auch über den Webflasher: „Installieren“ und das Gerät nicht löschen.

Das Anmeldefenster, das sich beim Verbinden mit dem Einrichtungs-WLAN von selbst öffnet, erlaubt auf iOS und Android keine Dateiauswahl. Für ein Update über das Einrichtungs-WLAN das Fenster schließen, „Ohne Internet verwenden“ bzw. „Verbunden bleiben“ wählen und `http://192.168.4.1` im normalen Browser öffnen. Im Heimnetz tritt das Problem nicht auf.

## Ablauf

- Aktualisierung zum eingestellten Intervall, jeweils 1 Minute nach der vollen bzw. halben oder Viertelstunde. Bei einem Fehler neuer Versuch nach 5 Minuten, das letzte gute Bild bleibt stehen.
- **WLAN weg oder keine Wetterdaten:** Nach 5 Minuten steht unten in der Fußzeile rot „Kein WLAN seit 14:30“ bzw. „Keine Daten seit 14:30“, die Vorhersage bleibt sichtbar. Ohne WLAN öffnet sich zur selben Zeit das Einrichtungs-WLAN. Nach 6 Stunden sind die Daten zu alt: Die Station zeigt dann das Einrichtungsbild (ohne WLAN) bzw. eine Fehlermeldung. Kommt das WLAN zurück, aktualisiert sie sofort. Die Statusseite zeigt die Störung unter „Störung“.
- Nachts eine Reinigungsrunde (schwarz, rot, weiß, beim BWRY zusätzlich gelb) gegen Geisterbilder, Standard 3 Uhr. War vorher das Einrichtungsbild zu sehen, kommt es danach wieder.
- Ein Refresh dauert je nach Panel und Temperatur 23 bis 55 Sekunden. Er läuft im Hintergrund, die Einstellungsseite bleibt in der Zeit erreichbar.
- Serieller Monitor (115200 Baud): `u` aktualisiert sofort, `c` reinigt, `p` öffnet das Einrichtungs-WLAN, `i` zeigt Infos, `r` startet neu.

## Akkubetrieb

![Fußzeile mit Akkustand auf dem 5,65"](doc/vorschau-akku-600.png)

Für das Seengreat-Board mit Akku gibt es eine eigene Datei: `bin/wetterstation-seengreat-esp32c6-akku.bin`. Die Station liegt fast immer im Deep Sleep und wacht nur zu festen Zeiten auf. Entwickelt und gedacht ist sie für das 5,65", sie läuft aber mit allen fünf Panels. Wie lange der Akku mit welchem Panel hält, steht unter [Verbrauch](#verbrauch).

**Ohne Umbau am Board hält der Akku nur wenige Wochen.** Im Auslieferungszustand braucht das Seengreat-Board im Deep Sleep 3,2 mA. Drei Bauteile verursachen fast alles: PWR-LED (R8), R12 und R2. Lage, Fotos und Messungen stehen in der [Hardware-Doku des Wetter-Kalenders](https://github.com/DocBigs-Lab/esp32c6-epaper-weather-calendar/blob/main/docs/hardware.md#schlafstrom-senken). Die Akku-Firmware schaltet den internen Pull-up an BUSY ein. Sie also **zuerst flashen, dann R2 auslöten**.

### Ablauf

- **Aufwachen per Timer:** WLAN verbinden, Uhrzeit holen, Wetter abrufen, WLAN aus, neu zeichnen, schlafen. Während des Refresh schläft der ESP im Light Sleep, außer beim 5,81" (siehe [Verbrauch](#verbrauch)). Ein Durchgang dauert voraussichtlich etwa 40 Sekunden, davon gut 30 der Refresh. Webserver und Einrichtungs-WLAN laufen dabei nicht.
- **Neu gezeichnet** wird nur, wenn sich der Inhalt geändert hat. Weil der Verlauf jede Stunde um eine Stunde weiterrückt, ist das ab einem Intervall von 60 Minuten praktisch immer der Fall. Die Uhrzeit in der Fußzeile ist die des letzten Neuzeichnens.
- **Reset-Taste oder Einschalten:** Die Station startet mit Weboberfläche wie im Netzbetrieb und zeichnet das Wetter mit ihrer IP in der Fußzeile. Nach 2 Minuten ohne Zugriff auf die Seite geht sie schlafen. Solange die Seite offen ist, bleibt sie wach, ein Hinweis oben zeigt die Restzeit. Ist die Station nicht fertig eingerichtet, schläft sie nach 15 Minuten ohne Timer, bis wieder Reset gedrückt wird.
- **Fehler** (WLAN, Uhrzeit, Wetter): Das alte Bild bleibt stehen, neuer Versuch nach 30 Minuten. Erst beim dritten Fehler in Folge erscheint eine Meldung.
- **Fehlerprotokoll:** Die Station merkt sich die letzten 5 Fehler mit Uhrzeit und Grund, etwa „24.11. 16:00 Wetter: Server nicht erreichbar (read Timeout)“, und zählt Fehler und Abrufe. Nach Reset steht das auf der Statusseite unter „Abruf-Fehler“ und im seriellen Monitor. Das Protokoll steht im Flash und übersteht Reset, Deep Sleep und Akkuwechsel.
- **Akku:** Der Stand steht in der Fußzeile in 5-%-Schritten, unter 3,5 V rot. Unter 3,3 V zeichnet die Station „Akku leer“ und schläft ohne Timer. Das Bild bleibt stehen, bis der Akku geladen und Reset gedrückt ist. Über 4,25 V gilt das Board als per USB versorgt.
- **Reinigung** gegen Geisterbilder einmal pro Woche: sonntags bei der ersten Aktualisierung ab der eingestellten Stunde.

Zusätzlich gibt es im Akkubetrieb die Einstellung **Zeitfenster** (Standard 5 bis 22 Uhr, nachts keine Aktualisierung). Das Intervall ist anfangs 60 Minuten, wählbar sind 30, 60 oder 120.

Netzteil- und Akku-Firmware laufen auf demselben Chip, die Station kann sie beim Update nicht unterscheiden. Die Einstellungsseite fragt deshalb nach, wenn der Dateiname nicht zur laufenden Variante passt. Mit der Netzteil-Firmware schläft die Station nicht und leert den Akku.

Beim C6 hängt USB direkt am Chip. Im Deep Sleep verschwindet die serielle Schnittstelle, Meldungen wie `ENXIO` im Monitor sind dann normal. Zum Flashen per USB: BOOT halten, RESET kurz drücken, BOOT loslassen. Taste `s` im seriellen Monitor schickt die Station ohne Timer in den Deep Sleep, zum Messen des Schlafstroms.

### Verbrauch

Wie lange der Akku hält, hängt vor allem vom Panel ab: Der Schlafstrom unterscheidet sich je nach Panel-Controller, und große oder neuere Panels brauchen für den Refresh mehr Ladung. Alle Werte gelten für das umgebaute Seengreat-Board (siehe oben), gemessen mit einem Nordic PPK2 am Akku-Anschluss. Jedes Panel bekommt eine Messung über 24 Stunden mit dem Standard-Zeitplan (stündlich 5–22 Uhr, 18 Aktualisierungen pro Tag).

| Panel | Refresh bei 25 °C | Schlafstrom | pro Aktualisierung | pro Tag (Standard) | Laufzeit bei 3000 mAh, davon 80 % nutzbar | Stand |
|---|---|---|---|---|---|---|
| 5,65" | ca. 31 s | 150 µA | 0,13 mAh | 6,3 mAh | gut 1 Jahr | 24 h gemessen (24.11.2026) |
| 5,81" | ca. 52 s | ca. 260 µA | ca. 0,35 mAh | ca. 12,5 mAh | etwa ½ Jahr | Kurzmessung (25.11.2026), Panel danach ausgefallen, siehe unten |
| 7,4" | ca. 28 s | offen | offen | offen | offen | 24 h folgt |
| 7,4" BWRY | ca. 23 s | offen | offen | offen | offen | noch nicht im Akkubetrieb getestet |
| 4,2" | ca. 23 s | 123 µA | 0,21 mAh | ca. 6,7 mAh | knapp 1 Jahr | 14,8 h gemessen (26./27.11.2026) |

Ohne die Umbauten am Board kommen allein für den Schlafstrom etwa 77 mAh pro Tag dazu. Dann ist der Akku nach 5 bis 6 Wochen leer, egal welches Panel und welcher Zeitplan.

Messen lässt sich das mit dem [PPK2 Longterm Logger](https://github.com/DocBigs-Lab/ppk2-longterm-logger), über 24 Stunden mit `analyse.py --raster 3600`. Die Wachphase nach dem Flashen oder nach Reset gehört nicht zur Messung, deshalb mit `--von` erst danach beginnen.

#### 5,65" (24 Stunden gemessen)

Messung vom 23./24.11.2026: Insgesamt braucht die Station **6,3 mAh pro Tag**. Im Deep Sleep zieht sie im Mittel **150 µA** (Median 126 µA, nachts um 127 µA, tagsüber um 158 µA), das sind etwa 3,6 mAh pro Tag. Eine Aktualisierung mit Neuzeichnen kostet im Mittel **0,13 mAh** (gemessen 0,08 bis 0,21 mAh), den größten Teil davon für WLAN und Wetterabruf. Der Refresh läuft im Light Sleep. In den 24 Stunden schlug der Abruf zweimal fehl, der Versuch 30 Minuten später klappte jeweils.

Wichtig für den Schlafstrom ist der Zustand des Panel-Controllers. Nach dem Abschalten ist er durch den Reset-Puls wieder wach. Die Firmware schickt ihm deshalb vor dem Deep Sleep den Befehl `07 A5` (Deep Sleep) und hält danach CS, DC und RST auf HIGH. Vergleich mit Timer, jeweils Median über 2 Minuten:

| Panel-Pins im Deep Sleep | Strom |
|---|---|
| alle HIGH, ohne Befehl | 1,12 mA |
| RST LOW (Controller im Reset) | 336 µA |
| CS, DC und RST LOW | 334 µA |
| **Befehl `07 A5`, dann alle HIGH** | **131 µA** |

| Zeitplan | Aktualisierungen pro Tag | ca. mAh pro Tag | Laufzeit |
|---|---|---|---|
| alle 2 Stunden, 5–22 Uhr | 9 | 4,8 | knapp 1,5 Jahre |
| stündlich, 5–22 Uhr (Standard) | 18 | 6,3 (gemessen) | gut 1 Jahr |
| alle 30 Minuten, 5–22 Uhr | 35 | 8,3 | etwa 9 Monate |

#### 5,81" (Kurzmessung)

> **Vorsicht:** Beim Test im Akkubetrieb ist das einzige 5,81" ausgefallen (26.11.2026). Zuerst brach der Refresh mittendrin ab, dann zog das Board beim Zeichnen etwa 1 A, schließlich meldete das Panel auch an einem anderen Board nur noch BUSY-Timeout und wurde am Flexkabel heiß. Vermutlich weckte ein kurzer BUSY-Puls den ESP aus dem Light Sleep, der Treiber hielt den Refresh für beendet und schaltete die Hochspannung mitten im Refresh ab. Belegt ist das nicht. Seit Firmware 1.2.1 zeichnet das 5,81" im Akkubetrieb ohne Light Sleep, und SesEpaper ab 2.1.1 wartet, bis BUSY 50 ms stabil frei ist. Die Werte unten stammen von vor dem Ausfall.

Messung vom 25.11.2026 über etwa 15 Minuten, abgelesen aus dem Verlauf. Im Deep Sleep zieht die Station **etwa 250 bis 300 µA**, mit deutlich mehr Schwankung als beim 5,65". Ein Test mit vier Varianten im Wechsel (ohne Befehl, Befehl `07 A5`, RST LOW, CS/DC/RST LOW, je 3 Minuten) ergab keinen Unterschied. Der Strom fließt also an einer Stelle, die sich über die Steuerleitungen nicht beeinflussen lässt, vermutlich im Panel selbst. Senken ließe er sich nur mit einem Schalter in der Versorgung des Panels, den das Seengreat-Board nicht hat. Die Firmware schickt `07 A5` trotzdem, es schadet nicht.

Der Refresh ist teurer als beim 5,65": etwa 40 s bei 5 mA und 30 s bei 20 mA, danach fällt der Strom erst nach etwa 45 s mit rund 1 mA auf den Schlafwert. Ohne WLAN kostet ein Durchgang so etwa 0,25 mAh, mit WLAN und Wetterabruf geschätzt 0,35 mAh.

| Zeitplan | Aktualisierungen pro Tag | ca. mAh pro Tag | Laufzeit |
|---|---|---|---|
| alle 2 Stunden, 5–22 Uhr | 9 | 9,4 | etwa 8 Monate |
| stündlich, 5–22 Uhr (Standard) | 18 | 12,5 | etwa ½ Jahr |
| alle 30 Minuten, 5–22 Uhr | 35 | 18,5 | etwa 4 Monate |

Die Zahlen sind aus der Kurzmessung hochgerechnet. Mit dem 5,81" lohnt sich das Intervall 120 Minuten.

#### 4,2" (14,8 Stunden gemessen)

Messung vom 26./27.11.2026 über 14,8 Stunden mit 10 Aktualisierungen. Im Deep Sleep zieht die Station im Mittel **123 µA** (Median 118 µA), sehr gleichmäßig über Tag und Nacht. Eine Aktualisierung mit Neuzeichnen kostet im Mittel **0,21 mAh** und dauert etwa 30 s. Der WLAN-Empfang war mit -88 dBm schwach, zwei Abrufe schlugen fehl und klappten 30 Minuten später. Mit 18 Aktualisierungen kommen etwa **6,7 mAh pro Tag** zusammen, knapp 3 mAh davon im Schlaf.

Zum Vergleich lief direkt danach der [Wetter-Kalender](https://github.com/DocBigs-Lab/esp32c6-epaper-weather-calendar) (Treiber GxEPD2) 24 Stunden lang auf demselben Board mit demselben Panel: 120 µA im Schlaf, 0,20 mAh pro Aktualisierung, 6,4 mAh pro Tag. Die Wetterstation mit SesEpaper braucht also gleich viel. Die 71 µA aus der Dokumentation des Kalenders (Messung vom 13./14.11.2026) ließen sich mit diesem Aufbau nicht wiederholen. Woran das liegt, ist offen, an der Firmware jedenfalls nicht.

| Zeitplan | Aktualisierungen pro Tag | ca. mAh pro Tag | Laufzeit |
|---|---|---|---|
| alle 2 Stunden, 5–22 Uhr | 9 | 4,8 | knapp 1,5 Jahre |
| stündlich, 5–22 Uhr (Standard) | 18 | 6,7 | knapp 1 Jahr |
| alle 30 Minuten, 5–22 Uhr | 35 | 10,2 | etwa 8 Monate |

Der Refresh dauert bei 25 °C etwa 23 s, in kalter Umgebung (5 °C) aber etwa 55 s, das kostet dann entsprechend mehr.

#### 7,4" (noch nicht gemessen)

Für das **7,4"** gibt es noch keine Werte. Es hat einen Controller derselben Generation wie das 5,65" (Pervasive `0B`), der Schlafbefehl `07 A5` wirkt deshalb vermutlich genauso. Der Refresh ist etwas kürzer, die Fläche aber größer, die Ladung pro Aktualisierung ist offen.

## Sicherheit

Das Einrichtungs-WLAN ist offen, damit man ohne Passwort hineinkommt. Wer in Reichweite ist, während es offen ist, kann die Einstellungen ändern. Das WLAN-Passwort gibt die Seite nie zurück, auch nicht im Einrichtungs-WLAN. Im Heimnetz schützt ein Passwort für die Seite vor Änderungen durch andere Geräte. Die Seite läuft über HTTP, das Passwort geht also unverschlüsselt durchs Heimnetz.

Wetterdaten und Ortssuche laufen ebenfalls über HTTP. Übertragen werden nur die Koordinaten bzw. der gesuchte Ortsname.

## Selbst bauen

```sh
pio run -e waveshare -t upload      # Seengreat: -e seengreat, mit Akku: -e seengreat-akku
pio device monitor                  # 115200 Baud
./tools/make-bin.sh                 # alle drei .bin und die Manifeste für den Webflasher nach bin/
./tools/vorschau/vorschau.sh        # Layout als PNG nach tools/vorschau/build/
```

Alle Umgebungen laden SesEpaper ab 2.5.0 aus der PlatformIO-Registry (`Epd74Y` für das BWRY, `Epd581` mit beiden Varianten, Busy-Callback für den Light Sleep, Pull-up an BUSY, entprelltes Warten auf BUSY, Prüfung der Chip-ID).

Alle Umgebungen nutzen den Arduino-Core 3.x von [pioarduino](https://github.com/pioarduino/platform-espressif32), der C6 braucht ihn ohnehin. Die Partitionstabelle `min_spiffs.csv` hat zwei App-Bereiche mit je 1,9 MB für Updates. Die Firmware ist etwa 1,2 MB groß.

Der Webflasher lädt `bin/manifest.json` und `bin/manifest-akku.json` samt `.bin` direkt aus dem Branch `main` auf GitHub. Für ein neues Release reicht deshalb `make-bin.sh` und der Push nach GitHub. Die Seite selbst liegt in [web/flasher/](web/flasher/) und muss nur neu auf den Server, wenn sie sich ändert.

Die Vorschau übersetzt `ansicht.cpp` mit Adafruit GFX für den Rechner und schreibt alle Bilder (Wetter, Frost, Fehler, Einrichtung) für die vier Panelgrößen, jeweils auf Deutsch und auf Englisch (Dateiname mit `-en`), für das 7,4" zusätzlich mit Gelb (`-800y`). Vorher muss einmal `pio run -e waveshare` gelaufen sein, damit die Bibliotheken da sind. Mit `SES=/pfad/zu/ses-imagotag-bwr-epaper` nimmt sie SesEpaper aus einem lokalen Repo.

## Code

| Datei | Inhalt |
|---|---|
| [src/main.cpp](src/main.cpp) | Ablauf, WLAN, Uhrzeit, Taste, Refresh im Hintergrund |
| [src/akku.cpp](src/akku.cpp) | Akkubetrieb: Zyklus nach Timer-Weckruf, Deep und Light Sleep, Pin-Pegel, Zeitplan, Akkumessung |
| [src/panel.cpp](src/panel.cpp) | Panelerkennung per Chip-ID, eine Schnittstelle für `Epd74`, `Epd581`, `Epd565`, `Epd42` |
| [src/portal.cpp](src/portal.cpp) | Webserver, Einrichtungs-WLAN mit Captive Portal, Update |
| [src/webseite.h](src/webseite.h) | Einstellungsseite (HTML, CSS, JavaScript) |
| [src/einstellungen.cpp](src/einstellungen.cpp) | Einstellungen im NVS, Zeitzonen |
| [src/openmeteo.cpp](src/openmeteo.cpp) | Wetterabfrage und Ortssuche (ArduinoJson) |
| [src/ansicht.cpp](src/ansicht.cpp) | Layout für 800 × 480, 720 × 256, 600 × 448 und 400 × 300 |
| [src/icons.cpp](src/icons.cpp) | Wettersymbole als Vektorgrafik für alle WMO-Codes, nachts Mond statt Sonne |
| [src/textde.cpp](src/textde.cpp) | Umlaute und Gradzeichen auf den Adafruit-Fonts, andere Akzente ohne Akzent |
| [src/sprache.cpp](src/sprache.cpp) | Sprache für Display und Meldungen, `tr("deutsch", "english")` |

Layout, Symbole und Texthilfe stammen aus [esp32-epaper74-weather-station](https://github.com/DocBigs-Lab/esp32-epaper74-weather-station).

## Lizenz und Daten

Code: MIT, siehe [LICENSE](LICENSE).

Wetterdaten und Ortssuche: [Open-Meteo.com](https://open-meteo.com), Lizenz [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Die freie API ist für nicht-kommerzielle Nutzung gedacht.

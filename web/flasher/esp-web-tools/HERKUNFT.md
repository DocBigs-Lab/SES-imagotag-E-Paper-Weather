# ESP Web Tools 10.4.0

Unverändert aus dem npm-Paket `esp-web-tools@10.4.0` (`dist/web/`), Lizenz Apache-2.0 (`LICENSE`).
Liegt mit auf dem Server der Flasher-Seite, damit die Flash-Bibliothek nicht von einem CDN kommt. Firmware und Manifeste lädt die Seite von GitHub (`raw.githubusercontent.com`, Ordner `bin/`).

Aktualisieren: `npm pack esp-web-tools@<version>`, den Inhalt von `package/dist/web/` hierher kopieren, alte Dateien vorher löschen, Version hier und in `web/flasher/index.html` anpassen.

Der Zähler `/statistik/zaehlen.js` (Repo panel-remote, `docs/STATISTIK.md`) liest das Ergebnis des Flashens aus internen Feldern des Dialogs dieser Version (`_installState`, `_installErase`). Nach einem Update dort prüfen.

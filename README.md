# Word Clock

Word Clock zeigt die aktuelle Uhrzeit als deutschen Satz in einem
Buchstabenraster an, wie die bekannten Wortuhren für die Wand
(z. B. „ES IST FÜNF VOR HALB ACHT“). Die Anzeige erfolgt in
Fünf-Minuten-Schritten und wird zu jedem Minutenwechsel aktualisiert.

- Autor: Peter Altenbernd <peter.altenbernd@h-da.de>
- Lizenz: GPL-3.0-or-later (AppStream-Metadaten: CC0-1.0)
- App-ID: `de.h_da.WordClock`, Programm: `wordclock`
- Qt 6 (Widgets, Network, Test), qmake, C++17

## Bedienung

| Aktion            | Weg                                            |
|-------------------|------------------------------------------------|
| Vollbild an/aus   | F11, Menü *Datei → Vollbild* oder Rechtsklick  |
| Beenden           | Fenster schließen, Strg+Q, *Datei → Beenden*   |
| Info              | *Hilfe → Über Word Clock* oder Rechtsklick     |

Es läuft immer nur eine Instanz. Ein zweiter Start holt das vorhandene
Fenster nach vorn und beendet sich sofort. Wird das Fenster geschlossen,
beendet sich die Anwendung.

## Ordnerstruktur

```
.github/        GitHub-Actions-Workflow (Linux + WebAssembly)
.qmake.conf     Version und App-ID (gilt für alle Unterprojekte)
build/          Build-Ausgabe; das DEB landet hier
WordClock.pro   qmake-Hauptprojekt (subdirs)
packaging/      .desktop, AppStream-MetaInfo, Manpage, Debian-copyright/changelog,
                build-deb.sh, build-wasm.sh, nginx-wordclock.conf
README.md
resources/      resources.qrc, Icons (hicolor: SVG + PNG 16–512 px)
src/
  common.pri      gemeinsame Compiler-Einstellungen
  link_libs.pri   linkt die beiden statischen Bibliotheken
  core/           Logik, nur Qt Core/Network   -> libwordclockcore.a
  ui/             Widgets                      -> libwordclockui.a
  app/            main(), Ressourcen, Übersetzungen, Installation -> wordclock
  qml/            QML-Modul de.h_da.wordclock (Modell + Ansicht) -> Plasma-Hintergrund
  plasma/         Plasma-Hintergrund-Plugin (KPackage)
  tests/          Unit-Tests (Qt Test), faketimesource.h
translations/   Qt-Übersetzungen (.ts), Quelltexte englisch, Deutsch übersetzt
```

## Architektur

Logik und Oberfläche sind getrennt. Die Logik kennt keine Widgets, das
Widget kennt keine Uhrzeit.

| Schicht | Klasse | Aufgabe |
|---------|--------|---------|
| core | `digraph` | Wortgraph: Pfad ab „IST“ über Minuten- und Stundenkanten |
| core | `WordClock` | Buchstabenmatrix, Rundung auf 5 Minuten, Uhrzeit → leuchtende Felder |
| core | `TimeSource` | Schnittstelle für die Uhrzeit; `SystemTimeSource` im Programm, `FakeTimeSource` in den Tests |
| core | `ClockController` | Weckt zu jedem Minutenwechsel, meldet geänderte Felder per Signal |
| core | `SingleInstance` | Einzelinstanz über `QLocalServer` |
| ui | `WordClockWidget` | Zeichnet das Raster selbst (`paintEvent`); Schriftgröße folgt der Widgetgröße |
| ui | `MainWindow` | Menü, Kontextmenü, Vollbild, Info-Dialog; besitzt den `ClockController` |
| app | `main()` | Anwendung einrichten, Übersetzungen, Einzelinstanz, Fenster |
| qml | `WordClockModel` | QML-Hülle um `ClockController`: Buchstaben, Maske der leuchtenden Felder |
| qml | `WordClockView.qml` | Raster in Qt Quick, gleiche Geometrie und Farben wie das Widget |
| plasma | `main.qml` | Plasma-`WallpaperItem`, zeigt `WordClockView` |

```
QTimer::timeout                  --> ClockController::onTimeout
ClockController::litCellsChanged --> WordClockWidget::setLitCells
QLocalServer::newConnection      --> SingleInstance::onNewConnection
SingleInstance::activationRequested --> MainWindow::bringToFront
```

Signale werden ausschließlich mit benannten Slots verbunden, es gibt
keine Lambdas.

### Speicherverwaltung

- **Besitz ohne Qt-Elternobjekt** → `std::unique_ptr`
  (`MainWindow::m_controller`, `ClockController::m_clock`,
  `ClockController::m_timeSource`, `SingleInstance::m_server`). Der Controller wird per
  `std::make_unique` erzeugt und an das Fenster übergeben.
- **Widgets, Menüs, Aktionen** → Qt-Elternobjekt. Die Zeiger darauf sind
  nur beobachtend und werden nie selbst gelöscht. Ein `unique_ptr` darauf
  würde mit dem Löschen durch das Elternobjekt doppelt freigeben.
- **Objekte mit Lebensdauer eines Blocks** (`QApplication`, `MainWindow`,
  `QTranslator` in `main()`) liegen auf dem Stack.
- Kein `new` ohne Elternobjekt, kein `delete` im Produktivcode.

## Abhängigkeiten (Tuxedo OS / Ubuntu 24.04 / Debian)

```bash
sudo apt install build-essential qmake6 qt6-base-dev qt6-l10n-tools \
                 qt6-tools-dev-tools libqt6svg6 dpkg-dev \
                 qt6-declarative-dev qml6-module-qtquick
```

`qt6-declarative-dev` und `qml6-module-qtquick` werden nur für den
Plasma-Hintergrund gebraucht. Fehlen sie, baut qmake ihn nicht mit und
meldet das.

## Bauen und testen

```bash
mkdir -p build/dev && cd build/dev
qmake6 ../../WordClock.pro
make -j$(nproc)        # baut und führt alle Unit-Tests aus
./src/app/wordclock
```

Jedes Testprogramm läuft direkt nach dem Linken (ohne Display, Plattform
`offscreen`). Schlägt ein Test fehl, bricht `make` ab und das Programm
`wordclock` wird nicht gebaut. Das fehlgeschlagene Testprogramm wird
gelöscht, damit es beim nächsten `make` erneut läuft.

```bash
make check                          # Tests erneut ausführen
qmake6 CONFIG+=notests ../../WordClock.pro   # ohne Tests bauen
```

| Test | Prüft |
|------|-------|
| `tst_wordclock` | Sätze für alle Minutenformen, Rundung (inkl. xx:58 → nächste Stunde), alle 144 Zeiten ergeben exakt die leuchtenden Buchstaben, Stundenwörter liegen in den Stundenzeilen |
| `tst_clockcontroller` | Signal nur bei Änderung, Anzeige sofort beim Start, Timer weckt zum Minutenwechsel und stellt sich neu |
| `tst_singleinstance` | zweiter Start aktiviert den ersten, Schlüssel nach Ende wieder frei |
| `tst_qml` | QML-Modul lädt wie in Plasma, Modell folgt der Zeit, Ansicht zeichnet leuchtende Buchstaben, `main.qml` des Plasma-Pakets lädt (mit Platzhalter für `WallpaperItem`), `metadata.json` gültig |
| `tst_ui` | Schriftgröße stimmt ohne vorherige Größenänderung, Leuchtfarben werden gezeichnet, Fenster besitzt Controller, Schließen beendet die Anwendung, kein zweites Fenster, Vollbild blendet Menü aus |

## DEB-Pakete

```bash
./packaging/build-deb.sh
sudo apt install ./build/wordclock_1.0.0_amd64.deb             # Programm
sudo apt install ./build/wordclock-plasma_1.0.0_amd64.deb      # Plasma-Hintergrund
```

Das Skript baut in `build/obj` (inklusive Tests), installiert per
`make install` nach `build/install`, verteilt die Dateien auf die beiden
Pakete (`build/pkgroot/<Paket>`) und erzeugt
`build/wordclock_<Version>_<Arch>.deb` und
`build/wordclock-plasma_<Version>_<Arch>.deb`. Beide Pakete sind
unabhängig voneinander installierbar. Die Bibliotheks-Abhängigkeiten
werden mit `dpkg-shlibdeps` auf dem Build-System ermittelt; das DEB passt
daher zu der Distribution, auf der es gebaut wird. `libqt6svg6` wird
zusätzlich eingetragen, weil das SVG-Icon über ein Plugin geladen wird.

Installiert werden (Paket `wordclock`):

| Pfad | Zweck |
|------|-------|
| `/usr/bin/wordclock` | Programm |
| `/usr/share/applications/de.h_da.WordClock.desktop` | Starter; `Icon=` mit **absolutem Pfad** |
| `/usr/share/icons/hicolor/scalable/apps/de.h_da.WordClock.svg` | Icon (Ziel des absoluten Pfads) |
| `/usr/share/icons/hicolor/<N>x<N>/apps/de.h_da.WordClock.png` | Icon als PNG |
| `/usr/share/metainfo/de.h_da.WordClock.metainfo.xml` | AppStream für Discover/PackageKit (Autor, Lizenz) |
| `/usr/share/man/man1/wordclock.1.gz` | Manpage |
| `/usr/share/doc/wordclock/` | copyright, changelog |

Paket `wordclock-plasma`:

| Pfad | Zweck |
|------|-------|
| `/usr/lib/<arch>/qt6/qml/de/h_da/wordclock/` | QML-Modul (Plugin, `qmldir`, `WordClockView.qml`) |
| `/usr/share/plasma/wallpapers/de.h_da.wordclock/` | Plasma-Hintergrund-Plugin |

### Neue Version

1. `WC_VERSION` in `.qmake.conf` erhöhen.
2. Neuen `<release>`-Eintrag in `packaging/de.h_da.WordClock.metainfo.xml`
   (das Build-Skript bricht ab, wenn er fehlt).
3. Eintrag oben in `packaging/changelog`, Version in `packaging/wordclock.1`.
4. `Version` in `src/plasma/package/metadata.json` (der Test `tst_qml`
   bricht ab, wenn sie nicht zu `.qmake.conf` passt).

### Prüfen

```bash
appstreamcli validate packaging/de.h_da.WordClock.metainfo.xml
desktop-file-validate packaging/de.h_da.WordClock.desktop
lintian build/wordclock_*.deb
```

## Plasma-Hintergrund und Sperrbildschirm (Bildschirmschoner)

Unter Plasma 6 (Wayland) gibt es keine klassischen Bildschirmschoner mehr.
Stattdessen zeigt der Sperrbildschirm ein Hintergrund-Plugin an. Das Paket
`wordclock-plasma` liefert dafür „Word Clock“ (für Plasma 6, entwickelt für Plasma 6.6).

**Als Sperrbildschirm / Bildschirmschoner:**
1. Systemeinstellungen → *Bildschirmsperre* → *Erscheinungsbild: Einrichten …*
2. *Hintergrundbild-Typ*: **Word Clock** wählen, übernehmen.
3. Optional die Uhr des Sperrbildschirms ausblenden.
4. Wer keinen Passwortschutz will (reiner Bildschirmschoner): unter
   *Bildschirmsperre* das Entsperren ohne Passwort einstellen.

**Als Arbeitsflächen-Hintergrund:** Rechtsklick auf die Arbeitsfläche →
*Arbeitsfläche und Hintergrundbild einrichten …* → *Hintergrundbild-Typ*:
**Word Clock**.

Empfehlung: zuerst als Arbeitsflächen-Hintergrund ausprobieren. Lädt er
dort nicht, erscheint eine Fehlermeldung auf der Arbeitsfläche statt auf
dem Sperrbildschirm.

Nach dem Installieren oder Aktualisieren lädt Plasma neue Plugins erst nach
einer Neuanmeldung (oder `plasmashell --replace &`).

## Web-Version (WebAssembly)

Dieselben Quellen laufen auch im Browser (ohne Plasma-Hintergrund). Unterschiede zur Desktop-Version:
keine Einzelinstanz (jeder Tab ist eigenständig, `QLocalServer` gibt es
im Browser nicht), das Fenster füllt den Seitenbereich, Rechtsklick
öffnet nur den Info-Dialog. Unit-Tests laufen nur im Desktop-Build.

### Bauen über GitHub Actions

Jeder Push auf `main` startet `.github/workflows/build.yml`. Unter
*Actions → Lauf → Artifacts* liegen danach:

- `wordclock-web`: `wordclock-web-<Version>.tar.gz` und `nginx-wordclock.conf`
- `wordclock-deb`: die DEBs `wordclock` und `wordclock-plasma` (mit Tests und lintian)

Qt- und Emscripten-Version stehen oben im Workflow (`QT_VERSION`,
`EMSDK_VERSION`). Jede Qt-Version braucht genau ihre Emscripten-Version,
siehe Qt-Doku „Qt for WebAssembly“.

### Lokal bauen

Voraussetzungen: Qt für WebAssembly (`wasm_singlethread`) mit passendem
Desktop-Qt, z. B. über den Qt Online Installer oder
`aqt install-qt all_os wasm 6.12.1 wasm_singlethread --autodesktop -O ~/Qt`,
und das emsdk in der passenden Version.

```bash
source ~/emsdk/emsdk_env.sh
QT_WASM=~/Qt/6.12.1/wasm_singlethread ./packaging/build-wasm.sh
```

Ergebnis: `build/wasm/` und `build/wordclock-web-<Version>.tar.gz`
(mit vorkomprimierten `.gz`-Dateien für nginx).

### Neue Version veröffentlichen

1. `WC_VERSION` usw. erhöhen (siehe „Neue Version“ oben) und pushen.
2. Auf GitHub: *Actions* → *Build* → *Run workflow* → Haken bei
   „GitHub-Release … veröffentlichen“ → *Run workflow*.
   (Alternativ per Git: `git tag v1.0.1 && git push origin v1.0.1`.)

Der Workflow baut und testet dann alles und legt das Release `v<Version>`
an. Gibt es die Version schon, bricht er mit einem Hinweis ab.
Die Dateien sind ohne Anmeldung abrufbar, die neueste Version immer unter
derselben Adresse:

- `https://github.com/paltenbernd/WordClock/releases/latest/download/wordclock-web.tar.gz`
- `https://github.com/paltenbernd/WordClock/releases/latest/download/nginx-wordclock.conf`
- die beiden DEBs (`wordclock_<Version>_amd64.deb`, `wordclock-plasma_<Version>_amd64.deb`)

Web-Version auf dem Server aktualisieren:

```bash
cd /tmp
curl -LO https://github.com/paltenbernd/WordClock/releases/latest/download/wordclock-web.tar.gz
sudo tar -C /var/www/wordclock -xzf wordclock-web.tar.gz
```

### Auf nginx ausliefern

```bash
sudo mkdir -p /var/www/wordclock
sudo tar -C /var/www/wordclock -xzf wordclock-web-1.0.0.tar.gz
sudo cp packaging/nginx-wordclock.conf /etc/nginx/snippets/wordclock.conf
# im server { ... }-Block:  include snippets/wordclock.conf;
sudo nginx -t && sudo systemctl reload nginx
```

Die App ist dann unter `https://<server>/wordclock/` erreichbar.
`.wasm` muss als `application/wasm` ausgeliefert werden. Die Konfiguration
legt die Dateitypen dafür selbst fest, `/etc/nginx/mime.types` muss nicht
geändert werden.

## Übersetzungen pflegen

```bash
/usr/lib/qt6/bin/lupdate -no-obsolete src/app/app.pro
/usr/lib/qt6/bin/linguist translations/wordclock_de.ts
```

`app.pro` lässt `lupdate` auch die Quellen in `src/core` und `src/ui`
durchsuchen. Weitere Sprache: `translations/wordclock_<code>.ts` in
`TRANSLATIONS` in `src/app/app.pro` eintragen und `lupdate` ausführen.

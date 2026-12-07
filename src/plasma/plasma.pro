# SPDX-License-Identifier: GPL-3.0-or-later
# Plasma-Hintergrund-Plugin (KPackage) - nur Dateien, nichts zu kompilieren.
# Benoetigt zur Laufzeit das QML-Modul aus src/qml.

TEMPLATE = aux

# metadata.json mit Version und App-ID aus .qmake.conf erzeugen
metadata.input  = package/metadata.json.in
metadata.output = $$OUT_PWD/metadata.json
QMAKE_SUBSTITUTES += metadata

OTHER_FILES += \
    package/metadata.json.in \
    package/contents/ui/main.qml \
    package/contents/config/main.xml

isEmpty(PREFIX): PREFIX = /usr
WALLPAPER_DIR = $$PREFIX/share/plasma/wallpapers/de.h_da.wordclock

wallpaper_meta.files = $$OUT_PWD/metadata.json
wallpaper_meta.path  = $$WALLPAPER_DIR
wallpaper_meta.CONFIG += no_check_exist

wallpaper_contents.files = package/contents
wallpaper_contents.path  = $$WALLPAPER_DIR

INSTALLS += wallpaper_meta wallpaper_contents

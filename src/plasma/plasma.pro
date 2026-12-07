# SPDX-License-Identifier: GPL-3.0-or-later
# Plasma-Hintergrund-Plugin (KPackage) - nur Dateien, nichts zu kompilieren.
# Benoetigt zur Laufzeit das QML-Modul aus src/qml.
#
# package/metadata.json wird unveraendert installiert. Die Version darin muss
# zu WC_VERSION in .qmake.conf passen; tst_qml prueft das.
# (Nicht ueber QMAKE_SUBSTITUTES erzeugen: qmake entfernt dabei die
#  Anfuehrungszeichen, und Plasma verwirft das ungueltige JSON stillschweigend.)

TEMPLATE = aux

OTHER_FILES += \
    package/metadata.json \
    package/contents/ui/main.qml \
    package/contents/config/main.xml

isEmpty(PREFIX): PREFIX = /usr
WALLPAPER_DIR = $$PREFIX/share/plasma/wallpapers/de.h_da.wordclock

wallpaper_meta.files = package/metadata.json
wallpaper_meta.path  = $$WALLPAPER_DIR

wallpaper_contents.files = package/contents
wallpaper_contents.path  = $$WALLPAPER_DIR

INSTALLS += wallpaper_meta wallpaper_contents

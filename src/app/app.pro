# SPDX-License-Identifier: GPL-3.0-or-later
# Programm "wordclock": main(), Ressourcen, Uebersetzungen, Installation

TEMPLATE = app
TARGET   = wordclock
QT       = core gui widgets
!wasm: QT += network          # Einzelinstanz (QLocalServer), im Browser nicht verfuegbar
CONFIG  += lrelease embed_translations

include(../common.pri)
include(../link_libs.pri)

SOURCES += main.cpp

RESOURCES += $$WC_ROOT/resources/resources.qrc

TRANSLATIONS += $$WC_ROOT/translations/wordclock_de.ts

# lupdate soll auch die tr()-Texte der Bibliotheken finden
lupdate_only {
    SOURCES += $$WC_ROOT/src/ui/*.cpp $$WC_ROOT/src/core/*.cpp
}

# ---------------------------------------------------------------------------
# Installation (Linux) - nicht fuer WebAssembly
# ---------------------------------------------------------------------------
!wasm {
isEmpty(PREFIX): PREFIX = /usr

target.path = $$PREFIX/bin

desktop.files = $$WC_ROOT/packaging/$${WC_APP_ID}.desktop
desktop.path  = $$PREFIX/share/applications

metainfo.files = $$WC_ROOT/packaging/$${WC_APP_ID}.metainfo.xml
metainfo.path  = $$PREFIX/share/metainfo

manpage.files = $$WC_ROOT/packaging/wordclock.1
manpage.path  = $$PREFIX/share/man/man1

icon_svg.files = $$WC_ROOT/resources/icons/hicolor/scalable/apps/$${WC_APP_ID}.svg
icon_svg.path  = $$PREFIX/share/icons/hicolor/scalable/apps

INSTALLS += target desktop metainfo manpage icon_svg

for(size, $$list(16 22 24 32 48 64 128 256 512)) {
    icon_$${size}.files = $$WC_ROOT/resources/icons/hicolor/$${size}x$${size}/apps/$${WC_APP_ID}.png
    icon_$${size}.path  = $$PREFIX/share/icons/hicolor/$${size}x$${size}/apps
    INSTALLS += icon_$${size}
}
} # !wasm

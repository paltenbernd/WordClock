# SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Word Clock - qmake-Projekt fuer Qt 6
#
#   qmake6 WordClock.pro && make          baut alles und fuehrt die Unit-Tests aus
#   qmake6 CONFIG+=notests WordClock.pro  ohne Tests
#   make check                            Tests erneut ausfuehren
#   make install INSTALL_ROOT=/staging    Installation (fuer das DEB)
#   packaging/build-wasm.sh               Web-Version (WebAssembly), siehe README
#
# Version und App-ID stehen in .qmake.conf.

lessThan(QT_MAJOR_VERSION, 6): error("Word Clock benoetigt Qt 6 (qmake6 verwenden).")

TEMPLATE = subdirs

SUBDIRS = core ui app

core.subdir = src/core              # Logik, nur Qt Core/Network
ui.subdir   = src/ui                # Widgets
ui.depends  = core
app.subdir  = src/app               # Programm, Ressourcen, Uebersetzungen, Installation
app.depends = core ui

# WebAssembly-Testprogramme laufen nicht auf dem Build-Rechner
wasm: CONFIG += notests

# Plasma-Hintergrund (Arbeitsflaeche/Sperrbildschirm): braucht Qt Quick, nicht im Browser
!wasm:qtHaveModule(quick) {
    SUBDIRS += qml plasma
    qml.subdir     = src/qml        # QML-Modul de.h_da.wordclock
    qml.depends    = core
    plasma.subdir  = src/plasma     # KPackage fuer Plasma
    plasma.depends = qml
    CONFIG += wc_plasma
} else {
    !wasm: message("Qt Quick nicht gefunden - Plasma-Hintergrund wird nicht gebaut (Paket qt6-declarative-dev).")
}

!notests {
    SUBDIRS += tests
    tests.subdir  = src/tests
    tests.depends = core ui
    wc_plasma: tests.depends += qml
    app.depends  += tests           # Programm wird erst gebaut, wenn alle Tests bestehen
    wc_plasma: plasma.depends += tests
}

OTHER_FILES += \
    .qmake.conf \
    README.md \
    packaging/build-deb.sh \
    packaging/$${WC_APP_ID}.desktop \
    packaging/$${WC_APP_ID}.metainfo.xml

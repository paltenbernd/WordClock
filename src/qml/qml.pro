# SPDX-License-Identifier: GPL-3.0-or-later
# QML-Modul "de.h_da.wordclock" (fuer das Plasma-Hintergrund-Plugin)

TEMPLATE = lib
CONFIG  += plugin
TARGET   = wordclockqmlplugin
QT       = core qml quick

include(../common.pri)

# nur die Logik-Bibliothek
LIBS           += -L$$WC_BUILD/src/core -lwordclockcore
PRE_TARGETDEPS += $$WC_BUILD/src/core/libwordclockcore.a

HEADERS += wordclockmodel.h
SOURCES += wordclockmodel.cpp wordclockplugin.cpp

QML_FILES = qmldir WordClockView.qml
OTHER_FILES += $$QML_FILES

# Im Build-Baum als fertiges Modul ablegen (Import-Pfad $$WC_BUILD/qml), fuer die Tests
DESTDIR = $$WC_BUILD/qml/de/h_da/wordclock
qmlcopy.files = $$QML_FILES
qmlcopy.path  = $$DESTDIR
COPIES += qmlcopy

# Installation in das QML-Verzeichnis von Qt
target.path   = $$[QT_INSTALL_QML]/de/h_da/wordclock
qmlfiles.files = $$QML_FILES
qmlfiles.path  = $$[QT_INSTALL_QML]/de/h_da/wordclock
INSTALLS += target qmlfiles

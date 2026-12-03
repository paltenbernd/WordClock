# SPDX-License-Identifier: GPL-3.0-or-later
# Logik der Wortuhr - ohne GUI, nur Qt Core (und Qt Network fuer die Einzelinstanz)

TEMPLATE = lib
CONFIG  += staticlib
TARGET   = wordclockcore
QT       = core

include(../common.pri)

HEADERS += \
    digraph.h \
    timesource.h \
    wordclock.h \
    clockcontroller.h

SOURCES += \
    digraph.cpp \
    wordclock.cpp \
    clockcontroller.cpp

# Einzelinstanz ueber QLocalServer - im Browser (WebAssembly) nicht verfuegbar
!wasm {
    QT      += network
    HEADERS += singleinstance.h
    SOURCES += singleinstance.cpp
}

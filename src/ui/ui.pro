# SPDX-License-Identifier: GPL-3.0-or-later
# Oberflaeche der Wortuhr (Qt Widgets)

TEMPLATE = lib
CONFIG  += staticlib
TARGET   = wordclockui
QT       = core gui widgets

include(../common.pri)

HEADERS += \
    wordclockwidget.h \
    mainwindow.h

SOURCES += \
    wordclockwidget.cpp \
    mainwindow.cpp

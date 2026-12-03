# Gemeinsame Einstellungen fuer alle Testprogramme

QT     += testlib
CONFIG += testcase no_testcase_installs console
CONFIG -= app_bundle

include(../common.pri)
include(../link_libs.pri)

INCLUDEPATH += $$PWD          # gemeinsame Test-Hilfen (faketimesource.h)
HEADERS     += $$PWD/faketimesource.h

# Test nach dem Linken ausfuehren. Bei Fehlschlag wird das Testprogramm
# geloescht, damit der Test beim naechsten "make" erneut laeuft.
QMAKE_POST_LINK = QT_QPA_PLATFORM=offscreen ./$(TARGET) || { rm -f $(TARGET); exit 1; }

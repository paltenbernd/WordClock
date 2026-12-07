TARGET = tst_qml
QT     = core gui qml quick
include(../test.pri)

# Modell direkt mitkompilieren, um die Zeitquelle austauschen zu koennen
INCLUDEPATH += $$WC_ROOT/src/qml
HEADERS += $$WC_ROOT/src/qml/wordclockmodel.h
SOURCES += tst_qml.cpp $$WC_ROOT/src/qml/wordclockmodel.cpp

DEFINES += WC_QML_IMPORT_PATH=\\\"$$WC_BUILD/qml\\\" \
           WC_STUB_IMPORT_PATH=\\\"$$PWD/stubs\\\" \
           WC_PLASMA_MAIN_QML=\\\"$$WC_ROOT/src/plasma/package/contents/ui/main.qml\\\" \
           WC_PLASMA_METADATA_IN=\\\"$$WC_ROOT/src/plasma/package/metadata.json.in\\\"

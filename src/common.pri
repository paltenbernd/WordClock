# Gemeinsame Compiler-Einstellungen fuer alle Unterprojekte

CONFIG  += c++17 warn_on
DEFINES += QT_DISABLE_DEPRECATED_UP_TO=0x060000 \
           QT_NO_CAST_FROM_ASCII \
           APP_VERSION=\\\"$$WC_VERSION\\\" \
           APP_ID=\\\"$$WC_APP_ID\\\"

INCLUDEPATH += $$WC_ROOT/src/core $$WC_ROOT/src/ui
DEPENDPATH  += $$WC_ROOT/src/core $$WC_ROOT/src/ui

# Build-Verzeichnis, das dem Quellbaum-Wurzelverzeichnis entspricht
WC_BUILD = $$shadowed($$WC_ROOT)

OBJECTS_DIR = .obj
MOC_DIR     = .moc
RCC_DIR     = .rcc

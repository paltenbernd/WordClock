# Linkt die statischen Bibliotheken wordclockui und wordclockcore.
# Reihenfolge wichtig: ui haengt von core ab.

LIBS += -L$$WC_BUILD/src/ui   -lwordclockui \
        -L$$WC_BUILD/src/core -lwordclockcore

PRE_TARGETDEPS += $$WC_BUILD/src/ui/libwordclockui.a \
                  $$WC_BUILD/src/core/libwordclockcore.a

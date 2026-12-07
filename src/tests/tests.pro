# SPDX-License-Identifier: GPL-3.0-or-later
# Unit-Tests (Qt Test). Jeder Test laeuft direkt nach dem Linken;
# schlaegt er fehl, bricht der Build ab.

TEMPLATE = subdirs

SUBDIRS += \
    tst_wordclock \
    tst_clockcontroller \
    tst_singleinstance \
    tst_ui

# Test fuer das QML-Modul (Plasma-Hintergrund)
!wasm:qtHaveModule(quick): SUBDIRS += tst_qml

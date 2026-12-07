// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Plasma-Hintergrund "Word Clock" - fuer Arbeitsflaeche und Sperrbildschirm.
// Bewusst schlicht: nur das Raster, kein Netzwerk, keine Webinhalte.

import QtQuick
import org.kde.plasma.plasmoid
import de.h_da.wordclock

WallpaperItem {
    id: root

    accentColor: "#1e2a55"

    WordClockView {
        anchors.fill: parent
    }
}

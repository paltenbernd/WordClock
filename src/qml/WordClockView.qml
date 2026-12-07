// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Buchstabenraster der Wortuhr fuer Qt Quick (Plasma-Hintergrund, Sperrbildschirm).
// Gleiche Geometrie und Farben wie das Desktop-Widget.

import QtQuick
import de.h_da.wordclock

Rectangle {
    id: view

    property color onColor: "white"
    property color offColor: "#1e2a55"
    property alias sentence: clock.sentence

    // Zellengroesse: quadratische Zellen, 0,6 Zellen Rand ringsum
    readonly property real cellSize: Math.min(width / (clock.columns + 1.2),
                                              height / (clock.rows + 1.2))
    readonly property int letterPixelSize: Math.max(1, Math.floor(cellSize * 0.55))

    color: "black"

    WordClockModel {
        id: clock
    }

    Grid {
        anchors.centerIn: parent
        columns: clock.columns

        Repeater {
            model: clock.columns * clock.rows

            Text {
                required property int index

                width: view.cellSize
                height: view.cellSize
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: clock.letters.charAt(index)
                font.pixelSize: view.letterPixelSize
                font.bold: true
                color: clock.litMask[index] ? view.onColor : view.offColor
            }
        }
    }
}

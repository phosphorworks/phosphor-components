// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// One zone on the screen while the user moves a window. The frame shows where a window can go.
// `active` is the zone that gets the window: it has the accent color. `label` is the number of the
// zone, and `text` is its name when the user gave it one.
//
// The frame is also the mark for a place with no number: the position of a window in a strip, or
// an empty zone that waits for a window.
//
//   ZoneFrame { x: zone.x; y: zone.y; width: zone.width; height: zone.height; label: "2"; active: true }
Rectangle {
    id: root

    property string label
    property string text
    property bool active: false

    radius: Metrics.radiusCard
    color: active ? Theme.tint(Theme.accent, 0.3) : Theme.tint(Theme.surface, 0.45)
    border.width: active ? Metrics.focusWidth : Metrics.lineWidth
    border.color: active ? Theme.accent : Theme.tint(Theme.text, 0.28)

    Accessible.role: Accessible.Graphic
    Accessible.name: text !== "" ? text : label

    Behavior on color {
        Tint {}
    }
    Behavior on border.color {
        Tint {}
    }

    Column {
        anchors.centerIn: parent
        visible: root.width >= 48 && root.height >= 48
        spacing: Metrics.space4

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.label !== ""
            text: root.label
            textFormat: Text.PlainText
            color: root.active ? Theme.text : Theme.muted
            font.family: Metrics.fontMono
            font.pixelSize: Math.max(Metrics.textHeading, Math.min(64, Math.min(root.width, root.height) * 0.22))
            font.weight: Metrics.weightStrongMono
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.text !== ""
            text: root.text
            textFormat: Text.PlainText
            color: root.active ? Theme.text : Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textBody
            font.weight: Metrics.weightStrong
        }
    }
}

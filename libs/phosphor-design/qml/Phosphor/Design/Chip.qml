// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A short text label on an item, for example the kind of a pack or "Active". `Badge` shows a
// number, and `Chip` shows a word.
//
// `tone` gives the chip a color for a state: "accent", "success", "warning" or "danger". A chip
// that only gives a category keeps the "neutral" tone.
//
// A button that has a chip as its content sets `hovered`, and the chip then shows the pointer.
Rectangle {
    id: root

    property string text
    property string iconName
    property string tone: "neutral"
    property bool hovered: false

    readonly property color _color: tone === "accent" ? Theme.accent : tone === "success" ? Theme.success : tone === "warning" ? Theme.warning : tone === "danger" ? Theme.danger : Theme.muted

    implicitWidth: row.implicitWidth + 2 * Metrics.space8
    implicitHeight: 22
    radius: height / 2
    color: tone === "neutral" ? Theme.track : Theme.tint(_color, 0.22)

    Accessible.role: Accessible.StaticText
    Accessible.name: text

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: root.hovered ? Theme.hover : "transparent"

        Behavior on color {
            Tint {}
        }
    }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: Metrics.space4

        Icon {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.iconName !== ""
            name: root.iconName
            size: 12
            color: root.tone === "neutral" ? Theme.muted : root._color
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            textFormat: Text.PlainText
            color: Theme.text
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textCaption
            font.weight: Metrics.weightStrong
        }
    }
}

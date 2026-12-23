// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The frame of a preview. The app puts the picture in it. When the picture is not available, the
// frame shows why: `status` is "ready", "loading", "unavailable" or "error". `text` replaces
// the default text of a state.
Rectangle {
    id: root

    property string status: "ready"
    property string text
    default property alias content: slot.data

    readonly property string _text: text !== "" ? text : status === "loading" ? qsTr("Loading the preview") : status === "error" ? qsTr("The preview has an error") : qsTr("No preview")

    implicitWidth: 320
    implicitHeight: 180
    radius: Metrics.radiusCard
    color: Theme.field
    clip: true

    Item {
        id: slot

        anchors.fill: parent
        visible: root.status === "ready"
    }

    Column {
        anchors.centerIn: parent
        visible: root.status !== "ready"
        spacing: Metrics.space8

        Accessible.role: Accessible.StaticText
        Accessible.name: root._text

        Spinner {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.status === "loading"
        }

        Icon {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.status !== "loading"
            name: root.status === "error" ? "warning" : "image"
            size: Metrics.iconLarge
            color: root.status === "error" ? Theme.warning : Theme.muted
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(implicitWidth, root.width - 2 * Metrics.space16)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: root._text
            textFormat: Text.PlainText
            color: Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightBody
        }
    }
}

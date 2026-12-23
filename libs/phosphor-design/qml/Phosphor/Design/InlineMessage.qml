// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A message about the state of a page: "info", "warning", "error" or "success". The color and the
// icon show the kind. `text` says what is true, and what the user must do if there is something to
// do. Put at most one action inside. `dismissable` adds a button that closes the message.
//
//   InlineMessage {
//       kind: "warning"
//       text: "The daemon is not running."
//       Button { text: "Start" }
//   }
Rectangle {
    id: root

    property string kind: "info"
    property string text
    property alias font: label.font
    property bool dismissable: false
    default property alias actions: slot.data

    signal dismissed

    readonly property color _color: kind === "error" ? Theme.danger : kind === "warning" ? Theme.warning : kind === "success" ? Theme.success : Theme.accent

    implicitWidth: Metrics.pageWidth
    implicitHeight: Math.max(Metrics.listRowHeight, label.implicitHeight + 2 * Metrics.space12)
    radius: Metrics.radiusCard
    color: Theme.tint(_color, 0.14)

    Accessible.role: kind === "error" || kind === "warning" ? Accessible.AlertMessage : Accessible.StaticText
    Accessible.name: text

    Icon {
        id: mark

        x: Metrics.padCard
        anchors.verticalCenter: parent.verticalCenter
        name: root.kind === "success" ? "check" : root.kind === "info" ? "info" : "warning"
        size: Metrics.iconSize
        color: root._color
    }

    Text {
        id: label

        anchors.left: mark.right
        anchors.leftMargin: Metrics.iconGap
        anchors.right: trailing.left
        anchors.rightMargin: Metrics.space12
        anchors.verticalCenter: parent.verticalCenter
        text: root.text
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        color: Theme.text
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textBody
        font.weight: Metrics.weightBody
        lineHeight: Math.round(Metrics.lineBody * font.pixelSize / Metrics.textBody)
        lineHeightMode: Text.FixedHeight
    }

    Row {
        id: trailing

        anchors.right: parent.right
        anchors.rightMargin: root.dismissable ? Metrics.space8 : Metrics.padCard
        anchors.verticalCenter: parent.verticalCenter
        spacing: Metrics.space4

        Row {
            id: slot

            anchors.verticalCenter: parent.verticalCenter
            spacing: Metrics.gap
        }

        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.dismissable
            iconName: "close"
            text: qsTr("Dismiss")
            onClicked: root.dismissed()
        }
    }
}

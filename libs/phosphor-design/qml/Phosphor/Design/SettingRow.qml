// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// One setting. Its name is at the left and its control is at the right.
//
//   SettingGroup {
//       SettingRow { text: "Smart gaps"; Switch {} }
//       SettingRow { text: "Gap"; Slider { from: 0; to: 24 } }
//   }
//
// There is no description property, and this is intended. If the name and the control do not
// explain a setting, change the name or put a preview above the group.
//
// Set `modified` when the value is not the default. The row then shows a button that sends
// `reset`. A row that is not `enabled` shows its name in the muted color.
Item {
    id: root

    property string text
    // The name for a screen reader, also in the name of the reset button. Give it when `text` is clear only together
    // with the row above, for example "Dim screens, On battery".
    property string accessibleName: text
    property bool modified: false
    default property alias control: slot.data

    signal reset

    width: parent ? parent.width : implicitWidth
    implicitWidth: label.implicitWidth + slot.childrenRect.width + Metrics.space16
    implicitHeight: Math.max(Metrics.rowHeight, slot.childrenRect.height + 2 * Metrics.space8)

    Accessible.role: Accessible.Grouping
    Accessible.name: accessibleName

    // The line above each row, but not above the first row of its group.
    Rectangle {
        width: parent.width
        height: Metrics.lineWidth
        color: Theme.line
        visible: root.y > 0
    }

    Text {
        id: label

        anchors.left: parent.left
        anchors.right: revert.visible ? revert.left : slot.left
        anchors.rightMargin: revert.visible ? Metrics.space8 : Metrics.space16
        anchors.verticalCenter: parent.verticalCenter
        text: root.text
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: root.enabled ? Theme.text : Theme.muted
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textBody
        font.weight: Metrics.weightBody
        // A row can show a value of the user. The ligatures of the font show "--" as one dash.
        font.features: {
            "liga": 0
        }
    }

    IconButton {
        id: revert

        anchors.right: slot.left
        anchors.rightMargin: Metrics.space8
        anchors.verticalCenter: parent.verticalCenter
        visible: root.modified
        iconName: "restart"
        text: qsTr("Reset %1").arg(root.text)
        Accessible.name: qsTr("Reset %1").arg(root.accessibleName)
        onClicked: root.reset()
    }

    Item {
        id: slot

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: childrenRect.width
        height: childrenRect.height
    }
}

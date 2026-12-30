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
    property bool modified: false
    default property alias control: slot.data

    signal reset

    width: parent ? parent.width : implicitWidth
    implicitWidth: label.implicitWidth + slot.childrenRect.width + Metrics.space16
    implicitHeight: Math.max(Metrics.rowHeight, slot.childrenRect.height + 2 * Metrics.space8)

    Accessible.role: Accessible.Grouping
    Accessible.name: text

    // The line above each row, but not above the first row of its group.
    Rectangle {
        width: parent.width
        height: Metrics.lineWidth
        color: Theme.line
        visible: {
            // A new order of the rows changes the position, but it gives no signal for `children`.
            void root.y;
            return root.parent !== null && root.parent.children[0] !== root;
        }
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
    }

    IconButton {
        id: revert

        anchors.right: slot.left
        anchors.rightMargin: Metrics.space8
        anchors.verticalCenter: parent.verticalCenter
        visible: root.modified
        iconName: "restart"
        text: qsTr("Reset %1").arg(root.text)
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

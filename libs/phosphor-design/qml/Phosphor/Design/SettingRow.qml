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
    // Keeps the place of the reset button free, also when the button does not show. The name of the row then has the same
    // width before and after a change. Use it for rows with little space for the name.
    property bool reservesReset: false
    readonly property bool _hasResetPlace: reservesReset || revert.visible
    // The row does not have room for all of the name.
    readonly property bool textCut: label.truncated
    // The line above the row. The first row of a group has none. A row that is the first item of a wrapper cannot see
    // its place in the group, so the wrapper gives it: `lineAbove: wrapper.y > 0`.
    property bool lineAbove: y > 0
    default property alias control: slot.data

    signal reset

    width: parent ? parent.width : implicitWidth
    implicitWidth: label.implicitWidth + slot.childrenRect.width + Metrics.space16 + (reservesReset ? revert.width : 0)
    implicitHeight: Math.max(Metrics.rowHeight, slot.childrenRect.height + 2 * Metrics.space8)

    Accessible.role: Accessible.Grouping
    Accessible.name: accessibleName

    Rectangle {
        width: parent.width
        height: Metrics.lineWidth
        color: Theme.line
        visible: root.lineAbove
    }

    Text {
        id: label

        anchors.left: parent.left
        anchors.right: root._hasResetPlace ? revert.left : slot.left
        anchors.rightMargin: root._hasResetPlace ? Metrics.space8 : Metrics.space16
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

    ResetButton {
        id: revert

        anchors.right: slot.left
        anchors.rightMargin: Metrics.space8
        anchors.verticalCenter: parent.verticalCenter
        modified: root.modified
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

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
//
// With `wrapsControl`, a control that does not fit beside the name goes below it.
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
    // Puts the control on a line below the name when the two do not fit on one line. The control then starts at the left
    // edge, and the reset button stays on the line of the name. Use it for a wide control, such as a `Segmented`. Set
    // `reservesReset` too when the row has a reset button, so that a change of the value does not move the control.
    property bool wrapsControl: false
    // The control is below the name. Only natural widths count here, and nothing that this value changes.
    readonly property bool controlBelow: wrapsControl && width > 0 && slot.width > 0 && label.implicitWidth + _nameGap + slot.width > width
    readonly property real _nameGap: reservesReset || modified ? 2 * Metrics.space8 + revert.width : Metrics.space16
    readonly property real _nameHeight: Math.max(label.implicitHeight, revert.height)
    // The row does not have room for all of the name.
    readonly property bool textCut: label.truncated
    // The line above the row. The first row of a group has none. A row that is the first item of a wrapper cannot see
    // its place in the group, so the wrapper gives it: `lineAbove: wrapper.y > 0`.
    property bool lineAbove: y > 0
    default property alias control: slot.data

    signal reset

    width: parent ? parent.width : implicitWidth
    implicitWidth: label.implicitWidth + slot.childrenRect.width + Metrics.space16 + (reservesReset ? revert.width : 0)
    implicitHeight: controlBelow ? Metrics.space8 + _nameHeight + Metrics.space8 + slot.height + Metrics.space12 : Math.max(Metrics.rowHeight, slot.childrenRect.height + 2 * Metrics.space8)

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
        anchors.right: root._hasResetPlace ? revert.left : root.controlBelow ? parent.right : slot.left
        anchors.rightMargin: root._hasResetPlace ? Metrics.space8 : root.controlBelow ? 0 : Metrics.space16
        anchors.verticalCenter: parent.verticalCenter
        // The anchor rounds both halves, so the offset does too. The name then stands on a whole pixel.
        anchors.verticalCenterOffset: root.controlBelow ? Metrics.space8 + Math.round(root._nameHeight / 2) - Math.round(root.height / 2) : 0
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

        anchors.right: root.controlBelow ? parent.right : slot.left
        anchors.rightMargin: root.controlBelow ? 0 : Metrics.space8
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: label.anchors.verticalCenterOffset
        modified: root.modified
        text: qsTr("Reset %1").arg(root.text)
        Accessible.name: qsTr("Reset %1").arg(root.accessibleName)
        onClicked: root.reset()
    }

    Item {
        id: slot

        // The margin moves the control to the left edge. Another anchor would change its width.
        anchors.right: parent.right
        anchors.rightMargin: root.controlBelow ? parent.width - width : 0
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: root.controlBelow ? parent.height - height - Metrics.space12 - Math.round(parent.height / 2) + Math.round(height / 2) : 0
        width: childrenRect.width
        height: childrenRect.height
    }
}

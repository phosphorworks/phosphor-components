// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import Phosphor.Design

// One entry of a menu. A checked item shows a check at its end. A submenu shows a chevron.
//
// `iconName` is an icon of the set (Icons), at the start of the item. `keys` is the shortcut of the
// action, one entry for each key, as keycaps at the end of the item. With `iconSpace`, an item
// without an icon keeps the space of the icon. Its text then starts where the text of an item
// with an icon starts.
//
//   MenuItem { text: qsTr("Copy"); iconName: "copy"; keys: ["Ctrl", "Shift", "C"] }
T.MenuItem {
    id: control

    property string iconName
    property list<string> keys
    property bool iconSpace: iconName !== ""

    // The space at the end: the check or the chevron, or the padding only.
    readonly property real _end: checkable || subMenu !== null ? Metrics.space10 + Metrics.iconSmall + Metrics.space8 : Metrics.space10
    readonly property real _startPadding: Metrics.space10 + (iconSpace ? Metrics.iconSmall + Metrics.iconGap : 0)
    readonly property real _endPadding: _end + (keys.length > 0 ? keyRow.implicitWidth + Metrics.space12 : 0)

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
    padding: 0
    // In a right-to-left language, the start is at the right.
    leftPadding: mirrored ? _endPadding : _startPadding
    rightPadding: mirrored ? _startPadding : _endPadding
    spacing: Metrics.space10

    Accessible.description: keys.join("+")

    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightBody

    icon.width: Metrics.iconSmall
    icon.height: Metrics.iconSmall
    icon.color: Theme.muted

    contentItem: IconLabel {
        spacing: control.spacing
        mirrored: control.mirrored
        display: control.display
        alignment: Qt.AlignLeft
        icon: control.icon
        text: control.text
        font: control.font
        color: control.enabled ? Theme.text : Theme.muted
    }

    Icon {
        x: control.mirrored ? control.width - width - Metrics.space10 : Metrics.space10
        y: (control.height - height) / 2
        visible: control.iconName !== ""
        name: control.iconName
        size: Metrics.iconSmall
        color: Theme.muted
        opacity: control.enabled ? 1 : Theme.disabled
    }

    Row {
        id: keyRow

        x: control.mirrored ? control._end : control.width - control._end - width
        y: (control.height - height) / 2
        spacing: Metrics.space4
        opacity: control.enabled ? 1 : Theme.disabled

        Repeater {
            model: control.keys

            Keycap {
                required property string modelData

                text: modelData
            }
        }
    }

    indicator: Icon {
        x: control.mirrored ? Metrics.space10 : control.width - width - Metrics.space10
        y: (control.height - height) / 2
        name: "check"
        size: Metrics.iconSmall
        color: Theme.accent
        visible: control.checkable
        opacity: control.checked ? 1 : 0
        scale: control.checked ? 1 : 0.4

        Behavior on opacity {
            Fade {}
        }
        Behavior on scale {
            FlowSpring {
                epsilon: 0.002
            }
        }
    }

    arrow: Icon {
        x: control.mirrored ? Metrics.space10 : control.width - width - Metrics.space10
        y: (control.height - height) / 2
        name: "chevronRight"
        size: Metrics.iconSmall
        color: Theme.muted
        visible: control.subMenu !== null
    }

    background: Rectangle {
        implicitWidth: 188
        implicitHeight: 36
        radius: Metrics.radiusControl
        color: control.highlighted || control.down ? Theme.hover : "transparent"

        Behavior on color {
            Tint {}
        }
    }
}

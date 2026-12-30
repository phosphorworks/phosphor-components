// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// One layout in a list of layouts: its picture and its name. Use it in the layout picker, in the
// selector that a drag opens and on a page of layouts.
//
// `zones` is the list of windows of LayoutPreview. `current` is the layout that the screen uses,
// and its name has a check mark. `selected` is the layout that the user chose. It is on, so it has
// the selected tint and an edge of the accent. `cursor` is the card of the arrow keys, when a
// parent moves the cursor and the card does not have the keyboard focus. It has a focus ring
// outside the card, as keyboard focus does, when the card can be taken. `locked` is a layout that the user cannot take now.
// It is dim and has a lock. A card that is not enabled is dim and has no lock, for a list where
// one lock is on the list. `chip` is the kind of the layout when the list has more than one kind.
//
//   LayoutCard { text: "Columns"; zones: columns; current: true; onClicked: screen.layout = "columns" }
T.AbstractButton {
    id: root

    Keys.forwardTo: HeldKeys

    property var zones: []
    property string chip
    property bool current: false
    property bool selected: false
    property bool cursor: false
    property bool locked: false
    // The width of the screen divided by its height.
    property real ratio: 16 / 9
    property string axis
    // The size of the picture. The card is larger by its padding and by the row of the name.
    property real previewWidth: 152

    readonly property bool _usable: enabled && !locked

    implicitWidth: previewWidth + 2 * Metrics.space10
    implicitHeight: Metrics.space10 + Math.round(previewWidth / ratio) + Metrics.space8 + Metrics.lineRow + Metrics.space8
    // A locked card takes no press.
    enabled: !locked
    hoverEnabled: true

    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.description: locked ? qsTr("Locked") : current ? qsTr("Current layout") : ""
    // A screen reader finds the card of the cursor and the chosen layout.
    Accessible.focused: cursor || activeFocus
    Accessible.checkable: true
    Accessible.checked: selected

    background: Rectangle {
        radius: Metrics.radiusCard
        color: root.selected ? Theme.selected : root.hovered && root._usable ? Theme.hover : "transparent"
        border.width: root.selected ? Metrics.focusWidth : 0
        border.color: Theme.accent

        Behavior on color {
            Tint {}
        }

        FocusRing {
            target: root
            around: parent.radius
            visible: root.visualFocus || (root.cursor && root._usable)
        }
    }

    contentItem: Item {
        Rectangle {
            id: well

            x: Metrics.space10
            y: Metrics.space10
            width: root.previewWidth
            height: Math.round(root.previewWidth / root.ratio)
            radius: Metrics.radiusInner + Metrics.space2
            color: Theme.desktop
            opacity: root._usable ? 1 : Theme.disabled

            LayoutPreview {
                anchors.fill: parent
                anchors.margins: Metrics.space2
                windowColor: Theme.field
                windows: root.zones
                axis: root.axis
            }
        }

        Icon {
            anchors.centerIn: well
            visible: root.locked
            name: "lock"
            size: Metrics.iconLarge
            color: Theme.text
        }

        Row {
            x: Metrics.space10
            y: well.y + well.height + Metrics.space8
            width: well.width
            height: Metrics.lineRow
            spacing: Metrics.space6

            Text {
                id: label

                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, parent.width - (mark.visible ? mark.width + parent.spacing : 0) - (kind.visible ? kind.width + parent.spacing : 0))
                text: root.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: root._usable ? Theme.text : Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightStrong
            }

            Icon {
                id: mark

                anchors.verticalCenter: parent.verticalCenter
                visible: root.current
                name: "check"
                size: Metrics.iconSmall
                color: Theme.accent
            }

            Chip {
                id: kind

                anchors.verticalCenter: parent.verticalCenter
                visible: root.chip !== ""
                text: root.chip
                scale: 0.86
                transformOrigin: Item.Left
            }
        }
    }
}

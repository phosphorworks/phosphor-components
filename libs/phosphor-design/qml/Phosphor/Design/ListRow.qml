// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// One row of a list from which the user selects an item: networks, devices, outputs, apps.
//
// The row shows a state with a drawing and not with text. `selected` gives the row the accent color
// and a check. `busy` shows a spinner. `secure` shows a lock. `value` shows a real value, for
// example a battery level. An item that you put in the row appears below it. Put a password field
// or a pairing code there.
//
// `icon` is a line icon of the set. `art` is for the icon of an app: the component fills the place
// of the icon, and the row does not tint it.
//
// `description` tells a screen reader what the row does not show, after the value. A list that
// moves a cursor of its own sets `tabStop` to false, so that the list is one Tab stop. `hovered` is
// true while the pointer is over the row itself.
Column {
    id: root

    property string icon
    property Component art: null
    property real iconOpacity: 1 // signal strength, say
    property string text
    property string value
    property string description
    property bool secure: false
    property bool selected: false
    property bool busy: false
    property bool highlighted: false // the keyboard's current row in a launcher
    property alias font: label.font // of the text; the size of the value follows it
    property bool tabStop: true
    readonly property alias hovered: row.hovered
    default property alias extra: extraSlot.data

    signal clicked

    readonly property color _ink: selected ? Theme.accent : Theme.text

    width: parent ? parent.width : implicitWidth
    opacity: Theme.disabledOpacity(root)

    T.AbstractButton {
        id: row

        Keys.forwardTo: HeldKeys

        width: root.width
        implicitHeight: Metrics.listRowHeight
        focusPolicy: root.tabStop ? Qt.StrongFocus : Qt.NoFocus

        Accessible.name: root.text
        Accessible.description: [root.value, root.description].filter(part => part !== "").join(", ")
        Accessible.selected: root.selected || root.highlighted

        onClicked: root.clicked()

        contentItem: Item {
            Icon {
                id: glyph

                x: Metrics.padRow
                anchors.verticalCenter: parent.verticalCenter
                name: root.icon
                color: root._ink
                opacity: root.iconOpacity
                visible: root.icon !== "" && root.art === null
            }

            Loader {
                anchors.fill: glyph
                active: root.art !== null
                sourceComponent: root.art
            }

            Text {
                id: label

                readonly property bool hasIcon: root.icon !== "" || root.art !== null

                anchors.left: label.hasIcon ? glyph.right : parent.left
                anchors.leftMargin: label.hasIcon ? 12 : 10
                anchors.right: trailing.left
                anchors.rightMargin: Metrics.space8
                anchors.verticalCenter: parent.verticalCenter
                text: root.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: root._ink
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textRow
                font.weight: Metrics.weightBody
                // It can show the name of a file. The ligatures of the font show "--" as one dash.
                font.features: {
                    "liga": 0
                }

                Behavior on color {
                    Tint {}
                }
            }

            Row {
                id: trailing

                anchors.right: parent.right
                anchors.rightMargin: Metrics.space10
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.space10

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.value !== ""
                    text: root.value
                    textFormat: Text.PlainText
                    color: Theme.muted
                    font.family: Metrics.fontMono
                    font.pixelSize: Math.round(Metrics.textLabel * label.font.pixelSize / Metrics.textRow)
                    font.weight: Metrics.weightBody
                    // It can show a value of the user. The ligatures of the font show "--" as one dash.
                    font.features: {
                        "liga": 0,
                        "calt": 0
                    }
                }

                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.secure
                    name: "lock"
                    size: Metrics.iconSmall
                    color: Theme.muted
                }

                Spinner {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.busy
                }

                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !root.busy
                    name: "check"
                    color: Theme.accent
                    opacity: root.selected ? 1 : 0
                    scale: root.selected ? 1 : 0.4

                    Behavior on opacity {
                        Fade {}
                    }
                    Behavior on scale {
                        FlowSpring {
                            epsilon: 0.002
                        }
                    }
                }
            }
        }

        background: Rectangle {
            radius: Metrics.radiusControl + 2
            color: root.highlighted ? Theme.selected : row.enabled && row.hovered ? Theme.hover : "transparent"

            Behavior on color {
                Tint {}
            }

            FocusRing {
                target: row
                around: parent.radius
            }
        }
    }

    Item {
        id: extraSlot

        width: root.width
        height: childrenRect.height
        visible: children.length > 0
    }
}

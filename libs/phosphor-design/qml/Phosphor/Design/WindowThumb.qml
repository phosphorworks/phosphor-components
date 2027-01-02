// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A window that the user can select: its picture, the icon of its app and its title. Use it where
// the user fills a zone with one of the open windows.
//
// `picture` is the picture of the window. A window with no picture shows the icon of its app.
//
//   WindowThumb { text: "Firefox"; iconName: "globe"; picture: thumbnail; onClicked: zone.take(window) }
T.AbstractButton {
    id: root

    Keys.forwardTo: HeldKeys

    property string iconName
    property url picture

    readonly property bool _hasPicture: picture.toString() !== ""

    implicitWidth: 168
    implicitHeight: Math.round(implicitWidth * 0.62) + Metrics.lineRow + Metrics.space8
    hoverEnabled: true

    Accessible.role: Accessible.Button
    Accessible.name: text

    background: Item {}

    contentItem: Item {
        Rectangle {
            id: frame

            width: parent.width
            height: parent.height - Metrics.lineRow - Metrics.space8
            radius: Metrics.radiusControl
            color: Theme.surface
            border.width: (root.enabled && root.hovered) || root.down ? Metrics.focusWidth : Metrics.lineWidth
            border.color: (root.enabled && root.hovered) || root.down ? Theme.accent : Theme.line

            Behavior on border.color {
                Tint {}
            }

            // The hover border stays, and keyboard focus is the ring outside it.
            FocusRing {
                target: root
            }

            Image {
                anchors.fill: parent
                anchors.margins: frame.border.width
                visible: root._hasPicture
                source: root.picture
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }

            Icon {
                anchors.centerIn: parent
                visible: !root._hasPicture
                name: root.iconName
                size: Math.min(Metrics.iconLarge * 1.5, parent.height * 0.4)
                color: Theme.muted
            }
        }

        Row {
            y: frame.height + Metrics.space8
            width: parent.width
            height: Metrics.lineRow
            spacing: Metrics.space6

            Icon {
                id: glyph

                anchors.verticalCenter: parent.verticalCenter
                visible: root._hasPicture && root.iconName !== ""
                name: root.iconName
                size: Metrics.iconSmall
                color: Theme.muted
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - (glyph.visible ? glyph.width + parent.spacing : 0)
                text: root.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: (root.enabled && root.hovered) || root.down ? Theme.text : Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightStrong
                // It can show the title of a window. The ligatures of the font show "--" as one dash.
                font.features: {
                    "liga": 0
                }
            }
        }
    }
}

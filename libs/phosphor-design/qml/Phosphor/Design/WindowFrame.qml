// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Effects

// A window of a Phosphor app: a title bar and the content below it.
//
// The title bar shows the icon of the app, one title and the three window buttons. The focused
// window has an edge in the accent color and a bright title. A window that is not focused has a dim
// title. The focused window is a state, not keyboard focus, so it does not take Theme.focus.
//
// In an app, the desktop draws the title bar, because the suite does not own the frame of a window.
// WindowFrame shows that title bar, so it has no tab and no control of the app. Put the tabs and
// the controls of the app in a WindowRow at the top of the content.
//
// `icon` is a line icon of the set. `art` is for the icon of an app: the component fills the place
// of the icon.
//
//   WindowFrame { icon: "terminal"; title: "Terminal"; focused: true; Terminal { anchors.fill: parent } }
Rectangle {
    id: root

    property string icon
    property Component art: null
    property string title
    property bool focused: false
    property bool buttons: true
    default property alias content: body.data

    readonly property real titleHeight: Metrics.compact ? 30 : 36

    signal minimized
    signal maximized
    signal closed

    implicitWidth: 480
    implicitHeight: 320
    radius: Metrics.radiusSurface
    color: Theme.surface
    border.width: focused ? Metrics.focusWidth : Metrics.lineWidth
    border.color: focused ? Theme.accent : Theme.line

    Behavior on border.color {
        Tint {}
    }

    Item {
        id: bar

        x: root.border.width
        y: root.border.width
        width: root.width - 2 * root.border.width
        height: root.titleHeight

        Icon {
            id: glyph

            x: Metrics.padCard - root.border.width
            anchors.verticalCenter: parent.verticalCenter
            visible: root.icon !== "" && root.art === null
            name: root.icon
            size: Metrics.iconSmall
            color: root.focused ? Theme.text : Theme.muted
        }

        Loader {
            anchors.fill: glyph
            active: root.art !== null
            sourceComponent: root.art
        }

        Text {
            readonly property bool hasIcon: root.icon !== "" || root.art !== null

            anchors.left: hasIcon ? glyph.right : parent.left
            anchors.leftMargin: hasIcon ? Metrics.iconGap : Metrics.padCard
            anchors.right: trailing.left
            anchors.rightMargin: Metrics.space8
            anchors.verticalCenter: parent.verticalCenter
            text: root.title
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: root.focused ? Theme.text : Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightStrong
            // It can show the title of a window. The ligatures of the font show "--" as one dash.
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
            anchors.rightMargin: Metrics.space8
            anchors.verticalCenter: parent.verticalCenter
            spacing: Metrics.space2

            IconButton {
                visible: root.buttons
                iconName: "minimize"
                text: qsTr("Minimize")
                onClicked: root.minimized()
            }
            IconButton {
                visible: root.buttons
                iconName: "maximize"
                text: qsTr("Maximize")
                onClicked: root.maximized()
            }
            IconButton {
                visible: root.buttons
                iconName: "close"
                text: qsTr("Close")
                onClicked: root.closed()
            }
        }
    }

    Item {
        id: body

        x: root.border.width
        y: bar.y + bar.height
        width: root.width - 2 * root.border.width
        height: root.height - y - root.border.width
        clip: true
        // `clip` cuts to a rectangle. The content of an app has square corners, so it would
        // cover the round corners of the frame at the bottom. The mask gives the content the
        // shape of the frame. The software renderer has no effects, so it gets no mask.
        layer.enabled: GraphicsInfo.api !== GraphicsInfo.Software
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: bodyMask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1
        }
    }

    Rectangle {
        id: bodyMask

        width: body.width
        height: body.height
        visible: false
        layer.enabled: true
        bottomLeftRadius: Math.max(0, root.radius - root.border.width)
        bottomRightRadius: bottomLeftRadius
        color: "black"
    }

    // The edge again, above the content. Content that fills the frame does not cover the line.
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: "transparent"
        border.width: root.border.width
        border.color: root.border.color
    }
}

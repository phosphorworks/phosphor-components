// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// One app in the bar or in the dock: the app that the user pinned, or an app that runs. A press
// starts the app or goes to its window.
//
// `source` is the icon of the app. The icon has its own colors, and the button does not tint it
// and does not make it dim. An app with no icon shows `iconName`, a line icon of the set. `art`
// is for an icon that is a drawing and not a file: the component fills the place of the icon, and
// it reads the app from `parent.app`.
//
// Shape and position show the state, and no text does. An app that runs has a dot below its
// icon, and the dot is wide when the app has more than one window. An app that starts has a dot
// that pulses. A task of the app shows as a level in the place of the dot: set `progress` from 0
// to 1. The app that has the focus has the pill of the current item behind its icon. An app that
// needs the user has the badge, and `count` puts a number in the badge. `active` is the app whose
// panel is open.
//
// `zoom` makes the icon larger. The dock sets it for the apps near the pointer.
//
// The user can turn each mark off. `dotVisible` is the dot of an app that runs. `pillVisible` is
// the pill of the app that has the focus: with no pill, the dot of that app keeps the accent
// color. `badgeVisible` is the badge of an app that needs the user. `lively` is the move of the
// icon when the app starts to need the user.
//
//   AppButton { text: "Files"; source: icons.url("files"); running: true; onClicked: apps.activate(0) }
T.AbstractButton {
    id: root

    Keys.forwardTo: HeldKeys

    property url source
    property string iconName
    property Component art: null
    // The data of the app, for `art`.
    property var app: null
    property real size: 22
    property real zoom: 1
    property bool running: false
    property int windows: 1
    property bool launching: false
    property real progress: -1
    property bool focused: false
    property bool attention: false
    property int count: 0
    property bool active: false
    property bool dotVisible: true
    property bool pillVisible: true
    property bool badgeVisible: true
    property bool lively: true

    // The menu of the app: a press of the right button, or a long press.
    signal menuRequested

    readonly property bool _hasImage: source.toString() !== "" && art === null
    readonly property real _size: Math.round(size * zoom)
    // Each icon is at the same height, with the place of the dot below it. An app that does not
    // run keeps that place empty, so the icons of a row are in one line.
    readonly property real _lift: Math.round(size * 0.1)
    // The icon moves up one time when the app starts to need the user. An app that needs the user
    // when the row first shows does not move.
    property real _hop: 0
    property bool _ready: false

    implicitWidth: _size + Math.round(size * 0.64)
    implicitHeight: _size + Math.round(size * 0.46)
    hoverEnabled: true
    onPressAndHold: menuRequested()
    onAttentionChanged: if (attention && lively && _ready)
        hop.restart()
    Component.onCompleted: _ready = true

    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.description: focused ? qsTr("Has the focus") : launching ? qsTr("Starts") : running ? qsTr("Runs") : ""

    // Up and then down again. The two steps are one animation, so the icon always comes back.
    SequentialAnimation {
        id: hop

        SnapSpring {
            target: root
            property: "_hop"
            to: -Math.round(root.size * 0.3)
        }

        SnapSpring {
            target: root
            property: "_hop"
            to: 0
        }
    }

    background: Rectangle {
        radius: Math.min(height / 2, Metrics.radiusControl + root.size * 0.2)
        color: (root.focused && root.pillVisible) || root.active ? Theme.selected : root.enabled && root.hovered ? Theme.hover : "transparent"

        Behavior on color {
            Tint {}
        }

        FocusRing {
            target: root
            around: parent.radius
        }
    }

    contentItem: Item {
        scale: root.down ? Metrics.pressScale : 1

        Behavior on scale {
            SnapSpring {
                epsilon: 0.002
            }
        }

        // The place of the icon. The picture, the line icon and the drawing fill it.
        Item {
            id: face

            anchors.centerIn: parent
            anchors.verticalCenterOffset: -root._lift + root._hop
            width: root._size
            height: root._size

            Image {
                anchors.fill: parent
                visible: root._hasImage
                source: root.source
                sourceSize.width: Math.ceil(root.size * 3)
                sourceSize.height: Math.ceil(root.size * 3)
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                smooth: true
                mipmap: true
            }

            Icon {
                anchors.centerIn: parent
                visible: !root._hasImage && root.art === null && root.iconName !== ""
                name: root.iconName
                size: Math.round(root._size * 0.82)
                color: root.focused || root.active ? Theme.accent : root.running ? Theme.text : Theme.muted
            }

            Loader {
                readonly property var app: root.app

                anchors.fill: parent
                active: root.art !== null
                sourceComponent: root.art
            }
        }

        // The dot of an app that runs. An app with more than one window has a wide dot. The dot of
        // an app that starts pulses.
        Rectangle {
            id: dot

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Math.max(1, Math.round(root.size * 0.06))
            visible: root.dotVisible && (root.running || root.launching) && root.progress < 0
            width: Math.round(root.size * (root.windows > 1 && root.running ? 0.46 : 0.18))
            height: Math.max(3, Math.round(root.size * 0.12))
            radius: height / 2
            color: root.focused ? Theme.accent : Theme.muted

            Behavior on width {
                FlowSpring {}
            }

            SequentialAnimation on opacity {
                running: root.launching && dot.visible
                loops: Animation.Infinite
                alwaysRunToEnd: true

                Fade {
                    to: 0.25
                    duration: 500
                }
                Fade {
                    to: 1
                    duration: 500
                }
            }
        }

        // The task of the app, as a level in the place of the dot.
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: dot.anchors.bottomMargin
            visible: root.progress >= 0
            width: Math.round(root.size * 0.8)
            height: dot.height
            radius: height / 2
            color: Theme.track

            Rectangle {
                width: Math.max(parent.height, parent.width * Math.min(1, Math.max(0, root.progress)))
                height: parent.height
                radius: height / 2
                color: Theme.accent
            }
        }

        Badge {
            anchors.right: face.right
            anchors.rightMargin: -Math.round(root.size * 0.16)
            anchors.top: face.top
            anchors.topMargin: -Math.round(root.size * 0.1)
            visible: root.badgeVisible && (root.attention || root.count > 0)
            count: root.count
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: root.menuRequested()
    }
}

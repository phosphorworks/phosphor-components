// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A short message about something that the app did, for example "Layout copied". It goes away
// after `duration` milliseconds. A `duration` of 0 keeps it until the app sets `shown` to false.
// `actionText` adds one action, for example "Undo".
//
//   Toast { id: toast }
//   ...
//   toast.show("Layout copied")
Rectangle {
    id: root

    property string text
    property string actionText
    property bool shown: false
    property int duration: 4000

    signal action

    function show(message) {
        if (message !== undefined)
            text = message;
        shown = true;
        if (duration > 0)
            timer.restart();
    }

    implicitWidth: row.implicitWidth + 2 * Metrics.space16
    implicitHeight: Metrics.controlHeight + Metrics.space8
    radius: Metrics.radiusControl
    color: Theme.surface
    border.width: Metrics.lineWidth
    border.color: Theme.line
    opacity: shown ? 1 : 0
    visible: opacity > 0

    Accessible.role: Accessible.AlertMessage
    Accessible.name: text

    Behavior on opacity {
        Fade {}
    }

    Timer {
        id: timer

        interval: root.duration
        onTriggered: root.shown = false
    }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: Metrics.space12

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            textFormat: Text.PlainText
            color: Theme.text
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textBody
            font.weight: Metrics.weightBody
        }

        T.AbstractButton {
            id: act

            Keys.forwardTo: HeldKeys

            anchors.verticalCenter: parent.verticalCenter
            visible: root.actionText !== ""
            implicitWidth: actLabel.implicitWidth + 2 * Metrics.space8
            implicitHeight: Metrics.controlHeight - Metrics.space4
            onClicked: {
                root.shown = false;
                root.action();
            }

            Accessible.name: root.actionText

            contentItem: Text {
                id: actLabel

                text: root.actionText
                textFormat: Text.PlainText
                color: Theme.accent
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightStrong
            }

            background: Rectangle {
                radius: Metrics.radiusControl - 2
                color: act.enabled && act.hovered ? Theme.hover : "transparent"

                FocusRing {
                    target: act
                    around: parent.radius
                }
            }
        }
    }
}

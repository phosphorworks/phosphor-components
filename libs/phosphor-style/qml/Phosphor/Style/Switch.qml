// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

// When the switch is on, the track has the accent color and the knob has the ink color. The knob is
// wider while the user holds it, and it moves on the snap spring. A switch with no text is as wide as
// its track.
T.Switch {
    id: control

    Keys.forwardTo: HeldKeys

    // The room that the text leaves for the track.
    readonly property real _trackRoom: control.text && control.indicator ? control.indicator.width + control.spacing : 0

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding, implicitIndicatorWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
    padding: 0
    spacing: Metrics.space10

    opacity: Theme.disabledOpacity(control)

    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightBody

    indicator: Rectangle {
        implicitWidth: 44
        implicitHeight: 26
        x: control.text ? (control.mirrored ? control.width - width - control.rightPadding : control.leftPadding) : control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        radius: 13
        color: control.checked ? Theme.accent : Theme.track

        Behavior on color {
            Tint {}
        }

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.enabled && control.hovered ? Theme.hover : "transparent"

            Behavior on color {
                Tint {}
            }
        }

        Rectangle {
            x: 3 + (control.checked ? 18 - (control.down ? 7 : 0) : 0)
            y: 3
            width: control.down ? 27 : 20
            height: 20
            radius: 10
            color: control.checked ? Theme.ink : Theme.muted

            Behavior on x {
                SnapSpring {}
            }
            Behavior on width {
                SnapSpring {}
            }
            Behavior on color {
                Tint {}
            }
        }

        FocusRing {
            target: control
            around: 13
        }
    }

    contentItem: Text {
        leftPadding: control.mirrored ? 0 : control._trackRoom
        rightPadding: control.mirrored ? control._trackRoom : 0
        text: control.text
        textFormat: Text.PlainText
        font: control.font
        color: Theme.text
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }
}

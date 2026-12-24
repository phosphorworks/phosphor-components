// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The slider of the shell. It has a thick track, and its fill is the handle. The icon is inside the
// fill. `label` gives the name of the item when a row of sliders needs names. It has the ink color on
// the fill and the text color on the track, so that it is readable at each value.
T.Slider {
    id: control

    property string iconName
    property string label

    // The fill is always wider than the icon, so that the icon is always on the accent.
    readonly property real _least: 46
    readonly property real _fill: _least + visualPosition * (width - _least)

    // Qt calls these two for the actions of a screen reader. Its own step changes the value and sends no
    // `moved`. A handler of `Accessible.increaseAction` or `Accessible.decreaseAction` replaces them.
    function accessibleIncreaseAction(): void {
        _step(true);
    }

    function accessibleDecreaseAction(): void {
        _step(false);
    }

    function _step(up: bool): void {
        const old = value;
        if (!enabled)
            return;
        if (up)
            increase();
        else
            decrease();
        if (value !== old)
            moved();
    }

    component Label: Text {
        x: control._least
        width: Math.max(0, control.width - x - Metrics.space12)
        height: control.height
        verticalAlignment: Text.AlignVCenter
        visible: control.label !== ""
        text: control.label
        textFormat: Text.PlainText
        elide: Text.ElideRight
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textBody
        font.weight: Metrics.weightStrong
    }

    implicitWidth: 220
    implicitHeight: 38

    Accessible.name: label

    background: Rectangle {
        radius: Metrics.radiusCard
        color: Theme.track

        // The part of the label that the fill does not cover.
        Label {
            color: Theme.text
        }

        Rectangle {
            width: control._fill
            height: parent.height
            radius: parent.radius
            color: Theme.accent
            clip: true

            Behavior on width {
                enabled: !control.pressed

                FlowSpring {}
            }

            Icon {
                x: Metrics.space12
                anchors.verticalCenter: parent.verticalCenter
                name: control.iconName
                color: Theme.ink
            }

            Label {
                color: Theme.ink
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.enabled && control.hovered ? Theme.hover : "transparent"

            Behavior on color {
                Tint {}
            }
        }

        FocusRing {
            target: control
            around: parent.radius
        }
    }

    handle: Item {
        x: control._fill
    }
}

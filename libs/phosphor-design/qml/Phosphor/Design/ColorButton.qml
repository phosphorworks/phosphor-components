// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A color that the user can change. The button shows the color and its value. A press opens the
// color picker next to the button, and `edited` tells the app each change. `alpha` lets the user
// change how much of the color is opaque. `text` is the name for a screen reader.
//
// Set `picker` to false for an app that has a picker of its own. A press then only sends `clicked`.
//
//   ColorButton { text: "Border"; color: zone.border; onEdited: zone.border = color }
T.Button {
    id: control

    Keys.forwardTo: HeldKeys

    property color color: Theme.accent
    property bool showValue: true
    property bool picker: true
    property bool alpha: true
    readonly property alias open: popup.opened

    signal edited
    // The color comes from the color scheme and not from the user. The button then shows the word
    // and not the value.
    property bool automatic: false

    readonly property string _value: color.a < 1 ? color.toString().toUpperCase() : ("#" + color.toString().slice(-6).toUpperCase())

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: Metrics.controlHeight
    leftPadding: Metrics.space6
    rightPadding: showValue ? Metrics.padControl : Metrics.space6
    scale: down ? Metrics.pressScale : 1
    opacity: Theme.disabledOpacity(control)
    onClicked: {
        if (popup.opened)
            popup.close();
        else if (picker && !automatic)
            popup.open();
    }

    Accessible.name: text
    Accessible.description: automatic ? qsTr("Automatic") : _value

    Behavior on scale {
        SnapSpring {
            epsilon: 0.002
        }
    }

    contentItem: Row {
        spacing: Metrics.space8

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 18
            height: 18
            radius: 9
            color: control.color
            border.width: Metrics.lineWidth
            border.color: Theme.line
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: control.showValue
            text: control.automatic ? qsTr("Automatic") : control._value
            color: control.automatic ? Theme.muted : Theme.text
            font.family: control.automatic ? Metrics.fontUi : Metrics.fontMono
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightBody
        }
    }

    background: Rectangle {
        radius: Metrics.radiusControl - 1
        color: control.enabled && control.hovered ? Theme.track : Theme.field

        Behavior on color {
            Tint {}
        }

        FocusRing {
            target: control
            around: parent.radius
        }
    }

    // The picker, below the button. It closes with Escape, with a press outside it and with the button.
    T.Popup {
        id: popup

        // The button is smaller while it is pressed, and the popup opens before it has its size again.
        x: control.width / 2 * (1 - 1 / control.scale)
        y: control.height / 2 + (control.height / 2 + Metrics.space6) / control.scale
        implicitWidth: implicitContentWidth
        implicitHeight: implicitContentHeight
        padding: 0
        // The popup stays in the window.
        margins: 0
        // The picker takes the keys, so that Escape closes it.
        focus: true
        // A press on the button closes the popup in onClicked, and not before.
        closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent
        background: null

        contentItem: ColorPicker {
            alpha: control.alpha
            onEdited: {
                control.color = color;
                control.edited();
            }
        }

        onAboutToShow: contentItem.color = control.color
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

// A number that the user changes in steps. The value uses the mono font, so the digits do not move
// when the value changes. `suffix` is the unit, for example "px". A "%" has no gap before it, unless
// the locale writes one. The user can also type a value.
T.SpinBox {
    id: control

    property string suffix
    readonly property real _unitGap: Metrics.unitGap(suffix, locale.name)

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, measure.implicitWidth + unit.implicitWidth + leftPadding + rightPadding + Metrics.space12)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    leftPadding: Metrics.controlHeight
    rightPadding: Metrics.controlHeight
    editable: true
    font.family: Metrics.fontMono
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightBody

    validator: IntValidator {
        locale: control.locale.name
        bottom: Math.min(control.from, control.to)
        top: Math.max(control.from, control.to)
    }

    // The widest value, so the control keeps one width for all its values.
    Text {
        id: measure

        visible: false
        font: control.font
        text: control.textFromValue(Math.abs(control.to) > Math.abs(control.from) ? control.to : control.from, control.locale)
    }

    contentItem: TextInput {
        z: 2
        text: control.displayText
        font: control.font
        color: control.enabled ? Theme.text : Theme.muted
        selectionColor: Theme.tint(Theme.accent, 0.45)
        selectedTextColor: Theme.text
        horizontalAlignment: Qt.AlignHCenter
        verticalAlignment: Qt.AlignVCenter
        rightPadding: unit.visible ? unit.implicitWidth + control._unitGap : 0
        readOnly: !control.editable
        validator: control.validator
        inputMethodHints: control.inputMethodHints
        selectByMouse: true

        Text {
            id: unit

            visible: control.suffix !== ""
            x: (parent.width - parent.rightPadding + parent.contentWidth) / 2 + control._unitGap
            anchors.verticalCenter: parent.verticalCenter
            text: control.suffix
            textFormat: Text.PlainText
            color: Theme.muted
            font: control.font
        }
    }

    up.indicator: Item {
        x: control.mirrored ? 0 : control.width - width
        implicitWidth: Metrics.controlHeight
        implicitHeight: Metrics.controlHeight
        height: control.height
        opacity: enabled ? 1 : Theme.disabled

        Rectangle {
            anchors.fill: parent
            anchors.margins: Metrics.space2
            radius: Metrics.radiusControl - 3
            color: control.up.pressed ? Theme.track : control.up.hovered ? Theme.hover : "transparent"

            Behavior on color {
                Tint {}
            }
        }

        Icon {
            anchors.centerIn: parent
            name: "plus"
            size: Metrics.iconSmall
            color: control.up.hovered ? Theme.text : Theme.muted
        }
    }

    down.indicator: Item {
        x: control.mirrored ? control.width - width : 0
        implicitWidth: Metrics.controlHeight
        implicitHeight: Metrics.controlHeight
        height: control.height
        opacity: enabled ? 1 : Theme.disabled

        Rectangle {
            anchors.fill: parent
            anchors.margins: Metrics.space2
            radius: Metrics.radiusControl - 3
            color: control.down.pressed ? Theme.track : control.down.hovered ? Theme.hover : "transparent"

            Behavior on color {
                Tint {}
            }
        }

        Icon {
            anchors.centerIn: parent
            name: "minus"
            size: Metrics.iconSmall
            color: control.down.hovered ? Theme.text : Theme.muted
        }
    }

    background: Rectangle {
        implicitWidth: 96
        implicitHeight: Metrics.controlHeight
        radius: Metrics.radiusControl - 1
        opacity: control.enabled ? 1 : Theme.disabled
        color: Theme.field
        border.width: control.activeFocus ? 1.5 : 0
        border.color: Theme.focus
    }
}

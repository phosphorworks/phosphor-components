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

    // Qt calls these two for the actions of a screen reader. Its own step changes the value and sends no
    // `valueModified`. A handler of `Accessible.increaseAction` or `Accessible.decreaseAction` replaces them.
    function accessibleIncreaseAction(): void {
        _step(true);
    }

    function accessibleDecreaseAction(): void {
        _step(false);
    }

    function _step(more: bool): void {
        const old = value;
        // At an end of the range, as for a key: a step there would remove the text that the user typed.
        if (!enabled || !(more ? control.up : control.down).indicator?.enabled)
            return;
        if (more)
            increase();
        else
            decrease();
        if (value !== old)
            valueModified();
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, measure.implicitWidth + unit.implicitWidth + leftPadding + rightPadding + Metrics.space12)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    opacity: Theme.disabledOpacity(control)
    leftPadding: Metrics.controlHeight
    rightPadding: Metrics.controlHeight
    editable: true
    textFromValue: (value, locale) => Metrics.numberText(value, locale, 0)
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
        id: input

        z: 2
        text: control.displayText
        font: control.font
        color: Theme.text
        selectionColor: Theme.tint(Theme.accent, 0.45)
        selectedTextColor: Theme.text
        horizontalAlignment: Qt.AlignHCenter
        verticalAlignment: Qt.AlignVCenter
        rightPadding: unit.visible ? unit.implicitWidth + control._unitGap : 0
        readOnly: !control.editable
        validator: control.validator
        inputMethodHints: control.inputMethodHints
        selectByMouse: true

        T.ContextMenu.onRequested: position => fieldMenu.open(position)

        FieldMenu {
            id: fieldMenu

            editor: input
        }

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

    // At an end of the range, only this button is dim.
    up.indicator: Item {
        id: upButton

        x: control.mirrored ? 0 : control.width - width
        implicitWidth: Metrics.controlHeight
        implicitHeight: Metrics.controlHeight
        height: control.height
        opacity: Theme.disabledOpacity(upButton)

        // Only the drawing becomes smaller. The control tests the pointer against the indicator.
        Item {
            anchors.fill: parent
            scale: control.up.pressed ? Metrics.pressScaleSmall : 1

            Behavior on scale {
                SnapSpring {
                    epsilon: 0.002
                }
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: Metrics.space2
                radius: Metrics.radiusControl - 3
                color: control.up.hovered ? Theme.hover : "transparent"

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
    }

    down.indicator: Item {
        id: downButton

        x: control.mirrored ? control.width - width : 0
        implicitWidth: Metrics.controlHeight
        implicitHeight: Metrics.controlHeight
        height: control.height
        opacity: Theme.disabledOpacity(downButton)

        Item {
            anchors.fill: parent
            scale: control.down.pressed ? Metrics.pressScaleSmall : 1

            Behavior on scale {
                SnapSpring {
                    epsilon: 0.002
                }
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: Metrics.space2
                radius: Metrics.radiusControl - 3
                color: control.down.hovered ? Theme.hover : "transparent"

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
    }

    background: Rectangle {
        implicitWidth: 96
        implicitHeight: Metrics.controlHeight
        radius: Metrics.radiusControl - 1
        color: control.enabled && control.hovered ? Theme.track : Theme.field
        border.width: control.activeFocus ? 1.5 : 0
        border.color: Theme.focus

        Behavior on color {
            Tint {}
        }
    }
}

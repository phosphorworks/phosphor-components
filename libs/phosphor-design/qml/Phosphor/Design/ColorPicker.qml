// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The color picker. ColorButton opens it next to the button, and an app can put it in a panel.
//
// The field selects how strong and how bright the color is, and the bar below it selects the hue.
// With `alpha`, a second bar selects how much of the color is opaque. The field at the bottom has
// the value of the color as text, and the user can type a value. `swatches` are colors to take
// with one press: the spectrum and the status colors of the theme, when the app gives no list.
//
// `color` is the color, and `edited` tells the app each change that the user makes. The user
// changes the field and the bars with the pointer or with the arrow keys. Shift makes a step of
// the keys larger.
//
//   ColorPicker { color: zone.highlight; onEdited: zone.highlight = color }
Item {
    id: root

    property color color: Theme.accent
    property bool alpha: true
    property var swatches: [Theme.spectrum[0], Theme.spectrum[1], Theme.spectrum[2], Theme.spectrum[3], Theme.success, Theme.warning]

    signal edited

    // A color with no saturation has no hue, so the picker keeps the hue itself.
    property real _h: 0
    property real _s: 0
    property real _v: 0
    property real _a: 1
    property bool _own: false
    readonly property real _inner: width - 2 * Metrics.space12
    readonly property string _value: color.a < 1 ? color.toString().toUpperCase() : ("#" + color.toString().slice(-6).toUpperCase())

    function _read() {
        if (color.hsvHue >= 0)
            _h = color.hsvHue;
        _s = color.hsvSaturation;
        _v = color.hsvValue;
        _a = color.a;
    }

    function _apply() {
        _own = true;
        color = Qt.hsva(_h, _s, _v, alpha ? _a : 1);
        _own = false;
        valueField._follow();
        edited();
    }

    function _unit(value: real): real {
        return Math.max(0, Math.min(1, value));
    }

    // Takes a value that the user typed: six digits, or eight digits with the alpha first.
    function _type(text: string): bool {
        const match = /^#?([0-9a-f]{6}|[0-9a-f]{8})$/i.exec(text.trim());
        if (!match || (match[1].length === 8 && !alpha))
            return false;
        color = "#" + match[1];
        edited();
        return true;
    }

    implicitWidth: 264
    implicitHeight: column.height + 2 * Metrics.space12
    onColorChanged: if (!_own)
        _read()
    Component.onCompleted: _read()

    Rectangle {
        anchors.fill: parent
        radius: Metrics.radiusCard
        color: Theme.surface
        border.width: Metrics.lineWidth
        border.color: Theme.line
    }

    // One bar with a handle: the hue, and the alpha.
    component Bar: Item {
        id: bar

        property real value: 0
        property string label
        property alias track: track.data

        signal moved(real value)

        readonly property bool visualFocus: activeFocus && _keyboard
        property bool _keyboard: false
        property bool _pointer: false

        width: root._inner
        height: 20
        activeFocusOnTab: true

        Accessible.role: Accessible.Slider
        Accessible.name: label
        Accessible.description: qsTr("%1%").arg(Math.round(value * 100))

        // Qt calls these two for the actions of a screen reader. Its own step adds 1 to the value.
        function accessibleIncreaseAction(): void {
            if (enabled)
                moved(root._unit(value + 0.01));
        }

        function accessibleDecreaseAction(): void {
            if (enabled)
                moved(root._unit(value - 0.01));
        }

        Keys.onPressed: event => {
            const step = (event.modifiers & Qt.ShiftModifier) ? 0.1 : 0.01;
            if (event.key !== Qt.Key_Left && event.key !== Qt.Key_Right)
                return;
            _keyboard = true;
            moved(root._unit(value + (event.key === Qt.Key_Left ? -step : step)));
            event.accepted = true;
        }
        // An item does not know why it has the focus. A press sets `_pointer` first, so the
        // focus with no press is the focus of the keyboard.
        onActiveFocusChanged: _keyboard = activeFocus && !_pointer

        Rectangle {
            id: track

            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: 12
            radius: height / 2
            color: Theme.field
            border.width: Metrics.lineWidth
            border.color: Theme.line
        }

        Rectangle {
            x: Math.round(bar.value * (bar.width - width))
            anchors.verticalCenter: parent.verticalCenter
            width: 18
            height: 18
            radius: 9
            color: "transparent"
            border.width: 3
            border.color: Theme.text

            Rectangle {
                anchors.fill: parent
                anchors.margins: -Metrics.lineWidth
                radius: width / 2
                color: "transparent"
                border.width: Metrics.lineWidth
                border.color: Theme.desktop
            }

            FocusRing {
                target: bar
                around: parent.radius
            }
        }

        MouseArea {
            anchors.fill: parent
            preventStealing: true
            onPressed: mouse => {
                bar._pointer = true;
                bar._keyboard = false;
                bar.forceActiveFocus();
                bar._pointer = false;
                bar.moved(root._unit((mouse.x - 9) / (bar.width - 18)));
            }
            onPositionChanged: mouse => bar.moved(root._unit((mouse.x - 9) / (bar.width - 18)))
        }
    }

    Column {
        id: column

        x: Metrics.space12
        y: Metrics.space12
        width: root._inner
        spacing: Metrics.space10

        // The field: more color to the right, and brighter to the top.
        Item {
            id: field

            readonly property bool visualFocus: activeFocus && _keyboard
            property bool _keyboard: false
            property bool _pointer: false

            width: parent.width
            height: Math.round(width * 0.6)
            activeFocusOnTab: true

            Accessible.role: Accessible.Slider
            Accessible.name: qsTr("Saturation and brightness")
            Accessible.description: qsTr("%1%, %2%").arg(Math.round(root._s * 100)).arg(Math.round(root._v * 100))

            Keys.onPressed: event => {
                const step = (event.modifiers & Qt.ShiftModifier) ? 0.1 : 0.01;
                if (event.key === Qt.Key_Left)
                    root._s = root._unit(root._s - step);
                else if (event.key === Qt.Key_Right)
                    root._s = root._unit(root._s + step);
                else if (event.key === Qt.Key_Up)
                    root._v = root._unit(root._v + step);
                else if (event.key === Qt.Key_Down)
                    root._v = root._unit(root._v - step);
                else
                    return;
                _keyboard = true;
                root._apply();
                event.accepted = true;
            }
            // An item does not know why it has the focus. A press sets `_pointer` first, so the
            // focus with no press is the focus of the keyboard.
            onActiveFocusChanged: _keyboard = activeFocus && !_pointer

            Rectangle {
                anchors.fill: parent
                radius: Metrics.radiusControl

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0
                        color: "white"
                    }

                    GradientStop {
                        position: 1
                        color: Qt.hsva(root._h, 1, 1, 1)
                    }
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: Metrics.radiusControl
                border.width: Metrics.lineWidth
                border.color: Theme.line

                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: "transparent"
                    }

                    GradientStop {
                        position: 1
                        color: "black"
                    }
                }

                FocusRing {
                    target: field
                    around: parent.radius
                }
            }

            Rectangle {
                x: Math.round(root._s * field.width - width / 2)
                y: Math.round((1 - root._v) * field.height - height / 2)
                width: 18
                height: 18
                radius: 9
                color: Qt.hsva(root._h, root._s, root._v, 1)
                border.width: 3
                border.color: "white"

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -Metrics.lineWidth
                    radius: width / 2
                    color: "transparent"
                    border.width: Metrics.lineWidth
                    border.color: Qt.rgba(0, 0, 0, 0.5)
                }
            }

            MouseArea {
                anchors.fill: parent
                preventStealing: true
                cursorShape: Qt.CrossCursor

                function take(mouse) {
                    root._s = root._unit(mouse.x / field.width);
                    root._v = root._unit(1 - mouse.y / field.height);
                    root._apply();
                }

                onPressed: mouse => {
                    field._pointer = true;
                    field._keyboard = false;
                    field.forceActiveFocus();
                    field._pointer = false;
                    take(mouse);
                }
                onPositionChanged: mouse => take(mouse)
            }
        }

        Bar {
            label: qsTr("Hue")
            value: root._h
            onMoved: value => {
                // The two ends of the bar are the same red. The value 1 is the hue 0 for Qt.
                root._h = Math.min(value, 0.999);
                root._apply();
            }

            track: Rectangle {
                anchors.fill: parent
                radius: height / 2

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0
                        color: "#ff0000"
                    }

                    GradientStop {
                        position: 1 / 6
                        color: "#ffff00"
                    }

                    GradientStop {
                        position: 2 / 6
                        color: "#00ff00"
                    }

                    GradientStop {
                        position: 3 / 6
                        color: "#00ffff"
                    }

                    GradientStop {
                        position: 4 / 6
                        color: "#0000ff"
                    }

                    GradientStop {
                        position: 5 / 6
                        color: "#ff00ff"
                    }

                    GradientStop {
                        position: 1
                        color: "#ff0000"
                    }
                }
            }
        }

        // The alpha. The color goes away into the ground of the bar at the left end.
        Bar {
            visible: root.alpha
            label: qsTr("Opacity")
            value: root._a
            onMoved: value => {
                root._a = value;
                root._apply();
            }

            track: Rectangle {
                anchors.fill: parent
                radius: height / 2

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0
                        color: Qt.hsva(root._h, root._s, root._v, 0)
                    }

                    GradientStop {
                        position: 1
                        color: Qt.hsva(root._h, root._s, root._v, 1)
                    }
                }
            }
        }

        // The color, and its value as text.
        Row {
            width: parent.width
            spacing: Metrics.space8

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: Metrics.controlHeight
                height: Metrics.controlHeight
                radius: Metrics.radiusControl - 1
                color: root.color
                border.width: Metrics.lineWidth
                border.color: Theme.line
            }

            T.TextField {
                id: valueField

                // The text follows the color, but not while the user types.
                readonly property string shown: root._value
                property bool bad: false
                property bool _edited: false

                function _follow() {
                    _edited = false;
                    bad = false;
                    text = shown;
                }

                function _finish() {
                    if (!_edited)
                        return;
                    _edited = false;
                    bad = !root._type(text);
                    if (!bad)
                        _follow();
                }

                width: parent.width - Metrics.controlHeight - parent.spacing
                height: Metrics.controlHeight
                leftPadding: Metrics.padControl
                rightPadding: Metrics.padControl
                verticalAlignment: TextInput.AlignVCenter
                color: Theme.text
                selectionColor: Theme.tint(Theme.accent, 0.4)
                selectedTextColor: Theme.text
                font.family: Metrics.fontMono
                font.pixelSize: Metrics.textLabel
                font.weight: Metrics.weightBody
                selectByMouse: true
                onShownChanged: if (!_edited)
                    _follow()
                Component.onCompleted: _follow()
                // A picker that shows again has no old error mark. It keeps a text that the user did not finish.
                onVisibleChanged: if (visible && !_edited)
                    _follow()
                onTextEdited: {
                    bad = false;
                    _edited = true;
                }
                // With the menu open, the user is not finished. A new text would also drop the selection.
                onEditingFinished: if (!fieldMenu.isOpen())
                    _finish()

                Accessible.name: qsTr("Value of the color")

                T.ContextMenu.onRequested: position => fieldMenu.open(position)

                FieldMenu {
                    id: fieldMenu

                    editor: valueField
                    onClosed: if (!valueField.activeFocus)
                        valueField._finish()
                }

                background: Rectangle {
                    radius: Metrics.radiusControl - 1
                    color: valueField.enabled && valueField.hovered ? Theme.track : Theme.field
                    border.width: valueField.bad || valueField.activeFocus ? Metrics.focusWidth : 0
                    border.color: valueField.bad ? Theme.danger : Theme.focus

                    Behavior on color {
                        Tint {}
                    }
                }
            }
        }

        Row {
            visible: root.swatches.length > 0
            spacing: Math.floor((root._inner - root.swatches.length * 22) / Math.max(1, root.swatches.length - 1))

            Repeater {
                model: root.swatches

                T.AbstractButton {
                    id: swatch

                    Keys.forwardTo: HeldKeys

                    required property color modelData
                    readonly property bool current: Qt.colorEqual(Qt.rgba(modelData.r, modelData.g, modelData.b, 1), Qt.rgba(root.color.r, root.color.g, root.color.b, 1))

                    width: 22
                    height: 22
                    onClicked: {
                        root.color = Qt.rgba(modelData.r, modelData.g, modelData.b, root.alpha ? root._a : 1);
                        valueField._follow();
                        root.edited();
                    }

                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.toString().toUpperCase()

                    // The swatch of the color changes from a circle to a rounded square.
                    background: Rectangle {
                        radius: swatch.current ? Metrics.radiusInner : width / 2
                        color: swatch.modelData
                        border.width: Metrics.lineWidth
                        border.color: Theme.line
                        scale: swatch.down ? Metrics.pressScale : 1

                        Behavior on radius {
                            SnapSpring {}
                        }

                        Rectangle {
                            anchors.fill: parent
                            radius: parent.radius
                            color: swatch.enabled && swatch.hovered ? Theme.hover : "transparent"

                            Behavior on color {
                                Tint {}
                            }
                        }

                        FocusRing {
                            target: swatch
                            around: parent.radius
                        }
                    }
                }
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A keyboard shortcut. The field shows the keys of `sequence`, for example "Meta+Shift+T". A press
// starts the capture, and the next key combination becomes the shortcut. Escape stops the capture.
// Backspace removes the shortcut. `label` is the name of the action, for a screen reader.
//
// An app that must see the keys that a compositor takes (for example a Meta shortcut) sets
// `sequence` from its own capture and uses this field only to show the result.
T.Control {
    id: control

    property string sequence
    property string label
    property bool capturing: false

    signal captured(string sequence)

    readonly property var _keys: sequence === "" ? [] : sequence.split("+")
    readonly property var _names: ({
            [Qt.Key_Space]: "Space",
            [Qt.Key_Tab]: "Tab",
            [Qt.Key_Backtab]: "Tab",
            [Qt.Key_Return]: "Return",
            [Qt.Key_Enter]: "Enter",
            [Qt.Key_Escape]: "Esc",
            [Qt.Key_Backspace]: "Backspace",
            [Qt.Key_Delete]: "Del",
            [Qt.Key_Insert]: "Ins",
            [Qt.Key_Home]: "Home",
            [Qt.Key_End]: "End",
            [Qt.Key_PageUp]: "PgUp",
            [Qt.Key_PageDown]: "PgDown",
            [Qt.Key_Left]: "Left",
            [Qt.Key_Right]: "Right",
            [Qt.Key_Up]: "Up",
            [Qt.Key_Down]: "Down",
            [Qt.Key_Print]: "Print"
        })

    // The name of the key of an event, or "" for a modifier key alone.
    function _keyName(event): string {
        const key = event.key;
        if (_names[key] !== undefined)
            return _names[key];
        if (key >= Qt.Key_F1 && key <= Qt.Key_F35)
            return "F" + (key - Qt.Key_F1 + 1);
        if (key > 0x20 && key < 0x7f)
            return String.fromCharCode(key);
        return "";
    }

    function _take(event) {
        if (!capturing) {
            const starts = event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space;
            if (starts && !event.isAutoRepeat)
                capturing = true;
            // A held Escape that stopped the capture must not also close what the field is in.
            event.accepted = starts || (event.isAutoRepeat && event.key === Qt.Key_Escape);
            return;
        }
        event.accepted = true;
        // The key that started the capture is not the shortcut.
        if (event.isAutoRepeat)
            return;
        const plain = (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier | Qt.ShiftModifier)) === 0;
        if (event.key === Qt.Key_Escape && plain) {
            capturing = false;
            return;
        }
        if ((event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete) && plain) {
            capturing = false;
            sequence = "";
            captured("");
            return;
        }
        const name = _keyName(event);
        if (name === "")
            return;
        const parts = [];
        if (event.modifiers & Qt.MetaModifier)
            parts.push("Meta");
        if (event.modifiers & Qt.ControlModifier)
            parts.push("Ctrl");
        if (event.modifiers & Qt.AltModifier)
            parts.push("Alt");
        if (event.modifiers & Qt.ShiftModifier)
            parts.push("Shift");
        parts.push(name);
        capturing = false;
        sequence = parts.join("+");
        captured(sequence);
    }

    implicitWidth: Math.max(96, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Metrics.controlHeight
    opacity: Theme.disabledOpacity(control)
    leftPadding: Metrics.space6
    rightPadding: Metrics.space6
    activeFocusOnTab: true
    focusPolicy: Qt.StrongFocus

    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.description: capturing ? qsTr("Press the keys of the shortcut") : sequence
    Accessible.onPressAction: capturing = true

    // A shortcut of the window does not take the keys that the field captures.
    Keys.onShortcutOverride: event => event.accepted = capturing
    Keys.onPressed: event => _take(event)
    onActiveFocusChanged: {
        if (!activeFocus)
            capturing = false;
    }

    TapHandler {
        onTapped: {
            control.forceActiveFocus(Qt.MouseFocusReason);
            control.capturing = !control.capturing;
        }
    }

    contentItem: Item {
        implicitWidth: control.capturing || control._keys.length === 0 ? hint.implicitWidth + Metrics.space12 : keys.implicitWidth
        implicitHeight: 22

        Row {
            id: keys

            anchors.centerIn: parent
            visible: !control.capturing && control._keys.length > 0
            spacing: Metrics.space4

            Repeater {
                model: control._keys

                Keycap {
                    required property string modelData

                    text: modelData
                }
            }
        }

        Text {
            id: hint

            anchors.centerIn: parent
            visible: !keys.visible
            text: control.capturing ? qsTr("Press keys") : qsTr("None")
            color: control.capturing ? Theme.text : Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightBody
        }
    }

    background: Rectangle {
        radius: Metrics.radiusControl - 1
        // A click can start a capture, so the capture shows in the roles of a selection: the
        // selected fill and an edge in the text color. Only the ring shows keyboard focus, and it
        // stays outside the field while the field captures.
        color: control.capturing ? Theme.selected : control.enabled && control.hovered ? Theme.track : Theme.field
        border.width: control.capturing ? 1.5 : 0
        border.color: Theme.text

        Behavior on color {
            Tint {}
        }

        FocusRing {
            target: control
            around: parent.radius
        }
    }
}

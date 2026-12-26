// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A choice from a small number of options. All options are visible.
//
//   Segmented {
//       options: [{ value: "tile", text: "Tile" }, { value: "scroll", text: "Scroll" }]
//       value: "tile"
//       onPicked: value => settings.mode = value
//   }
//
// It is a Control, so `visualFocus` follows the reason of the focus.
T.Control {
    id: root

    property var options: []
    property var value
    property string label // what the choice is, for a screen reader

    readonly property var _current: (options ?? []).find(option => option.value === value)

    signal picked(var value)

    function _step(by: int) {
        const all = options ?? [];
        const at = all.findIndex(option => option.value === value);
        // With nothing on, Right goes to the first option, and Left goes to the last one.
        const from = at < 0 && by < 0 ? 0 : at;
        const next = all[(from + by + all.length) % all.length];
        if (next) {
            value = next.value;
            picked(next.value);
        }
    }

    implicitWidth: row.implicitWidth + 6
    implicitHeight: Metrics.controlHeight
    activeFocusOnTab: true

    Accessible.role: Accessible.RadioButton
    Accessible.name: label
    // The options are no Tab stops, so the control tells which one is on.
    Accessible.description: _current?.text ?? ""
    Accessible.checked: _current !== undefined

    // With a value that no option has, nothing is on.
    onValueChanged: if (!(options ?? []).some(option => option.value === value))
        row.current = null

    Keys.onLeftPressed: {
        focusReason = Qt.TabFocusReason;
        _step(-1);
    }
    Keys.onRightPressed: {
        focusReason = Qt.TabFocusReason;
        _step(1);
    }

    Rectangle {
        anchors.fill: parent
        radius: Metrics.radiusControl
        color: Theme.track

        FocusRing {
            target: root
        }
    }

    StretchIndicator {
        anchors.fill: parent
        inset: 3
        target: row.current
    }

    Row {
        id: row

        property Item current: null

        x: 3
        y: 3
        height: parent.height - 6

        Repeater {
            model: root.options

            delegate: Item {
                id: option

                required property var modelData
                readonly property bool on: modelData.value === root.value
                // The option that is on has the accent already.
                readonly property bool lit: enabled && hover.hovered && !on

                width: text.implicitWidth + 2 * Metrics.padControl
                height: row.height
                onOnChanged: if (on)
                    row.current = option
                Component.onCompleted: if (on)
                    row.current = option

                Rectangle {
                    anchors.fill: parent
                    radius: Metrics.radiusInner + 1
                    color: option.lit ? Theme.hover : "transparent"

                    Behavior on color {
                        Tint {}
                    }
                }

                Text {
                    id: text

                    anchors.centerIn: parent
                    text: option.modelData.text
                    textFormat: Text.PlainText
                    color: option.on ? Theme.ink : option.lit ? Theme.text : Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textLabel
                    font.weight: Metrics.weightStrong

                    Behavior on color {
                        Tint {}
                    }
                }

                HoverHandler {
                    id: hover
                }

                TapHandler {
                    onTapped: {
                        root.focusReason = Qt.MouseFocusReason;
                        root.value = option.modelData.value;
                        root.picked(option.modelData.value);
                    }
                }
            }
        }
    }
}

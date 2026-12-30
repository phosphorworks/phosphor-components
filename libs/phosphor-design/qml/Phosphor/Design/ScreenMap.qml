// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The monitors of the user, each in its real position, and the user selects one. The map makes
// the monitors as large as its own size permits.
//
// Each item of `screens` has `name` and its geometry in `x`, `y`, `width` and `height`. The unit
// of the geometry is free, because the map uses only the ratios. An optional `id` gives a stable
// key for `current` and `picked`, while `name` stays the label. When `id` is absent or empty,
// `name` is the key. `caption` is a short text at the right, for example the mode of the screen.
// `windows` is a list for `LayoutPreview` that shows what is on the screen. When the host binds
// `current` and updates it from `onPicked`, set `autoSelect` to `false`.
//
//   ScreenMap {
//       current: "DP-1"
//       screens: [{ name: "DP-1", x: 0, y: 0, width: 2560, height: 1440 },
//                 { name: "DP-2", x: 2560, y: 180, width: 1920, height: 1080 }]
//   }
Item {
    id: root

    property var screens: []
    property string current
    property string label
    property bool autoSelect: true

    signal picked(string name)

    readonly property rect _bounds: {
        if (screens.length === 0)
            return Qt.rect(0, 0, 1, 1);

        let left = Infinity;
        let top = Infinity;
        let right = -Infinity;
        let bottom = -Infinity;
        for (const screen of screens) {
            left = Math.min(left, screen.x);
            top = Math.min(top, screen.y);
            right = Math.max(right, screen.x + screen.width);
            bottom = Math.max(bottom, screen.y + screen.height);
        }
        return Qt.rect(left, top, Math.max(1, right - left), Math.max(1, bottom - top));
    }
    readonly property real _scale: Math.min(width / _bounds.width, height / _bounds.height)
    readonly property real _left: (width - _bounds.width * _scale) / 2
    readonly property real _top: (height - _bounds.height * _scale) / 2

    implicitWidth: 480
    implicitHeight: 200

    Accessible.role: Accessible.List
    Accessible.name: label

    Repeater {
        model: root.screens

        T.AbstractButton {
            id: screen

            Keys.forwardTo: HeldKeys

            required property var modelData
            readonly property string key: (modelData.id !== undefined && modelData.id !== null && String(modelData.id).length > 0) ? String(modelData.id) : String(modelData.name ?? "")
            readonly property bool on: key !== "" && key === root.current
            readonly property bool small: width < 90 || height < 60

            x: root._left + (modelData.x - root._bounds.x) * root._scale + Metrics.space2
            y: root._top + (modelData.y - root._bounds.y) * root._scale + Metrics.space2
            width: modelData.width * root._scale - 2 * Metrics.space2
            height: modelData.height * root._scale - 2 * Metrics.space2
            hoverEnabled: true
            // AbstractButton syncs Accessible.checked from checked. Keeping checkable false prevents clicks from toggling it.
            checked: on
            onClicked: {
                if (root.autoSelect)
                    root.current = screen.key;
                root.picked(screen.key);
            }

            Accessible.role: Accessible.RadioButton
            Accessible.name: (modelData.name ?? "") !== "" ? String(modelData.name) : key
            Accessible.description: on ? qsTr("Selected") : ""

            background: Rectangle {
                radius: Metrics.radiusControl
                color: screen.on ? Theme.tint(Theme.accent, 0.16) : screen.enabled && screen.hovered ? Theme.track : Theme.field
                border.width: screen.on ? Metrics.focusWidth : Metrics.lineWidth
                border.color: screen.on ? Theme.accent : Theme.line

                Behavior on color {
                    Tint {}
                }

                FocusRing {
                    target: screen
                    around: parent.radius
                }
            }

            contentItem: Item {
                LayoutPreview {
                    anchors.fill: parent
                    anchors.margins: Metrics.space8
                    anchors.bottomMargin: Metrics.space8 + Metrics.lineLabel + Metrics.space4
                    visible: !screen.small && (screen.modelData.windows ?? []).length > 0
                    windowColor: Theme.surface
                    windows: screen.modelData.windows ?? []
                }

                Text {
                    x: Metrics.space8
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: Metrics.space6
                    width: parent.width - 2 * Metrics.space8 - (caption.visible ? caption.width + Metrics.space8 : 0)
                    elide: Text.ElideRight
                    text: screen.modelData.name ?? ""
                    textFormat: Text.PlainText
                    color: screen.on ? Theme.text : Theme.muted
                    font.family: Metrics.fontMono
                    font.pixelSize: Metrics.textCaption
                    font.weight: Metrics.weightBody
                }

                Text {
                    id: caption

                    anchors.right: parent.right
                    anchors.rightMargin: Metrics.space8
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: Metrics.space6
                    visible: !screen.small && text !== ""
                    text: screen.modelData.caption ?? ""
                    textFormat: Text.PlainText
                    color: Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textCaption
                    font.weight: Metrics.weightBody
                }
            }
        }
    }
}

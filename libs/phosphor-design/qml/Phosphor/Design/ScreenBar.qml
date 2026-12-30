// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A screen selector bar for settings that have per-screen overrides. It shows "All screens" plus
// each entry in `screens`, unless `onlyScreen` is true. Each entry of `screens` is a string or an
// object with `id` and `label` (or `name` / `text`).
//
// When a specific screen is selected and `currentScreenModified` is true, a reset button appears
// beside the selector and emits `resetScreenRequested` with that screen's id.
//
//   ScreenBar {
//       screens: ["DP-1", "HDMI-A-1"]
//       currentScreen: controller.screenId
//       currentScreenModified: controller.screenModified
//       onScreenPicked: screenId => controller.screenId = screenId
//       onResetScreenRequested: screenId => controller.resetScreen(screenId)
//   }
Row {
    id: root

    property var screens: []
    property string currentScreen: ""
    property bool onlyScreen: false
    property bool currentScreenModified: false
    property string label: qsTr("Screen")

    signal screenPicked(string screenId)
    signal resetScreenRequested(string screenId)

    readonly property var _screenItems: {
        const list = screens;
        const count = list && typeof list !== "string" && typeof list.length === "number" ? list.length : 0;
        const out = [];
        for (let i = 0; i < count; ++i) {
            const entry = list[i];
            if (typeof entry === "string") {
                out.push({
                    "id": entry,
                    "label": entry
                });
            } else if (entry && typeof entry === "object") {
                const id = String(entry.id ?? entry.name ?? entry.text ?? "");
                const text = String(entry.label ?? entry.text ?? entry.name ?? id);
                out.push({
                    "id": id,
                    "label": text
                });
            }
        }
        return out;
    }

    readonly property var _options: onlyScreen ? _screenItems : [
        {
            "id": "",
            "label": qsTr("All screens")
        }
    ].concat(_screenItems)

    readonly property int _selectedIndex: {
        if (_options.length === 0)
            return -1;
        const idx = _options.findIndex(entry => entry.id === currentScreen);
        return idx >= 0 ? idx : 0;
    }

    readonly property string _currentId: _selectedIndex >= 0 ? _options[_selectedIndex].id : ""
    readonly property string _displayText: _selectedIndex >= 0 ? _options[_selectedIndex].label : (onlyScreen ? qsTr("No screens") : qsTr("All screens"))

    spacing: Metrics.space8

    Accessible.role: Accessible.Grouping
    Accessible.name: root.label

    IconButton {
        id: resetButton

        objectName: "resetScreenButton"
        anchors.verticalCenter: parent.verticalCenter
        visible: root._currentId !== "" && root.currentScreenModified
        iconName: "restart"
        text: qsTr("Reset this screen")
        onClicked: root.resetScreenRequested(root._currentId)
    }

    T.AbstractButton {
        id: picker

        readonly property real _inset: Math.max(0, (Metrics.targetMin - Metrics.controlHeight) / 2)

        function _togglePopup(): void {
            if (root._options.length === 0)
                return;
            if (popup.visible) {
                popup.close();
            } else {
                popup.current = root._selectedIndex;
                popup.open();
            }
        }

        objectName: "screenPickerButton"
        anchors.verticalCenter: parent.verticalCenter
        enabled: root._options.length > 0
        implicitWidth: Math.max(150, pickerLabel.implicitWidth + Metrics.space12 + Metrics.space32)
        implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight)
        topInset: _inset
        bottomInset: _inset
        hoverEnabled: true
        opacity: Theme.disabledOpacity(picker)
        scale: down ? Metrics.pressScale : 1
        onClicked: _togglePopup()
        Keys.onReturnPressed: event => {
            if (!event.isAutoRepeat)
                _togglePopup();
        }
        Keys.onEnterPressed: event => {
            if (!event.isAutoRepeat)
                _togglePopup();
        }
        Keys.onDownPressed: {
            if (!popup.visible && root._options.length > 0) {
                popup.current = root._selectedIndex;
                popup.open();
            }
        }

        Accessible.role: Accessible.ComboBox
        Accessible.name: root.label
        Accessible.description: root._displayText

        Behavior on scale {
            SnapSpring {
                epsilon: 0.002
            }
        }

        contentItem: Item {
            Text {
                id: pickerLabel

                anchors.left: parent.left
                anchors.leftMargin: Metrics.space12
                anchors.right: chevron.left
                anchors.rightMargin: Metrics.space8
                anchors.verticalCenter: parent.verticalCenter
                text: root._displayText
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Theme.text
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightStrong
            }

            Icon {
                id: chevron

                anchors.right: parent.right
                anchors.rightMargin: Metrics.space10
                anchors.verticalCenter: parent.verticalCenter
                name: "chevronDown"
                size: Metrics.iconSmall
                color: Theme.muted
                rotation: popup.visible ? 180 : 0

                Behavior on rotation {
                    FlowSpring {}
                }
            }
        }

        background: Rectangle {
            radius: Metrics.radiusControl - 1
            color: (picker.enabled && picker.hovered) || popup.visible ? Theme.track : Theme.field

            Behavior on color {
                Tint {}
            }

            FocusRing {
                target: picker
                around: parent.radius
            }
        }

        ListPopup {
            id: popup

            objectName: "screenPopup"
            y: picker.height + Metrics.space6
            model: root._options.map((entry, idx) => ({
                        "text": entry.label,
                        "icon": entry.id === "" ? "" : "screen",
                        "checked": idx === root._selectedIndex
                    }))
            onPicked: index => {
                popup.close();
                const chosen = root._options[index];
                if (!chosen)
                    return;
                root.screenPicked(chosen.id);
            }
        }
    }
}

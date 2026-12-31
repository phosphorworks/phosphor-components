// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// One parameter of an effect: a setting row with a lock. A locked parameter keeps its value when
// the user makes the values of an effect random or resets them. Set `lockable` to false for a
// parameter that has no random value, for example an image.
//
//   ParamRow { text: "Width"; Slider { from: 0; to: 48; suffix: "px" } }
SettingRow {
    id: root

    property bool locked: false
    property bool lockable: true
    default property alias field: fieldSlot.data

    signal lockToggled

    Row {
        spacing: Metrics.space8

        Item {
            id: fieldSlot

            anchors.verticalCenter: parent.verticalCenter
            width: childrenRect.width
            height: childrenRect.height
        }

        IconButton {
            id: lock

            anchors.verticalCenter: parent.verticalCenter
            visible: root.lockable
            iconName: "lock"
            color: root.locked ? Theme.accent : Theme.muted
            opacity: (root.locked || (enabled && hovered) || visualFocus ? 1 : 0.45) * Theme.disabledOpacity(lock)
            text: root.locked ? qsTr("Unlock %1").arg(root.text) : qsTr("Lock %1").arg(root.text)
            Accessible.name: root.locked ? qsTr("Unlock %1").arg(root.accessibleName) : qsTr("Lock %1").arg(root.accessibleName)
            onClicked: {
                root.locked = !root.locked;
                root.lockToggled();
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// What a list or a page shows when it has no items. `text` names what is missing. The slot holds
// the one action that adds the first item.
//
//   EmptyState {
//       iconName: "zones"
//       text: "No layouts"
//       Button { text: "New layout" }
//   }
Item {
    id: root

    property string iconName
    property string text
    default property alias action: slot.data

    implicitWidth: Math.max(label.implicitWidth, slot.childrenRect.width) + 2 * Metrics.pageMargin
    implicitHeight: column.implicitHeight + 2 * Metrics.pageMargin

    Accessible.role: Accessible.StaticText
    Accessible.name: text

    Column {
        id: column

        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Metrics.pageMargin, Metrics.readingWidth)
        spacing: Metrics.space12

        Icon {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.iconName !== ""
            name: root.iconName
            size: Metrics.iconLarge
            color: Theme.muted
        }

        Text {
            id: label

            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.text
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textRow
            font.weight: Metrics.weightBody
        }

        Item {
            id: slot

            anchors.horizontalCenter: parent.horizontalCenter
            visible: children.length > 0
            width: childrenRect.width
            height: childrenRect.height
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// An area that takes files. The edge and the icon get the accent color while a file is above the
// area. `text` names what the area takes. The slot holds the button that opens a file dialog, for
// a user who does not drag.
//
//   DropZone {
//       text: "Drop a shader pack"
//       onDropped: urls => library.importPacks(urls)
//       Button { text: "Browse" }
//   }
Rectangle {
    id: root

    property string text
    property string iconName: "download"
    default property alias action: slot.data

    signal dropped(var urls)

    readonly property bool _over: area.containsDrag

    implicitWidth: Metrics.pageWidth
    implicitHeight: column.implicitHeight + 2 * Metrics.space24
    radius: Metrics.radiusCard
    color: _over ? Theme.tint(Theme.accent, 0.14) : Theme.card
    border.width: _over ? 1.5 : Metrics.lineWidth
    border.color: _over ? Theme.accent : Theme.line

    Accessible.role: Accessible.Grouping
    Accessible.name: text

    Behavior on color {
        Tint {}
    }

    DropArea {
        id: area

        anchors.fill: parent
        onDropped: drop => {
            if (!drop.hasUrls)
                return;
            root.dropped(drop.urls);
            drop.accept();
        }
    }

    Column {
        id: column

        anchors.centerIn: parent
        spacing: Metrics.space12

        Icon {
            anchors.horizontalCenter: parent.horizontalCenter
            name: root.iconName
            size: Metrics.iconLarge
            color: root._over ? Theme.accent : Theme.muted
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.text
            textFormat: Text.PlainText
            color: root._over ? Theme.text : Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textBody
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

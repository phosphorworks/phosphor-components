// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The on-screen display: the answer to a key, for a short time. It takes no input.
//
// The row has an icon, a name and a value. Put the value in `trailing`: a meter, a chip or the
// keys of a shortcut. `leading` holds a small picture in the place of the icon. Put a large
// picture above the row as the content, for example the preview of a layout. An answer that a
// picture gives needs no sentence.
//
//   Osd { iconName: "tiling"; text: "Master"; trailing: Chip { text: "60 %" } }
//
//   Osd {
//       text: "Columns"
//       LayoutPreview { width: 220; height: 124; windows: zones }
//   }
//
// Set `edge` to false when a surface pack draws the corners, the border and the glow of the
// display. The display is then a rectangle with no radius and no line.
//
// `kind` is "error" for an action that the app did not do. The icon then has the danger color and
// `text` is a message: one sentence that tells what is true. Do not set "error" for an action that
// worked.
Rectangle {
    id: root

    property string iconName
    property string text
    property string kind
    property bool edge: true
    property alias leading: leadingSlot.data
    property alias trailing: trailingSlot.data
    default property alias picture: pictureSlot.data

    readonly property bool _hasPicture: pictureSlot.children.length > 0
    readonly property real _pad: _hasPicture ? Metrics.pad : Metrics.padCard

    implicitWidth: Math.max(_hasPicture ? pictureSlot.childrenRect.width + 2 * Metrics.pad : 0, row.implicitWidth + 2 * _pad)
    implicitHeight: (_hasPicture ? pictureSlot.childrenRect.height + Metrics.pad + Metrics.space10 : 0) + row.height + (_hasPicture ? Metrics.space10 : 0)
    radius: !edge ? 0 : _hasPicture ? Metrics.radiusSurface : height / 2
    color: Theme.shellSurface
    border.width: edge ? Metrics.lineWidth : 0
    border.color: Theme.line

    Accessible.role: kind === "error" ? Accessible.AlertMessage : Accessible.Notification
    Accessible.name: text

    Item {
        id: pictureSlot

        x: (parent.width - childrenRect.width) / 2
        y: Metrics.pad
        width: childrenRect.width
        height: childrenRect.height
    }

    // The row. An empty slot has no width, and it then takes no space between the parts.
    Item {
        id: row

        readonly property real gap: Metrics.iconGap

        x: root._hasPicture ? (parent.width - width) / 2 : root._pad
        y: root._hasPicture ? pictureSlot.y + pictureSlot.height + Metrics.space10 : 0
        implicitWidth: trailingSlot.x + trailingSlot.width
        width: implicitWidth
        height: root._hasPicture ? Metrics.lineRow : Metrics.barHeight

        Item {
            id: leadingSlot

            anchors.verticalCenter: parent.verticalCenter
            width: childrenRect.width
            height: childrenRect.height
        }

        Icon {
            id: glyph

            x: leadingSlot.width > 0 ? leadingSlot.width + row.gap : 0
            anchors.verticalCenter: parent.verticalCenter
            visible: root.iconName !== ""
            name: root.iconName
            size: Metrics.iconSize
            color: root.kind === "error" ? Theme.danger : Theme.muted
        }

        Text {
            id: label

            readonly property real start: glyph.visible ? glyph.x + glyph.width : leadingSlot.width

            x: start > 0 ? start + row.gap : 0
            anchors.verticalCenter: parent.verticalCenter
            width: text !== "" ? implicitWidth : 0
            text: root.text
            textFormat: Text.PlainText
            color: Theme.text
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textRow
            font.weight: Metrics.weightStrong
        }

        Item {
            id: trailingSlot

            readonly property real start: label.width > 0 ? label.x + label.width : label.start

            x: start > 0 && width > 0 ? start + row.gap : start
            anchors.verticalCenter: parent.verticalCenter
            width: childrenRect.width
            height: childrenRect.height
        }
    }
}

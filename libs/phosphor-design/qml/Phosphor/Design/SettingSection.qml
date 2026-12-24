// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A part of a page that has a name: a heading, then its groups. The heading has the same left edge
// as the cards. `trailing` holds a control at the right of the heading, for example the switch
// that turns the section on. Set `active` to false and the groups show that they have no effect.
//
// `source` is the name of the app that adds the section, when the page belongs to a different app.
// The heading then shows "From" and that name, so the user knows which app has the setting.
//
//   SettingSection {
//       text: "Gaps"
//       SettingGroup {
//           SettingRow { text: "Between windows"; SpinBox { value: 8; suffix: "px" } }
//       }
//   }
Column {
    id: root

    property string text
    property bool active: true
    property string source
    property alias trailing: trailingSlot.data
    default property alias groups: body.data

    width: parent ? parent.width : implicitWidth
    spacing: Metrics.space8

    Accessible.role: Accessible.Grouping
    Accessible.name: text

    Item {
        width: parent.width
        implicitWidth: heading.implicitWidth + origin.width + trailingSlot.width + 2 * Metrics.space16 + Metrics.padCard
        implicitHeight: Math.max(Metrics.lineHeading, trailingSlot.height)

        Text {
            id: heading

            anchors.left: parent.left
            anchors.right: origin.visible ? origin.left : trailingSlot.left
            anchors.rightMargin: Metrics.space16
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.text
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textHeading
            font.weight: Metrics.weightStrong

            Accessible.role: Accessible.Heading
            Accessible.name: text
        }

        Text {
            id: origin

            anchors.right: trailingSlot.left
            anchors.rightMargin: trailingSlot.width > 0 ? Metrics.space16 : 0
            anchors.verticalCenter: parent.verticalCenter
            width: root.source !== "" ? implicitWidth : 0
            visible: root.source !== ""
            text: qsTr("From %1").arg(root.source)
            textFormat: Text.PlainText
            color: Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightBody
        }

        Item {
            id: trailingSlot

            // The control has the same right edge as the controls of the cards below it.
            anchors.right: parent.right
            anchors.rightMargin: Metrics.padCard
            anchors.verticalCenter: parent.verticalCenter
            width: childrenRect.width
            height: childrenRect.height
        }
    }

    Column {
        id: body

        // See Theme.disabledOpacity().
        readonly property bool dimsContent: !root.active

        width: parent.width
        spacing: Metrics.gapLoose
        enabled: root.active
        opacity: root.active ? 1 : Theme.disabledOpacity(body)

        Behavior on opacity {
            Fade {}
        }
    }
}

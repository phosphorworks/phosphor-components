// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// One tab of a window whose tabs are documents or sessions, as in a terminal. The tab has the
// state of its task, a chip and its name. The button that closes it shows on the current tab and
// below the pointer. TabStrip puts the tabs in a row.
//
// `status` and `value` are the state of StatusMark. `chip` names where the session runs, for
// example a host, and `chipTone` is the tone of Chip. The current tab has the plate of a selected
// item. A tab that is not current has muted text.
//
// `locked` shows the lock: a tab that stays on its document, so that a different document opens
// in a new tab. A tab with `closable` false has no button that closes it. `dim` is a tab of a
// panel that does not have the keyboard. Its text is muted, also on the current tab.
//
//   WindowTab { text: "build"; status: "working"; current: true; onCloseRequested: tabs.close(0) }
T.AbstractButton {
    id: root

    Keys.forwardTo: HeldKeys

    property bool current: false
    property string status
    property real value: -1
    property string chip
    property string chipTone: "neutral"
    property bool closable: true
    property bool locked: false
    property bool dim: false

    signal closeRequested

    implicitWidth: 168
    implicitHeight: Metrics.controlHeight
    leftPadding: Metrics.space10
    rightPadding: Metrics.space4
    hoverEnabled: true

    Accessible.role: Accessible.PageTab
    Accessible.name: text
    Accessible.selected: current
    Accessible.description: locked ? qsTr("Locked") : ""

    background: Rectangle {
        radius: Metrics.radiusControl
        color: root.current ? Theme.selected : root.enabled && root.hovered ? Theme.hover : "transparent"

        Behavior on color {
            Tint {}
        }

        FocusRing {
            target: root
        }
    }

    contentItem: Item {
        Row {
            id: lead

            anchors.verticalCenter: parent.verticalCenter
            spacing: Metrics.space6

            Icon {
                objectName: "lock"
                anchors.verticalCenter: parent.verticalCenter
                visible: root.locked
                name: "lock"
                size: 12
                color: Theme.muted
            }

            StatusMark {
                anchors.verticalCenter: parent.verticalCenter
                visible: root.status !== ""
                status: root.status
                value: root.value
            }

            Chip {
                anchors.verticalCenter: parent.verticalCenter
                visible: root.chip !== ""
                text: root.chip
                tone: root.chipTone
                scale: 0.86
                transformOrigin: Item.Left
            }
        }

        Text {
            anchors.left: lead.right
            anchors.leftMargin: lead.width > 0 ? Metrics.space6 : 0
            anchors.right: close.visible ? close.left : parent.right
            anchors.rightMargin: Metrics.space4
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: !root.dim && (root.current || (root.enabled && root.hovered)) ? Theme.text : Theme.muted
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightStrong
            // It can show the title of a window. The ligatures of the font show "--" as one dash.
            font.features: {
                "liga": 0
            }

            Behavior on color {
                Tint {}
            }
        }

        IconButton {
            id: close

            objectName: "close"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: root.closable && (root.current || (root.enabled && root.hovered))
            iconName: "close"
            iconSize: 12
            text: qsTr("Close %1").arg(root.text)
            onClicked: root.closeRequested()
        }
    }
}

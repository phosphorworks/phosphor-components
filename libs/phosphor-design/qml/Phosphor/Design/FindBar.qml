// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The bar that finds text in the content of a window: the history of a terminal, a document, a
// log. It has the field, the number of the current match and of all matches, and the buttons that
// go to the match before and after.
//
// `count` is the number of matches and `index` is the current match, from 1. `busy` shows that
// the search runs. `regex` is on when the text is a regular expression. Set `stale` when the
// content changed after the search: the bar then shows one button that searches again.
//
//   FindBar { count: search.count; index: search.current; onNext: search.next() }
Rectangle {
    id: root

    property alias query: field.text
    property int count: 0
    property int index: 0
    property bool busy: false
    property bool regex: false
    property bool regexVisible: true
    property bool stale: false

    signal next
    signal previous
    signal again
    signal closed

    function takeFocus() {
        field.forceActiveFocus();
    }

    implicitWidth: 460
    implicitHeight: field.height + 2 * Metrics.space6
    radius: Metrics.radiusControl + Metrics.space6
    // The bar is on the content of a window. No blur is behind it, so it is not glass.
    color: Theme.card
    border.width: Metrics.lineWidth
    border.color: Theme.line

    SearchField {
        id: field

        x: Metrics.space6
        y: Metrics.space6
        width: tools.x - x - Metrics.space8
        // Return is a step through the matches, so a held key goes on.
        Keys.onReturnPressed: event => (event.modifiers & Qt.ShiftModifier) ? root.previous() : root.next()
        Keys.onEnterPressed: event => (event.modifiers & Qt.ShiftModifier) ? root.previous() : root.next()
        Keys.onEscapePressed: event => {
            if (!event.isAutoRepeat)
                root.closed();
        }
    }

    Row {
        id: tools

        anchors.right: parent.right
        anchors.rightMargin: Metrics.space6
        anchors.verticalCenter: parent.verticalCenter
        spacing: Metrics.space2

        Spinner {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.busy
        }

        // The current match and the number of matches. No match is the number 0.
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: !root.busy && !root.stale && root.query !== ""
            rightPadding: Metrics.space6
            text: root.count > 0 ? qsTr("%1 of %2").arg(root.index).arg(root.count) : "0"
            color: root.count > 0 ? Theme.muted : Theme.danger
            font.family: Metrics.fontMono
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightBody

            Accessible.name: root.count > 0 ? text : qsTr("No match")
        }

        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.stale
            iconName: "restart"
            color: Theme.warning
            text: qsTr("Search again")
            onClicked: root.again()
        }

        // The sign of a regular expression. It has the accent color when it is on.
        T.AbstractButton {
            id: pattern

            Keys.forwardTo: HeldKeys

            anchors.verticalCenter: parent.verticalCenter
            visible: root.regexVisible
            implicitWidth: Metrics.controlHeight
            implicitHeight: Metrics.controlHeight
            hoverEnabled: true
            onClicked: root.regex = !root.regex

            Accessible.role: Accessible.CheckBox
            Accessible.name: qsTr("Regular expression")
            Accessible.checkable: true
            Accessible.checked: root.regex

            contentItem: Text {
                text: ".*"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: root.regex ? Theme.accent : pattern.enabled && pattern.hovered ? Theme.text : Theme.muted
                font.family: Metrics.fontMono
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightStrongMono
            }

            background: Rectangle {
                radius: Metrics.radiusInner
                color: root.regex ? Theme.selected : pattern.enabled && pattern.hovered ? Theme.hover : "transparent"

                FocusRing {
                    target: pattern
                }
            }
        }

        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            enabled: root.count > 0
            iconName: "chevronLeft"
            text: qsTr("Match before")
            autoRepeat: true
            onClicked: root.previous()
        }

        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            enabled: root.count > 0
            iconName: "chevronRight"
            text: qsTr("Match after")
            autoRepeat: true
            onClicked: root.next()
        }

        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            iconName: "close"
            text: qsTr("Close")
            onClicked: root.closed()
        }
    }
}

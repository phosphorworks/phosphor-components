// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// One task or file transfer: its name, its level, the amount, the speed and the buttons that act
// on it. A queue of tasks has one row for each task. With `card`, the row is a card of its own,
// for example the card of a transfer in the corner of a pane.
//
// `text` is the name of the file or of the task. The icon shows the state, so `text` does not
// repeat it. `iconName` is the icon of the task while it runs or waits.
//
// `status` is "working", "waiting", "blocked", "paused", "done" or "failed". For "working" and
// "paused", `value` from 0 to 1 is the part that is complete. A value below 0 is a task with no
// known size. While it is "working", the row shows a spinner. "waiting" is a task in a queue that
// waits for its turn: its name is muted. "blocked" is a task that waits for the user, for example
// for a file picker: its icon has the warning color.
// `detail` is the line below the name: the amount, what the user must do, or the cause of a
// failure. `rate` is the speed, at the right of that line.
//
// `actionText` adds one button with a name, for example "Show in folder" or "Try again".
// `pausable` adds the button that pauses a task and continues it. The last button stops a task
// that runs or waits (`stopped`), and closes a task that is done or failed (`dismissed`).
//
//   TaskRow {
//       iconName: "download"
//       text: "report.pdf"
//       status: "working"
//       value: 0.42
//       detail: "1.8 of 4.2 MiB"
//       rate: "2.1 MiB/s"
//       onStopped: transfer.cancel()
//   }
Item {
    id: root

    property string iconName: "download"
    property string text
    property string detail
    property string rate
    property string status: "working"
    property real value: -1
    property string actionText
    property bool pausable: false
    property bool card: false

    signal actionClicked
    signal pauseToggled
    signal stopped
    signal dismissed

    readonly property bool _failed: status === "failed"
    readonly property bool _done: status === "done"
    readonly property bool _ended: _failed || _done
    readonly property bool _level: status === "working" || status === "paused"
    readonly property real _pad: card ? Metrics.pad : 0
    readonly property string _state: _failed ? qsTr("Failed") : _done ? qsTr("Done") : status === "waiting" ? qsTr("Waiting") : status === "blocked" ? qsTr("Waiting for you") : status === "paused" ? qsTr("Paused") : value >= 0 ? qsTr("%n percent", "", Math.round(value * 100)) : ""

    implicitWidth: card ? 400 : 360
    implicitHeight: column.implicitHeight + 2 * _pad

    Accessible.role: card ? (_failed ? Accessible.AlertMessage : Accessible.Notification) : Accessible.ListItem
    Accessible.name: [text, _state, detail].filter(part => part !== "").join(". ")

    Rectangle {
        anchors.fill: parent
        visible: root.card
        radius: Metrics.radiusCard
        color: Theme.card
        border.width: Metrics.lineWidth
        border.color: Theme.line
    }

    Column {
        id: column

        x: root._pad
        y: root._pad
        width: parent.width - 2 * root._pad
        spacing: Metrics.space6

        Item {
            width: parent.width
            height: Math.max(Metrics.controlHeight, tools.implicitHeight)

            Icon {
                id: glyph

                objectName: "glyph"

                anchors.verticalCenter: parent.verticalCenter
                name: root._failed ? "error" : root._done ? "check" : root.iconName
                size: Metrics.iconSmall
                color: root._failed ? Theme.danger : root._done ? Theme.success : root.status === "blocked" ? Theme.warning : Theme.muted
            }

            Text {
                objectName: "name"
                anchors.left: glyph.right
                anchors.leftMargin: Metrics.iconGap
                anchors.right: tools.left
                anchors.rightMargin: Metrics.space8
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
                text: root.text
                color: root.status === "waiting" ? Theme.muted : Theme.text
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightStrong
                // It can show the name of a file. The ligatures of the font show "--" as one dash.
                font.features: {
                    "liga": 0
                }
            }

            Row {
                id: tools

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.space2

                PushButton {
                    objectName: "action"
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.actionText !== ""
                    flat: true
                    text: root.actionText
                    onClicked: root.actionClicked()
                }

                IconButton {
                    objectName: "pause"
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.pausable && root._level
                    iconName: root.status === "paused" ? "play" : "pause"
                    text: root.status === "paused" ? qsTr("Continue %1").arg(root.text) : qsTr("Pause %1").arg(root.text)
                    onClicked: root.pauseToggled()
                }

                IconButton {
                    objectName: "close"
                    anchors.verticalCenter: parent.verticalCenter
                    iconName: "close"
                    text: root._ended ? qsTr("Close %1").arg(root.text) : qsTr("Stop %1").arg(root.text)
                    onClicked: {
                        if (root._ended)
                            root.dismissed();
                        else
                            root.stopped();
                    }
                }
            }
        }

        // The level, the amount and the speed. For a failure, the cause.
        Item {
            width: parent.width
            height: Math.max(Metrics.space16, line.contentHeight)
            visible: root.detail !== "" || root._level

            Meter {
                id: level

                objectName: "level"

                anchors.verticalCenter: parent.verticalCenter
                width: 110
                visible: root._level && root.value >= 0
                value: root.value
                color: root.status === "paused" ? Theme.muted : Theme.accent
            }

            Spinner {
                id: spinner

                objectName: "spinner"

                anchors.verticalCenter: parent.verticalCenter
                visible: root.status === "working" && root.value < 0
            }

            Text {
                id: line

                anchors.left: level.visible ? level.right : spinner.visible ? spinner.right : parent.left
                anchors.leftMargin: level.visible || spinner.visible ? Metrics.space8 : 0
                anchors.right: speed.visible ? speed.left : parent.right
                anchors.rightMargin: speed.visible && speed.text !== "" ? Metrics.space8 : 0
                anchors.verticalCenter: parent.verticalCenter
                wrapMode: root._level ? Text.NoWrap : Text.Wrap
                elide: root._level ? Text.ElideMiddle : Text.ElideNone
                textFormat: Text.PlainText
                text: root.detail
                color: root._failed ? Theme.danger : Theme.muted
                font.family: root._level ? Metrics.fontMono : Metrics.fontUi
                font.pixelSize: Metrics.textLabel
                font.weight: Metrics.weightBody
            }

            Text {
                id: speed

                objectName: "rate"

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                visible: root._level
                text: root.rate
                textFormat: Text.PlainText
                color: Theme.muted
                font.family: Metrics.fontMono
                font.pixelSize: Metrics.textLabel
                font.weight: Metrics.weightBody
            }
        }
    }
}

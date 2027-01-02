// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A list of paths that the user reads before an answer, for example the files that a program
// writes. Each path has the icon of a file or of a folder. A chip marks a path, for example a
// file that the action replaces. A second line shows where a link in the path leads.
//
// `model` is a list of { path, folder, chip, chipTone, target }. `chipTone` is the tone of Chip.
// The owner gives only the paths that show. `more` is the number of the other paths: the last row
// tells it, and its button asks for all of them (`showAll`). `moreText` names that number, for
// example "10 more files".
//
//   PathList {
//       model: [{ path: "/home/sam/site/index.html", chip: qsTr("Replaces a file"), chipTone: "warning" }]
//       more: 10
//       onShowAll: question.expand()
//   }
Rectangle {
    id: root

    property var model: []
    property int more: 0
    property string moreText: qsTr("%n more", "", more)

    signal showAll

    implicitWidth: 440
    implicitHeight: rows.implicitHeight + 2 * Metrics.space8
    radius: Metrics.radiusControl
    color: Theme.field

    Accessible.role: Accessible.List
    Accessible.name: qsTr("Paths")

    Column {
        id: rows

        x: Metrics.pad
        y: Metrics.space8
        width: parent.width - 2 * Metrics.pad

        Repeater {
            model: root.model

            Column {
                id: entry

                required property var modelData
                readonly property string target: modelData.target ?? ""
                readonly property string chip: modelData.chip ?? ""

                width: parent.width

                Accessible.role: Accessible.ListItem
                Accessible.name: [modelData.path, chip, target !== "" ? qsTr("Leads to %1").arg(target) : ""].filter(part => part !== "").join(". ")

                Item {
                    width: parent.width
                    height: Metrics.controlHeight

                    Icon {
                        id: kind

                        anchors.verticalCenter: parent.verticalCenter
                        name: entry.modelData.folder === true ? "folder" : "file"
                        size: Metrics.iconSmall
                        color: Theme.muted
                    }

                    Text {
                        anchors.left: kind.right
                        anchors.leftMargin: Metrics.iconGap
                        anchors.right: mark.visible ? mark.left : parent.right
                        anchors.rightMargin: mark.visible ? Metrics.space8 : 0
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                        text: entry.modelData.path ?? ""
                        color: Theme.text
                        font.family: Metrics.fontMono
                        font.pixelSize: Metrics.textLabel
                        font.weight: Metrics.weightBody
                        // The user must see the path as it is. The ligatures of the font show "--" as one dash.
                        font.features: {
                            "liga": 0,
                            "calt": 0
                        }
                    }

                    Chip {
                        id: mark

                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        visible: entry.chip !== ""
                        text: entry.chip
                        tone: entry.modelData.chipTone ?? "neutral"
                    }
                }

                // Where a link in the path leads.
                Item {
                    width: parent.width
                    height: Metrics.space20
                    visible: entry.target !== ""

                    Icon {
                        id: arrow

                        x: Metrics.iconSmall + Metrics.iconGap
                        anchors.verticalCenter: parent.verticalCenter
                        name: "arrowRight"
                        size: Metrics.iconSmall
                        color: Theme.muted
                    }

                    Text {
                        anchors.left: arrow.right
                        anchors.leftMargin: Metrics.space6
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                        text: entry.target
                        color: Theme.muted
                        font.family: Metrics.fontMono
                        font.pixelSize: Metrics.textLabel
                        font.weight: Metrics.weightBody
                        // The user must see the path as it is. The ligatures of the font show "--" as one dash.
                        font.features: {
                            "liga": 0,
                            "calt": 0
                        }
                    }
                }
            }
        }

        // The number of the other paths, and the button that shows them.
        Item {
            width: parent.width
            height: Math.max(Metrics.controlHeight, showAllButton.implicitHeight)
            visible: root.more > 0

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.moreText
                textFormat: Text.PlainText
                color: Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textLabel
                font.weight: Metrics.weightBody
            }

            PushButton {
                id: showAllButton

                objectName: "showAll"
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                flat: true
                text: qsTr("Show all")
                onClicked: root.showAll()
            }
        }
    }
}

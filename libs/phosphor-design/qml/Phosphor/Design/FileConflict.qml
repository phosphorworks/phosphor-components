// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The files of a question about a name that is not free, side by side, with the facts that can be
// different. Put it inside a DialogCard.
//
// Each of `files` is { place, size, time, newer }. `place` is the name of the folder of the file.
// `newer` puts a chip on the file that changed last. The caller makes the texts of the size and the
// time.
//
//   DialogCard {
//       title: qsTr("%1 is already in %2").arg(name).arg(folder)
//       acceptText: qsTr("Keep both")
//
//       FileConflict {
//           width: parent.width
//           files: [
//               { place: "Backup", size: "640 B", time: "2026-12-10 08:31" },
//               { place: "Projects", size: "702 B", time: "2026-12-10 09:15", newer: true }
//           ]
//       }
//   }
Row {
    id: root

    property var files: []

    // The cards have one height, also when a text wraps in only one of them.
    readonly property real _factsHeight: {
        let most = 0;
        for (let i = 0; i < cards.count; ++i)
            most = Math.max(most, cards.itemAt(i)?.factsHeight ?? 0);
        return most;
    }

    spacing: Metrics.space8

    Repeater {
        id: cards

        model: root.files

        Rectangle {
            id: card

            required property var modelData
            readonly property real factsHeight: facts.height

            width: (root.width - (root.files.length - 1) * root.spacing) / Math.max(1, root.files.length)
            height: root._factsHeight + 2 * Metrics.space12
            radius: Metrics.radiusCard
            color: Theme.card

            Accessible.role: Accessible.StaticText
            Accessible.name: [modelData.place, modelData.size, modelData.time, modelData.newer === true ? newer.text : ""].filter(part => part).join(", ")

            Column {
                id: facts

                x: Metrics.space12
                y: Metrics.space12
                width: parent.width - 2 * Metrics.space12
                spacing: Metrics.space6

                Item {
                    width: parent.width
                    height: Math.max(Metrics.space20, place.implicitHeight)

                    Text {
                        id: place

                        objectName: "place"

                        anchors.left: parent.left
                        anchors.right: newer.visible ? newer.left : parent.right
                        anchors.rightMargin: newer.visible ? Metrics.space8 : 0
                        anchors.verticalCenter: parent.verticalCenter
                        text: card.modelData.place ?? ""
                        textFormat: Text.PlainText
                        elide: Text.ElideMiddle
                        color: Theme.text
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textBody
                        font.weight: Metrics.weightStrong
                        // It can show the name of a folder. The ligatures of the font show "--" as one dash.
                        font.features: {
                            "liga": 0
                        }
                    }

                    Chip {
                        id: newer

                        objectName: "newer"

                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        visible: card.modelData.newer === true
                        text: qsTr("Newer")
                        tone: "accent"
                    }
                }

                Repeater {
                    model: [card.modelData.size ?? "", card.modelData.time ?? ""]

                    Text {
                        required property string modelData

                        width: facts.width
                        text: modelData
                        textFormat: Text.PlainText
                        // The end of the time is the part that can differ.
                        wrapMode: Text.Wrap
                        color: Theme.muted
                        font.family: Metrics.fontMono
                        font.pixelSize: Metrics.textLabel
                        font.weight: Metrics.weightBody
                    }
                }
            }
        }
    }
}

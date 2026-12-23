// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A tree that the user reads and does not change: the conditions of a rule, or the differences
// between two profiles. Each item of `model` is one row:
//
//   { depth: 0, group: true, text: "All of" }
//   { depth: 1, text: "Application", pairs: [{ caption: "is", value: "steam" }] }
//   { depth: 1, text: "Gap", pairs: [{ caption: "from", value: "8" }, { caption: "to", value: "12" }] }
//
// A row with `group` is the head of the rows below it that have a larger `depth`. A pair is a
// small word and a value. A value with `color` shows the color next to its text. `labelWidth` is
// the width of the names, so that the values are in one column.
Column {
    id: root

    property var model: []
    property real indent: Metrics.space20
    property real labelWidth: 150

    // True when a later row is at this level before the tree goes back above the level.
    function _continues(index, level) {
        for (let i = index + 1; i < model.length; ++i) {
            const depth = model[i].depth ?? 0;
            if (depth < level)
                return false;
            if (depth === level)
                return true;
        }
        return false;
    }

    Accessible.role: Accessible.Tree

    Repeater {
        model: root.model

        Item {
            id: row

            required property int index
            required property var modelData
            readonly property int depth: modelData.depth ?? 0
            readonly property bool group: modelData.group === true

            width: root.width
            height: 30

            Accessible.role: Accessible.TreeItem
            Accessible.name: (modelData.text ?? "") + " " + (modelData.pairs ?? []).map(pair => (pair.caption ?? "") + " " + (pair.value ?? "")).join(" ")

            // The lines of the levels above this row, and the line into this row.
            Repeater {
                model: row.depth

                Rectangle {
                    required property int index
                    readonly property int level: index + 1
                    readonly property bool own: level === row.depth

                    x: index * root.indent + Metrics.space6
                    width: Metrics.lineWidth
                    height: own && !root._continues(row.index, level) ? row.height / 2 : row.height
                    visible: own || root._continues(row.index, level)
                    color: Theme.line
                }
            }

            Rectangle {
                visible: row.depth > 0
                x: (row.depth - 1) * root.indent + Metrics.space6
                y: row.height / 2
                width: root.indent - Metrics.space10
                height: Metrics.lineWidth
                color: Theme.line
            }

            Row {
                x: row.depth * root.indent
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.space8

                Chip {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: row.group
                    text: row.modelData.text ?? ""
                    tone: "accent"
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !row.group
                    width: Math.max(0, root.labelWidth - row.depth * root.indent)
                    elide: Text.ElideMiddle
                    text: row.modelData.text ?? ""
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textBody
                    font.weight: Metrics.weightStrong
                }

                Repeater {
                    model: row.group ? [] : (row.modelData.pairs ?? [])

                    Row {
                        required property var modelData

                        anchors.verticalCenter: parent.verticalCenter
                        spacing: Metrics.space6

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: text !== ""
                            text: parent.modelData.caption ?? ""
                            textFormat: Text.PlainText
                            color: Theme.muted
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textCaption
                            font.weight: Metrics.weightBody
                        }

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: value.width + 2 * Metrics.space8
                            height: 22
                            radius: Metrics.radiusInner
                            color: Theme.field

                            Row {
                                id: value

                                anchors.centerIn: parent
                                spacing: Metrics.space6

                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: parent.parent.parent.modelData.color !== undefined
                                    width: 10
                                    height: 10
                                    radius: 5
                                    color: parent.parent.parent.modelData.color ?? "transparent"
                                }

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: parent.parent.parent.modelData.value ?? ""
                                    textFormat: Text.PlainText
                                    color: Theme.text
                                    font.family: Metrics.fontMono
                                    font.pixelSize: Metrics.textLabel
                                    font.weight: Metrics.weightBody
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

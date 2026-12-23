// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Phosphor.Design as Design

/**
 * Grouped profile differences view built on Phosphor.Design.
 *
 * Accepts a rows array of { section, label, oldValue, newValue, isColor,
 * source } and groups rows by section in insertion order. Renders color
 * swatches safely for #RRGGBB and #AARRGGBB values. Uses Text.PlainText
 * everywhere and emits revertRequested(source) when revertable is true.
 */
Item {
    id: root

    /// Diff entries: [{ section, label, oldValue, newValue, isColor, source }].
    property var rows: []
    /// Shown in an EmptyState when rows is empty.
    property string emptyText: qsTr("No differences", "@info:placeholder")
    /// When true, rows carrying a non-null source show a Revert button.
    property bool revertable: false
    /// Preferred width for the setting label column.
    property real labelWidth: 160

    signal revertRequested(var source)

    function isColorValue(value) {
        return typeof value === "string" && /^#([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/.test(value.trim());
    }

    function _shouldShowSwatch(row, value) {
        if (!isColorValue(value))
            return false;
        return row.isColor === undefined ? true : row.isColor === true;
    }

    /// Rows grouped by section name, preserving first-seen section order.
    readonly property var groupedSections: {
        const list = root.rows || [];
        const bySection = Object.create(null);
        const order = [];
        for (let i = 0; i < list.length; ++i) {
            const row = list[i];
            if (!row)
                continue;
            const sec = row.section !== undefined && row.section !== null ? String(row.section) : "";
            if (bySection[sec] === undefined) {
                bySection[sec] = {
                    "section": sec,
                    "items": []
                };
                order.push(sec);
            }
            bySection[sec].items.push(row);
        }
        const out = [];
        for (let j = 0; j < order.length; ++j)
            out.push(bySection[order[j]]);
        return out;
    }

    implicitWidth: Math.max(400, root.groupedSections.length === 0 ? emptyState.implicitWidth : sectionsColumn.implicitWidth)
    implicitHeight: root.groupedSections.length === 0 ? emptyState.implicitHeight : sectionsColumn.implicitHeight

    Accessible.role: Accessible.Tree

    Design.EmptyState {
        id: emptyState

        objectName: "profileDiffEmptyState"
        anchors.left: parent.left
        anchors.right: parent.right
        visible: root.groupedSections.length === 0
        iconName: "layers"
        text: root.emptyText
    }

    ColumnLayout {
        id: sectionsColumn

        anchors.left: parent.left
        anchors.right: parent.right
        visible: root.groupedSections.length > 0
        spacing: Design.Metrics.gapLoose

        Repeater {
            model: root.groupedSections

            delegate: ColumnLayout {
                id: sectionBlock

                objectName: "profileDiffSection"
                required property var modelData

                Layout.fillWidth: true
                spacing: Design.Metrics.space6

                Design.Chip {
                    visible: sectionBlock.modelData.section !== ""
                    text: sectionBlock.modelData.section
                    tone: "accent"
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: rowsColumn.implicitHeight + Design.Metrics.space4 * 2
                    radius: Design.Metrics.radiusCard
                    color: Design.Theme.card
                    border.width: Design.Metrics.lineWidth
                    border.color: Design.Theme.line

                    Column {
                        id: rowsColumn

                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: Design.Metrics.space4

                        Repeater {
                            model: sectionBlock.modelData.items

                            delegate: Item {
                                id: diffRow

                                objectName: "profileDiffRow"
                                required property var modelData
                                required property int index

                                readonly property string oldText: modelData.oldValue !== undefined && modelData.oldValue !== null ? String(modelData.oldValue) : ""
                                readonly property string newText: modelData.newValue !== undefined && modelData.newValue !== null ? String(modelData.newValue) : ""
                                readonly property bool oldSwatch: root._shouldShowSwatch(modelData, oldText)
                                readonly property bool newSwatch: root._shouldShowSwatch(modelData, newText)
                                readonly property bool canRevert: root.revertable && modelData.source !== undefined && modelData.source !== null

                                width: rowsColumn.width
                                height: Math.max(Design.Metrics.controlHeight + Design.Metrics.space8, rowLayout.implicitHeight + Design.Metrics.space8)

                                Accessible.role: Accessible.TreeItem
                                Accessible.name: (modelData.label || "") + " " + oldText + " " + newText

                                Rectangle {
                                    visible: diffRow.index > 0
                                    anchors.top: parent.top
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.leftMargin: Design.Metrics.padRow
                                    anchors.rightMargin: Design.Metrics.padRow
                                    height: Design.Metrics.lineWidth
                                    color: Design.Theme.line
                                }

                                RowLayout {
                                    id: rowLayout

                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: Design.Metrics.padRow
                                    anchors.rightMargin: Design.Metrics.padRow
                                    spacing: Design.Metrics.space8

                                    Text {
                                        Layout.preferredWidth: root.labelWidth
                                        Layout.minimumWidth: Math.min(root.labelWidth, 80)
                                        Layout.maximumWidth: root.labelWidth
                                        Layout.alignment: Qt.AlignVCenter
                                        text: diffRow.modelData.label !== undefined && diffRow.modelData.label !== null ? String(diffRow.modelData.label) : ""
                                        textFormat: Text.PlainText
                                        elide: Text.ElideMiddle
                                        color: Design.Theme.text
                                        font.family: Design.Metrics.fontUi
                                        font.pixelSize: Design.Metrics.textBody
                                        font.weight: Design.Metrics.weightStrong
                                    }

                                    // Old value pill
                                    Rectangle {
                                        id: oldPill

                                        Layout.alignment: Qt.AlignVCenter
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        Layout.preferredWidth: Math.min(oldPillRow.implicitWidth + Design.Metrics.space6 * 2, 180)
                                        Layout.maximumWidth: Math.min(oldPillRow.implicitWidth + Design.Metrics.space6 * 2, 180)
                                        implicitHeight: 24
                                        radius: Design.Metrics.radiusInner
                                        color: Design.Theme.field
                                        border.width: Design.Metrics.lineWidth
                                        border.color: Design.Theme.line

                                        RowLayout {
                                            id: oldPillRow

                                            anchors.fill: parent
                                            anchors.leftMargin: Design.Metrics.space6
                                            anchors.rightMargin: Design.Metrics.space6
                                            spacing: Design.Metrics.space6

                                            Rectangle {
                                                objectName: "profileDiffOldSwatch"
                                                visible: diffRow.oldSwatch
                                                Layout.alignment: Qt.AlignVCenter
                                                implicitWidth: 12
                                                implicitHeight: 12
                                                radius: 3
                                                color: diffRow.oldSwatch ? diffRow.oldText.trim() : "transparent"
                                                border.width: Design.Metrics.lineWidth
                                                border.color: Design.Theme.line
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                Layout.alignment: Qt.AlignVCenter
                                                text: diffRow.oldText
                                                textFormat: Text.PlainText
                                                elide: Text.ElideRight
                                                color: Design.Theme.muted
                                                font.family: Design.Metrics.fontMono
                                                font.pixelSize: Design.Metrics.textLabel
                                                font.weight: Design.Metrics.weightBody
                                            }
                                        }
                                    }

                                    Design.Icon {
                                        Layout.alignment: Qt.AlignVCenter
                                        name: "arrowRight"
                                        size: Design.Metrics.iconSmall
                                        color: Design.Theme.muted
                                    }

                                    // New value pill
                                    Rectangle {
                                        id: newPill

                                        Layout.alignment: Qt.AlignVCenter
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        Layout.preferredWidth: Math.min(newPillRow.implicitWidth + Design.Metrics.space6 * 2, 180)
                                        Layout.maximumWidth: Math.min(newPillRow.implicitWidth + Design.Metrics.space6 * 2, 180)
                                        implicitHeight: 24
                                        radius: Design.Metrics.radiusInner
                                        color: Design.Theme.field
                                        border.width: Design.Metrics.lineWidth
                                        border.color: Design.Theme.line

                                        RowLayout {
                                            id: newPillRow

                                            anchors.fill: parent
                                            anchors.leftMargin: Design.Metrics.space6
                                            anchors.rightMargin: Design.Metrics.space6
                                            spacing: Design.Metrics.space6

                                            Rectangle {
                                                objectName: "profileDiffNewSwatch"
                                                visible: diffRow.newSwatch
                                                Layout.alignment: Qt.AlignVCenter
                                                implicitWidth: 12
                                                implicitHeight: 12
                                                radius: 3
                                                color: diffRow.newSwatch ? diffRow.newText.trim() : "transparent"
                                                border.width: Design.Metrics.lineWidth
                                                border.color: Design.Theme.line
                                            }

                                            Text {
                                                Layout.fillWidth: true
                                                Layout.alignment: Qt.AlignVCenter
                                                text: diffRow.newText
                                                textFormat: Text.PlainText
                                                elide: Text.ElideRight
                                                color: Design.Theme.text
                                                font.family: Design.Metrics.fontMono
                                                font.pixelSize: Design.Metrics.textLabel
                                                font.weight: Design.Metrics.weightBody
                                            }
                                        }
                                    }

                                    Item {
                                        Layout.fillWidth: true
                                    }

                                    Design.IconButton {
                                        objectName: "profileDiffRevertButton"
                                        visible: diffRow.canRevert
                                        Layout.alignment: Qt.AlignVCenter
                                        iconName: "undo"
                                        text: qsTr("Revert %1", "@action:button").arg(diffRow.modelData.label || "")
                                        onClicked: root.revertRequested(diffRow.modelData.source)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A multi-mode setting row. Each entry of `columns` is { id, label, modified, enabled, ... } and
// `columnDelegate` renders the control for one column, reading `parent.columnData`,
// `parent.modelData`, `parent.index`, `parent.columnId`, `parent.columnLabel` and
// `parent.cellWidth`.
//
// When `columns` has one entry, the row collapses to a standard single-control row with no mode
// caption. For two or three columns, each mode appears in a horizontal column with its caption and
// optional per-column reset button. When crowded (more than three columns, or a narrow width), the
// row degrades to an expandable stacked list of SettingRow items.
//
//   SettingColumnsRow {
//       text: "Gap"
//       columns: [
//           { id: "snap", label: "Snapping", modified: false },
//           { id: "tile", label: "Tiling", modified: true }
//       ]
//       columnDelegate: PushButton { text: parent.columnLabel }
//       onResetColumn: id => controller.reset(id)
//   }
Item {
    id: root

    property string text
    property string description
    property var columns: []
    property var modifiedColumns: ({})
    property Component columnDelegate
    property bool showShortcut: false
    property string shortcut: ""
    property bool wide: false
    property bool expanded: true
    // The line above the row. The first row of a group has none. A row that is the first item of a wrapper cannot see
    // its place in the group, so the wrapper gives it: `lineAbove: wrapper.y > 0`.
    property bool lineAbove: y > 0

    signal resetColumn(string columnId)
    signal shortcutPicked(string sequence)

    readonly property var _columns: {
        const list = columns;
        const count = list && typeof list !== "string" && typeof list.length === "number" ? list.length : 0;
        const out = [];
        for (let i = 0; i < count; ++i) {
            const entry = list[i];
            if (!entry || typeof entry !== "object")
                continue;
            const id = String(entry.id ?? i);
            const label = String(entry.label ?? entry.text ?? id);
            out.push(Object.assign({}, entry, {
                "id": id,
                "label": label,
                "modified": entry.modified === true,
                "enabled": entry.enabled !== false && entry.disabled !== true
            }));
        }
        return out;
    }

    readonly property int _count: _columns.length

    function _isColumnModified(entry: var): bool {
        const overrides = root.modifiedColumns;
        if (!entry)
            return false;
        if (overrides && Object.prototype.hasOwnProperty.call(overrides, entry.id))
            return overrides[entry.id] === true;
        return entry.modified === true;
    }
    readonly property bool _stackedHeader: wide || showShortcut || description !== ""
    readonly property real _minHorizontalWidth: _count * 120 + Math.max(0, _count - 1) * Metrics.space12 + (_stackedHeader ? 0 : 120)
    readonly property bool _collapsed: _count <= 1
    readonly property bool _crowded: _count > 3 || (_count > 1 && width > 0 && width < _minHorizontalWidth)

    width: parent ? parent.width : implicitWidth
    implicitWidth: Metrics.pageWidth
    implicitHeight: bodyLoader.implicitHeight

    Accessible.role: Accessible.Grouping
    Accessible.name: text

    Rectangle {
        width: parent.width
        height: Metrics.lineWidth
        color: Theme.line
        visible: root.lineAbove
    }

    Loader {
        id: bodyLoader

        width: parent.width
        sourceComponent: root._collapsed ? singleMode : root._crowded ? stackedMode : columnsMode
    }

    Component {
        id: singleMode

        Item {
            id: single

            readonly property var entry: root._count === 1 ? root._columns[0] : null
            readonly property bool hasEntry: entry !== null

            objectName: "singleMode"
            width: parent ? parent.width : Metrics.pageWidth
            implicitHeight: Math.max(Metrics.rowHeight, Math.max(titleColumn.implicitHeight, controlsRow.implicitHeight) + 2 * Metrics.space8)

            Column {
                id: titleColumn

                anchors.left: parent.left
                anchors.right: controlsRow.left
                anchors.rightMargin: Metrics.space16
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.space2

                Text {
                    width: parent.width
                    text: root.text
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: root.enabled && (!single.hasEntry || single.entry.enabled) ? Theme.text : Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textBody
                    font.weight: Metrics.weightBody
                }

                Text {
                    width: parent.width
                    visible: root.description !== ""
                    text: root.description
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    color: Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textLabel
                    font.weight: Metrics.weightBody
                }
            }

            Row {
                id: controlsRow

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.space8

                ResetButton {
                    objectName: "resetButton_" + (single.hasEntry ? single.entry.id : "")
                    anchors.verticalCenter: parent.verticalCenter
                    modified: single.hasEntry && root._isColumnModified(single.entry)
                    text: qsTr("Reset %1").arg(root.text)
                    onClicked: if (single.hasEntry)
                        root.resetColumn(single.entry.id)
                }

                Loader {
                    readonly property var columnData: single.entry
                    readonly property var modelData: single.entry
                    readonly property int index: 0
                    readonly property string columnId: single.hasEntry ? single.entry.id : ""
                    readonly property string columnLabel: single.hasEntry ? single.entry.label : ""
                    readonly property real cellWidth: 0

                    anchors.verticalCenter: parent.verticalCenter
                    enabled: single.hasEntry && single.entry.enabled
                    active: single.hasEntry && root.columnDelegate !== null
                    sourceComponent: root.columnDelegate
                }

                ShortcutField {
                    id: singleShortcut

                    objectName: "rowShortcutField"
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.showShortcut
                    label: root.text
                    sequence: root.shortcut
                    onCaptured: seq => {
                        root.shortcutPicked(seq);
                        singleShortcut.sequence = Qt.binding(() => root.shortcut);
                    }
                }
            }
        }
    }

    Component {
        id: columnsMode

        Item {
            id: grid

            readonly property bool stacked: root._stackedHeader
            readonly property real cellWidth: stacked ? Math.max(80, (width - (root._count - 1) * Metrics.space12) / Math.max(1, root._count)) : 120

            objectName: "columnsMode"
            width: parent ? parent.width : Metrics.pageWidth
            implicitHeight: (stacked ? Math.max(headerColumn.implicitHeight, root.showShortcut ? Metrics.controlHeight : 0) + Metrics.space8 : 0) + Math.max(cells.implicitHeight, stacked ? 0 : headerColumn.implicitHeight) + 2 * Metrics.space12

            Column {
                id: headerColumn

                x: 0
                y: grid.stacked ? Metrics.space12 : (parent.height - height) / 2
                width: grid.stacked ? (root.showShortcut ? parent.width - shortcutControl.width - Metrics.space16 : parent.width) : Math.max(0, cells.x - Metrics.space16)
                spacing: Metrics.space2

                Text {
                    width: parent.width
                    text: root.text
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: root.enabled ? Theme.text : Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textBody
                    font.weight: Metrics.weightBody
                }

                Text {
                    width: parent.width
                    visible: root.description !== ""
                    text: root.description
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    color: Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textLabel
                    font.weight: Metrics.weightBody
                }
            }

            ShortcutField {
                id: shortcutControl

                objectName: "rowShortcutField"
                anchors.right: parent.right
                y: Metrics.space8
                visible: root.showShortcut
                label: root.text
                sequence: root.shortcut
                onCaptured: seq => {
                    root.shortcutPicked(seq);
                    shortcutControl.sequence = Qt.binding(() => root.shortcut);
                }
            }

            Row {
                id: cells

                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: Metrics.space12
                spacing: Metrics.space12

                StableRepeater {
                    entries: root._columns
                    keyOf: column => column.id

                    Column {
                        id: cell

                        required property int index
                        required property var modelData
                        property var entry: modelData

                        objectName: "columnCell_" + entry.id
                        width: grid.cellWidth
                        spacing: Metrics.space4
                        enabled: entry.enabled

                        Item {
                            width: parent.width
                            height: caption.implicitHeight
                            // The ring of the button goes past the gap to the control.
                            z: cellReset.visualFocus ? 1 : 0

                            Text {
                                id: caption

                                x: grid.stacked ? 0 : parent.width - width
                                anchors.verticalCenter: parent.verticalCenter
                                width: Math.min(implicitWidth, Math.max(0, parent.width - (cellReset.visible ? cellReset.width + Metrics.space4 : 0)))
                                text: cell.entry.label
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                color: Theme.muted
                                font.family: Metrics.fontUi
                                font.pixelSize: Metrics.textLabel
                                font.weight: Metrics.weightBody
                            }

                            ResetButton {
                                id: cellReset

                                objectName: "resetButton_" + cell.entry.id
                                anchors.verticalCenter: parent.verticalCenter
                                // The button is higher than the caption. It ends where the control starts.
                                height: Math.min(implicitHeight, caption.implicitHeight + 2 * cell.spacing)
                                x: grid.stacked ? caption.width + Metrics.space4 : caption.x - width - Metrics.space4
                                modified: root._isColumnModified(cell.entry)
                                text: qsTr("Reset %1, %2").arg(root.text).arg(cell.entry.label)
                                onClicked: root.resetColumn(cell.entry.id)
                            }
                        }

                        Loader {
                            readonly property var columnData: cell.entry
                            readonly property var modelData: cell.entry
                            readonly property int index: cell.index
                            readonly property string columnId: cell.entry.id
                            readonly property string columnLabel: cell.entry.label
                            readonly property real cellWidth: grid.stacked ? cell.width : 0

                            x: grid.stacked ? 0 : parent.width - width
                            active: root.columnDelegate !== null
                            sourceComponent: root.columnDelegate
                        }
                    }
                }
            }
        }
    }

    Component {
        id: stackedMode

        ExpandRow {
            id: expand

            objectName: "stackedMode"
            width: parent ? parent.width : Metrics.pageWidth
            text: root.text
            enabled: root.enabled
            expanded: root.expanded
            onExpandedChanged: {
                if (root.expanded !== expanded)
                    root.expanded = expanded;
            }

            Binding {
                target: expand
                property: "expanded"
                value: root.expanded
                restoreMode: Binding.RestoreNone
            }

            trailing: ShortcutField {
                id: stackedShortcut

                objectName: "rowShortcutField"
                visible: root.showShortcut
                label: root.text
                sequence: root.shortcut
                onCaptured: seq => {
                    root.shortcutPicked(seq);
                    stackedShortcut.sequence = Qt.binding(() => root.shortcut);
                }
            }

            Text {
                width: parent ? parent.width : 0
                visible: root.description !== ""
                text: root.description
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textLabel
                font.weight: Metrics.weightBody
                bottomPadding: Metrics.space6
            }

            StableRepeater {
                entries: root._columns
                keyOf: column => column.id

                SettingRow {
                    id: subRow

                    required property int index
                    required property var modelData
                    property var entry: modelData

                    objectName: "stackedRow_" + entry.id
                    text: entry.label
                    accessibleName: qsTr("%1, %2").arg(root.text).arg(entry.label)
                    enabled: entry.enabled
                    modified: root._isColumnModified(entry)
                    onReset: root.resetColumn(entry.id)

                    Loader {
                        readonly property var columnData: subRow.entry
                        readonly property var modelData: subRow.entry
                        readonly property int index: subRow.index
                        readonly property string columnId: subRow.entry.id
                        readonly property string columnLabel: subRow.entry.label
                        readonly property real cellWidth: 0

                        active: root.columnDelegate !== null
                        sourceComponent: root.columnDelegate
                    }
                }
            }
        }
    }
}

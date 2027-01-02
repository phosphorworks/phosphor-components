// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design
import Phosphor.Style as Style
import org.phosphor.control as PhosphorControl
import "LoaderHelpers.js" as PhosphorLoaderHelpers
import "SearchAnchorHelpers.js" as SearchAnchors

// Feeds ExtensionSlotModel entries (one per active mode or module) into
// Phosphor.Design.SettingColumnsRow. A failed or unavailable column renders a
// compact fallback chip without hiding or disabling sibling columns.
Item {
    id: root

    required property PhosphorControl.ApplicationController settingsApp
    required property string pageId
    required property string slot
    property string text: ""
    property string description: ""
    property bool showShortcut: false
    property string shortcut: ""
    property bool wide: false
    property bool expanded: true
    // The line above the row, as in `SettingColumnsRow`.
    property bool lineAbove: y > 0
    readonly property int count: slotModel.count
    readonly property int failedCount: {
        let n = 0;
        for (let i = 0; i < _columns.length; ++i) {
            if (_columns[i].failed || _columns[i].domain === null)
                ++n;
        }
        return n;
    }

    signal resetColumn(string columnId)
    signal shortcutPicked(string sequence)

    property var _columns: []
    property var _modifiedColumns: ({})
    property bool _rebuildQueued: false

    function _refreshModifiedColumns(): void {
        const next = {};
        for (let i = 0; i < root._columns.length; ++i) {
            const col = root._columns[i];
            next[col.id] = col.domain !== null && col.domain.dirty === true;
        }
        root._modifiedColumns = next;
    }

    function _flushRebuild(): void {
        root._rebuildQueued = false;
        root._rebuildColumns();
    }

    function _scheduleRebuild(): void {
        if (root._rebuildQueued)
            return;
        root._rebuildQueued = true;
        Qt.callLater(root._flushRebuild);
    }

    function _rebuildColumns(): void {
        const next = [];
        const total = slotModel.rowCount();
        for (let i = 0; i < total; ++i) {
            const idx = slotModel.index(i, 0);
            const extensionId = String(slotModel.data(idx, PhosphorControl.ExtensionSlotModel.ExtensionIdRole) ?? "");
            const moduleName = String(slotModel.data(idx, PhosphorControl.ExtensionSlotModel.ModuleNameRole) ?? "");
            const name = String(slotModel.data(idx, PhosphorControl.ExtensionSlotModel.NameRole) ?? "");
            const modulePageId = String(slotModel.data(idx, PhosphorControl.ExtensionSlotModel.ModulePageIdRole) ?? "");
            const qmlSource = slotModel.data(idx, PhosphorControl.ExtensionSlotModel.QmlSourceRole) ?? "";
            const domain = slotModel.data(idx, PhosphorControl.ExtensionSlotModel.DomainRole) ?? null;
            const failed = slotModel.data(idx, PhosphorControl.ExtensionSlotModel.FailedRole) === true;
            const moduleFailed = slotModel.data(idx, PhosphorControl.ExtensionSlotModel.ModuleFailedRole) === true;
            const disabledAfterCrash = slotModel.data(idx, PhosphorControl.ExtensionSlotModel.DisabledAfterCrashRole) === true;
            const error = String(slotModel.data(idx, PhosphorControl.ExtensionSlotModel.ErrorRole) ?? "");
            next.push({
                "id": extensionId,
                "label": name.length > 0 ? name : (moduleName.length > 0 ? moduleName : extensionId),
                "modified": domain !== null && domain.dirty === true,
                "enabled": true,
                "extensionId": extensionId,
                "moduleName": moduleName,
                "modulePageId": modulePageId,
                "qmlSource": qmlSource,
                "domain": domain,
                "failed": failed,
                "moduleFailed": moduleFailed,
                "disabledAfterCrash": disabledAfterCrash,
                "error": error
            });
        }
        root._columns = next;
        root._refreshModifiedColumns();
    }

    width: parent ? parent.width : Metrics.pageWidth
    implicitWidth: columnsRow.implicitWidth
    implicitHeight: visible ? columnsRow.implicitHeight : 0
    visible: root._columns.length > 0

    Component.onCompleted: root._rebuildColumns()

    PhosphorControl.ExtensionSlotModel {
        id: slotModel

        settingsApp: root.settingsApp
        pageId: root.pageId
        slot: root.slot

        onRowsInserted: root._scheduleRebuild()
        onRowsRemoved: root._scheduleRebuild()
        onRowsMoved: root._scheduleRebuild()
        onDataChanged: root._scheduleRebuild()
        onModelReset: root._scheduleRebuild()
    }

    Repeater {
        model: root._columns

        Item {
            id: domainWatcher

            required property var modelData

            visible: false
            width: 0
            height: 0

            Connections {
                target: domainWatcher.modelData ? domainWatcher.modelData.domain : null

                function onDirtyChanged() {
                    root._refreshModifiedColumns();
                }
            }
        }
    }

    SettingColumnsRow {
        id: columnsRow

        objectName: "columnExtensionRow"
        lineAbove: root.lineAbove
        width: parent.width
        text: root.text
        description: root.description
        columns: root._columns
        modifiedColumns: root._modifiedColumns
        showShortcut: root.showShortcut
        shortcut: root.shortcut
        wide: root.wide
        expanded: root.expanded
        onExpandedChanged: {
            if (root.expanded !== expanded)
                root.expanded = expanded;
        }
        onResetColumn: columnId => root.resetColumn(columnId)
        onShortcutPicked: sequence => root.shortcutPicked(sequence)

        Binding {
            target: columnsRow
            property: "expanded"
            value: root.expanded
            restoreMode: Binding.RestoreNone
        }

        columnDelegate: Item {
            id: cellHost

            readonly property var entry: parent ? parent.columnData : null
            readonly property real targetCellWidth: parent ? parent.cellWidth : 0
            readonly property bool entryFailed: !entry || entry.failed === true || entry.domain === null
            readonly property bool qmlFailed: !entryFailed && cellLoader.status === Loader.Error
            readonly property bool showFallback: entryFailed || qmlFailed
            property Item _anchorRegistry: null
            property string _registeredAnchor: ""
            property bool _boundLoaderWidth: false
            // What the loader shows, so that a change of another column does not load this one again.
            property var _loaded: null

            function _syncCellWidth() {
                if (!cellLoader.item)
                    return;
                if (cellHost.targetCellWidth > 0) {
                    PhosphorLoaderHelpers.bindItemWidthToLoader(cellLoader);
                    cellHost._boundLoaderWidth = true;
                } else if (cellHost._boundLoaderWidth) {
                    cellLoader.item.width = Qt.binding(() => cellLoader.item ? cellLoader.item.implicitWidth : 0);
                    cellHost._boundLoaderWidth = false;
                }
                PhosphorLoaderHelpers.injectIfAssignable(cellLoader.item, "cellWidth", cellHost.targetCellWidth);
            }

            function _registerSearchAnchor() {
                const extId = entry ? String(entry.extensionId ?? "") : "";
                if (cellHost._anchorRegistry !== null || extId.length === 0)
                    return;
                for (let p = cellHost.parent; p; p = p.parent) {
                    if (typeof p.registerSearchAnchor === "function") {
                        p.registerSearchAnchor(extId, cellHost);
                        cellHost._anchorRegistry = p;
                        cellHost._registeredAnchor = extId;
                        return;
                    }
                }
            }

            function _unregisterSearchAnchor() {
                SearchAnchors.unregisterAnchor(cellHost._anchorRegistry, cellHost._registeredAnchor, cellHost);
                cellHost._anchorRegistry = null;
                cellHost._registeredAnchor = "";
            }

            function _loadCell() {
                // The bindings of this item can still have the values of the last entry.
                if (!entry || entry.failed === true || entry.domain === null) {
                    _loaded = null;
                    cellLoader.source = "";
                    return;
                }
                const source = String(entry.qmlSource);
                if (_loaded?.source === source && _loaded.domain === entry.domain && cellLoader.status !== Loader.Error)
                    return;
                _loaded = {
                    "source": source,
                    "domain": entry.domain
                };
                cellLoader.setSource(entry.qmlSource, {
                    "domain": entry.domain
                });
            }

            objectName: entry ? "column-extension:" + entry.extensionId : "column-extension"
            width: targetCellWidth > 0 ? targetCellWidth : implicitWidth
            implicitWidth: showFallback ? fallbackChip.implicitWidth : (cellLoader.item ? cellLoader.item.implicitWidth : 0)
            implicitHeight: showFallback ? fallbackChip.implicitHeight : (cellLoader.item ? cellLoader.item.implicitHeight : 0)

            Component.onCompleted: {
                _loadCell();
                Qt.callLater(_registerSearchAnchor);
            }
            Component.onDestruction: _unregisterSearchAnchor()
            onEntryChanged: _loadCell()
            onTargetCellWidthChanged: _syncCellWidth()

            Loader {
                id: cellLoader

                objectName: cellHost.entry ? "column-extension-section:" + cellHost.entry.extensionId : "column-extension-section"
                width: cellHost.targetCellWidth > 0 ? cellHost.targetCellWidth : implicitWidth
                visible: !cellHost.showFallback && status === Loader.Ready
                onLoaded: {
                    cellHost._boundLoaderWidth = false;
                    cellHost._syncCellWidth();
                    PhosphorLoaderHelpers.injectIfAssignable(cellLoader.item, "settingsApp", root.settingsApp);
                }
            }

            Chip {
                id: fallbackChip

                objectName: cellHost.entry ? "column-extension-error:" + cellHost.entry.extensionId : "column-extension-error"
                visible: cellHost.showFallback
                tone: cellHost.entry && cellHost.entry.disabledAfterCrash ? "warning" : "danger"
                text: cellHost.entry && cellHost.entry.disabledAfterCrash ? qsTr("Stopped") : qsTr("Unavailable")
                hovered: chipHover.hovered

                HoverHandler {
                    id: chipHover
                }

                Style.ToolTip {
                    parent: fallbackChip
                    visible: chipHover.hovered && cellHost.entry !== null && cellHost.entry.error.length > 0
                    text: cellHost.entry ? cellHost.entry.error : ""
                }
            }
        }
    }
}

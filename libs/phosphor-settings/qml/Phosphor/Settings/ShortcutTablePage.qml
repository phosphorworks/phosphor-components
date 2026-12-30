// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design
import org.phosphor.control as PhosphorControl

// PhosphorControl-wired page connecting ShortcutTableModel (directly or via
// ModuleHost.shortcutTable) to Phosphor.Design.ShortcutTable.
SettingsFlickable {
    id: root

    property PhosphorControl.ModuleHost moduleHost: null
    property PhosphorControl.ShortcutTableModel shortcutModel: moduleHost ? moduleHost.shortcutTable : null
    property PhosphorControl.ApplicationController settingsApp: null
    property QtObject controller: null
    property bool allowNew: false
    property alias searchText: table.searchText
    property alias currentSubject: table.currentSubject
    property alias detailDelegate: table.detailDelegate

    signal newShortcutRequested
    signal sequenceEditFailed(int rowIndex, string sequence)
    signal resetFailed(int rowIndex)

    property var _rows: []
    property bool _rebuildQueued: false

    function _flushRebuild(): void {
        root._rebuildQueued = false;
        root._rebuildRows();
    }

    function _scheduleRebuild(): void {
        if (root._rebuildQueued)
            return;
        root._rebuildQueued = true;
        Qt.callLater(root._flushRebuild);
    }

    function _rebuildRows(): void {
        const model = root.shortcutModel;
        if (!model) {
            root._rows = [];
            return;
        }
        const total = model.count;
        const out = [];
        for (let i = 0; i < total; ++i) {
            const entry = model.entryAt(i);
            const meta = entry.metadata && typeof entry.metadata === "object" ? entry.metadata : ({});
            const details = [];
            if (meta.details && typeof meta.details !== "string" && typeof meta.details.length === "number") {
                for (let j = 0; j < meta.details.length; ++j)
                    details.push(meta.details[j]);
            }
            const conflictTargets = entry.conflictTargets;
            if (conflictTargets && typeof conflictTargets !== "string" && conflictTargets.length > 0) {
                details.push({
                    "label": qsTr("Conflicts with"),
                    "value": conflictTargets.join(", ")
                });
            }
            out.push({
                "text": String(entry.label ?? ""),
                "sequence": String(entry.sequence ?? ""),
                "subject": String(entry.subject ?? ""),
                "source": String(entry.source ?? ""),
                "modified": entry.isModified === true,
                "conflict": entry.hasConflict === true,
                "enabled": entry.editable !== false,
                "command": String(meta.command ?? ""),
                "details": details,
                "expandable": meta.expandable === true || String(meta.command ?? "").length > 0 || details.length > 0,
                "expanded": meta.expanded === true,
                "actionId": String(entry.actionId ?? ""),
                "moduleId": String(entry.moduleId ?? ""),
                "defaultSequence": String(entry.defaultSequence ?? ""),
                "metadata": meta
            });
        }
        root._rows = out;
    }

    implicitWidth: Metrics.pageWidth
    implicitHeight: table.implicitHeight + Metrics.space24
    contentWidth: width
    naturalContentHeight: table.implicitHeight + Metrics.space24

    onShortcutModelChanged: root._rebuildRows()
    Component.onCompleted: root._rebuildRows()

    Connections {
        target: root.shortcutModel

        function onCountChanged() {
            root._scheduleRebuild();
        }

        function onConflictsChanged() {
            root._scheduleRebuild();
        }

        function onModelReset() {
            root._scheduleRebuild();
        }

        function onRowsInserted() {
            root._scheduleRebuild();
        }

        function onRowsRemoved() {
            root._scheduleRebuild();
        }

        function onDataChanged() {
            root._scheduleRebuild();
        }
    }

    ShortcutTable {
        id: table

        objectName: "shortcutTableView"
        width: Math.min(root.width, Metrics.pageWidth)
        model: root._rows
        subjects: root.shortcutModel ? root.shortcutModel.subjects : []
        conflictCount: root.shortcutModel ? root.shortcutModel.conflictCount : 0
        conflictSummary: root.shortcutModel ? root.shortcutModel.conflictSummary : ""
        allowNew: root.allowNew
        onSequenceChanged: (rowIndex, sequence) => {
            if (!root.shortcutModel || !root.shortcutModel.setSequence(rowIndex, sequence)) {
                root.sequenceEditFailed(rowIndex, sequence);
                root._rebuildRows();
            }
        }
        onResetRequested: rowIndex => {
            if (!root.shortcutModel || !root.shortcutModel.resetShortcut(rowIndex))
                root.resetFailed(rowIndex);
        }
        onNewShortcutRequested: root.newShortcutRequested()
    }
}

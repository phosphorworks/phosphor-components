// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A filterable, grouped table of keyboard shortcuts. `model` is a list of shortcut objects:
// { text, sequence, subject, source, modified, conflict, enabled, capturing, command, details,
//   expandable, expanded }. `sequenceChanged` and `resetRequested` report the original index of the
// row in `model` so edits remain accurate while filtered.
//
// `subjects` lists the available subject filters (strings or { id, label }). When empty, subjects
// are derived from `model`. When `conflictCount` is positive, an error InlineMessage offers a
// toggle button to filter down to conflicting rows.
//
//   ShortcutTable {
//       model: controller.shortcuts
//       conflictCount: controller.conflictCount
//       conflictSummary: controller.conflictSummary
//       allowNew: controller.supportsCustomShortcuts
//       onSequenceChanged: (row, seq) => controller.setSequence(row, seq)
//       onResetRequested: row => controller.resetShortcut(row)
//       onNewShortcutRequested: controller.openNewShortcut()
//   }
Column {
    id: root

    property var model: []
    property var subjects: []
    property int conflictCount: 0
    property string conflictSummary: ""
    property bool allowNew: false
    property alias searchText: searchField.text
    property string currentSubject: ""
    property Component detailDelegate

    signal sequenceChanged(int rowIndex, string sequence)
    signal resetRequested(int rowIndex)
    signal newShortcutRequested

    property bool _onlyConflicts: false

    onConflictCountChanged: {
        if (conflictCount <= 0)
            _onlyConflicts = false;
    }

    readonly property var _entries: {
        const list = model;
        const count = list && typeof list !== "string" && typeof list.length === "number" ? list.length : 0;
        const out = [];
        let hasExplicitConflict = false;
        const seqCounts = ({});
        for (let i = 0; i < count; ++i) {
            const raw = list[i];
            if (!raw || typeof raw !== "object")
                continue;
            if (raw.conflict !== undefined)
                hasExplicitConflict = true;
            const seq = String(raw.sequence ?? raw.keys ?? "");
            if (seq !== "") {
                const key = seq.toLowerCase();
                seqCounts[key] = (seqCounts[key] ?? 0) + 1;
            }
        }
        for (let i = 0; i < count; ++i) {
            const raw = list[i];
            if (!raw || typeof raw !== "object")
                continue;
            const text = String(raw.text ?? raw.label ?? raw.name ?? "");
            const sequence = String(raw.sequence ?? raw.keys ?? "");
            const subject = String(raw.subject ?? raw.group ?? raw.section ?? "");
            const source = String(raw.source ?? "");
            const command = String(raw.command ?? "");
            const rawDetails = raw.details;
            const detailCount = rawDetails && typeof rawDetails !== "string" && typeof rawDetails.length === "number" ? rawDetails.length : 0;
            const details = [];
            for (let j = 0; j < detailCount; ++j)
                details.push(rawDetails[j]);
            const inferredConflict = !hasExplicitConflict && sequence !== "" && (seqCounts[sequence.toLowerCase()] ?? 0) > 1;
            out.push({
                "rowIndex": i,
                "text": text,
                "sequence": sequence,
                "subject": subject,
                "source": source,
                "modified": raw.modified === true,
                "conflict": raw.conflict === true || inferredConflict,
                "enabled": raw.enabled !== false && raw.disabled !== true,
                "capturing": raw.capturing === true,
                "command": command,
                "details": details,
                "expandable": raw.expandable === true || command !== "" || details.length > 0,
                "expanded": raw.expanded === true,
                "raw": raw
            });
        }
        return out;
    }

    readonly property var _subjectOptions: {
        const out = [
            {
                "id": "",
                "label": qsTr("All subjects")
            }
        ];
        const seen = ({});
        const addSubject = (id, label) => {
            if (id === "" || seen[id])
                return;
            seen[id] = true;
            out.push({
                "id": id,
                "label": label
            });
        };
        const given = subjects;
        const givenCount = given && typeof given !== "string" && typeof given.length === "number" ? given.length : 0;
        if (givenCount > 0) {
            for (let i = 0; i < givenCount; ++i) {
                const entry = given[i];
                if (typeof entry === "string") {
                    if (entry !== "" && entry !== qsTr("All subjects"))
                        addSubject(entry, entry);
                } else if (entry && typeof entry === "object") {
                    const id = String(entry.id ?? entry.label ?? entry.text ?? "");
                    const label = String(entry.label ?? entry.text ?? id);
                    addSubject(id, label);
                }
            }
        } else {
            for (let i = 0; i < _entries.length; ++i) {
                const s = _entries[i].subject;
                if (s !== "")
                    addSubject(s, s);
            }
        }
        return out;
    }

    readonly property int _selectedSubjectIndex: {
        const idx = _subjectOptions.findIndex(entry => entry.id === currentSubject || entry.label === currentSubject);
        return idx >= 0 ? idx : 0;
    }

    readonly property string _activeSubjectId: _subjectOptions[_selectedSubjectIndex]?.id ?? ""
    readonly property string _activeSubjectLabel: _subjectOptions[_selectedSubjectIndex]?.label ?? qsTr("All subjects")
    readonly property string _needle: searchField.text.trim().toLowerCase()
    readonly property bool _filtered: _needle !== "" || _activeSubjectId !== "" || _onlyConflicts

    readonly property var _groups: {
        const groups = [];
        const byKey = ({});
        for (let i = 0; i < _entries.length; ++i) {
            const entry = _entries[i];
            if (_onlyConflicts && !entry.conflict)
                continue;
            if (_activeSubjectId !== "" && entry.subject !== _activeSubjectId && entry.source !== _activeSubjectId)
                continue;
            if (_needle !== "") {
                const haystack = (entry.text + " " + entry.sequence + " " + entry.subject + " " + entry.source + " " + entry.command).toLowerCase();
                if (!haystack.includes(_needle))
                    continue;
            }
            const key = entry.subject + "\u0000" + entry.source;
            let group = byKey[key];
            if (!group) {
                group = {
                    "subject": entry.subject,
                    "source": entry.source,
                    "rows": []
                };
                byKey[key] = group;
                groups.push(group);
            }
            group.rows.push(entry);
        }
        return groups;
    }

    readonly property string _conflictText: conflictSummary !== "" ? conflictSummary : conflictCount === 1 ? qsTr("1 shortcut conflict") : qsTr("%n shortcut conflicts", "", conflictCount)

    width: parent ? parent.width : Metrics.pageWidth
    spacing: Metrics.gapSection

    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Shortcuts")

    Item {
        id: toolbar

        width: parent.width
        implicitHeight: Math.max(searchField.implicitHeight, subjectButton.implicitHeight, newButton.implicitHeight)

        SearchField {
            id: searchField

            objectName: "searchField"
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(240, Math.max(120, toolbar.width - (subjectButton.visible ? subjectButton.implicitWidth + Metrics.gap : 0) - (newButton.visible ? newButton.width + Metrics.gap : 0)))
            placeholderText: qsTr("Search actions or keys")
        }

        T.AbstractButton {
            id: subjectButton

            Keys.forwardTo: HeldKeys

            readonly property real _inset: Math.max(0, (Metrics.targetMin - Metrics.controlHeight) / 2)

            function _toggleSubjectPopup(): void {
                if (subjectPopup.visible) {
                    subjectPopup.close();
                } else {
                    subjectPopup.current = root._selectedSubjectIndex;
                    subjectPopup.open();
                }
            }

            objectName: "subjectButton"
            anchors.left: searchField.right
            anchors.leftMargin: Metrics.gap
            anchors.verticalCenter: parent.verticalCenter
            visible: root._subjectOptions.length > 1
            implicitWidth: Math.max(140, subjectLabel.implicitWidth + Metrics.space12 + Metrics.space32)
            width: toolbar.width > 0 ? Math.min(implicitWidth, Math.max(0, toolbar.width - searchField.width - Metrics.gap - (newButton.visible ? newButton.width + Metrics.gap : 0))) : implicitWidth
            implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight)
            topInset: _inset
            bottomInset: _inset
            hoverEnabled: true
            opacity: Theme.disabledOpacity(subjectButton)
            scale: down ? Metrics.pressScale : 1
            onClicked: _toggleSubjectPopup()
            Keys.onReturnPressed: _toggleSubjectPopup()
            Keys.onEnterPressed: _toggleSubjectPopup()
            Keys.onDownPressed: {
                if (!subjectPopup.visible) {
                    subjectPopup.current = root._selectedSubjectIndex;
                    subjectPopup.open();
                }
            }

            Accessible.role: Accessible.ComboBox
            Accessible.name: qsTr("Subject")
            Accessible.description: root._activeSubjectLabel

            Behavior on scale {
                SnapSpring {
                    epsilon: 0.002
                }
            }

            contentItem: Item {
                Text {
                    id: subjectLabel

                    anchors.left: parent.left
                    anchors.leftMargin: Metrics.space12
                    anchors.right: subjectChevron.left
                    anchors.rightMargin: Metrics.space8
                    anchors.verticalCenter: parent.verticalCenter
                    text: root._activeSubjectLabel
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.text
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textBody
                    font.weight: Metrics.weightStrong
                }

                Icon {
                    id: subjectChevron

                    anchors.right: parent.right
                    anchors.rightMargin: Metrics.space10
                    anchors.verticalCenter: parent.verticalCenter
                    name: "chevronDown"
                    size: Metrics.iconSmall
                    color: Theme.muted
                    rotation: subjectPopup.visible ? 180 : 0

                    Behavior on rotation {
                        FlowSpring {}
                    }
                }
            }

            background: Rectangle {
                radius: Metrics.radiusControl - 1
                color: (subjectButton.enabled && subjectButton.hovered) || subjectPopup.visible ? Theme.track : Theme.field

                Behavior on color {
                    Tint {}
                }

                FocusRing {
                    target: subjectButton
                    around: parent.radius
                }
            }

            ListPopup {
                id: subjectPopup

                objectName: "subjectPopup"
                y: subjectButton.height + Metrics.space6
                model: root._subjectOptions.map((entry, idx) => ({
                            "text": entry.label,
                            "checked": idx === root._selectedSubjectIndex
                        }))
                onPicked: index => {
                    subjectPopup.close();
                    const chosen = root._subjectOptions[index];
                    if (!chosen)
                        return;
                    root.currentSubject = chosen.id;
                }
            }
        }

        PushButton {
            id: newButton

            objectName: "newShortcutButton"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: root.allowNew
            text: qsTr("New shortcut")
            onClicked: root.newShortcutRequested()
        }
    }

    InlineMessage {
        id: conflictBanner

        objectName: "conflictBanner"
        width: parent.width
        visible: root.conflictCount > 0 || root.conflictSummary !== ""
        kind: "error"
        text: root._conflictText

        PushButton {
            id: conflictFilterButton

            objectName: "conflictFilterButton"
            text: root._onlyConflicts ? qsTr("Show all") : qsTr("Show")
            onClicked: root._onlyConflicts = !root._onlyConflicts
        }
    }

    EmptyState {
        id: emptyState

        objectName: "emptyState"
        width: parent.width
        visible: root._groups.length === 0
        iconName: "search"
        text: root._onlyConflicts ? qsTr("No conflicting shortcuts") : root._filtered ? qsTr("No matching shortcuts") : qsTr("No shortcuts")
    }

    StableRepeater {
        entries: root._groups
        keyOf: group => [group.subject, group.source]

        SettingSection {
            id: groupSection

            required property var modelData
            property var entry: modelData

            objectName: "shortcutGroup_" + entry.subject
            width: root.width
            text: entry.subject !== "" ? entry.subject : qsTr("Shortcuts")
            source: entry.source

            SettingGroup {
                width: parent.width

                StableRepeater {
                    entries: groupSection.entry.rows
                    keyOf: row => [row.rowIndex, row.text]

                    Item {
                        id: rowHost

                        required property int index
                        required property var modelData
                        property var entry: modelData

                        objectName: "shortcutRow_" + entry.rowIndex
                        width: parent ? parent.width : Metrics.pageWidth
                        implicitHeight: rowLoader.implicitHeight

                        Rectangle {
                            width: parent.width
                            height: Metrics.lineWidth
                            color: Theme.line
                            visible: rowHost.index > 0
                        }

                        Loader {
                            id: rowLoader

                            readonly property var entry: rowHost.entry
                            readonly property bool expandable: entry.expandable

                            // A row can get its first detail from the keys that the user just set, such as the name of
                            // a conflict. The field of the new row then takes the focus of the old one.
                            function showRow(): void {
                                const held = activeFocus ? Window.activeFocusItem : null;
                                const reason = held?.focusReason ?? Qt.OtherFocusReason;
                                sourceComponent = expandable ? expandableRow : plainRow;
                                if (held)
                                    item.field.forceActiveFocus(reason);
                                else if (focus) // The window is not active, and gives it the focus later.
                                    item.field.focus = true;
                            }

                            width: parent.width
                            onExpandableChanged: showRow()
                            Component.onCompleted: showRow()
                        }
                    }
                }
            }
        }
    }

    Component {
        id: plainRow

        SettingRow {
            id: row

            readonly property var entry: parent.entry
            readonly property Item field: plainShortcutField

            text: entry.text
            enabled: entry.enabled
            modified: entry.modified
            onReset: root.resetRequested(entry.rowIndex)
            // A capture of the user ends the binding of the field.
            onEntryChanged: plainShortcutField.capturing = entry.capturing

            ShortcutField {
                id: plainShortcutField

                objectName: "shortcutField_" + row.entry.rowIndex
                label: row.entry.text
                sequence: row.entry.sequence
                capturing: row.entry.capturing
                onCaptured: seq => {
                    const idx = row.entry.rowIndex;
                    root.sequenceChanged(idx, seq);
                    if (plainShortcutField && row && row.parent)
                        plainShortcutField.sequence = Qt.binding(() => row.entry.sequence);
                }
            }
        }
    }

    Component {
        id: expandableRow

        ExpandRow {
            id: expand

            readonly property var entry: parent.entry
            readonly property Item field: expandShortcutField
            readonly property bool _modelExpanded: entry.expanded

            text: entry.text
            // A press of the user ends the binding, and the row stays as the user left it until the model changes it.
            expanded: _modelExpanded
            on_ModelExpandedChanged: expanded = _modelExpanded
            onEntryChanged: expandShortcutField.capturing = entry.capturing

            trailing: Row {
                spacing: Metrics.space8

                ResetButton {
                    objectName: "resetButton_" + expand.entry.rowIndex
                    anchors.verticalCenter: parent.verticalCenter
                    modified: expand.entry.modified
                    enabled: expand.entry.enabled
                    text: qsTr("Reset %1").arg(expand.entry.text)
                    onClicked: root.resetRequested(expand.entry.rowIndex)
                }

                ShortcutField {
                    id: expandShortcutField

                    objectName: "shortcutField_" + expand.entry.rowIndex
                    anchors.verticalCenter: parent.verticalCenter
                    enabled: expand.entry.enabled
                    label: expand.entry.text
                    sequence: expand.entry.sequence
                    capturing: expand.entry.capturing
                    onCaptured: seq => {
                        const idx = expand.entry.rowIndex;
                        root.sequenceChanged(idx, seq);
                        if (expandShortcutField && expand && expand.parent)
                            expandShortcutField.sequence = Qt.binding(() => expand.entry.sequence);
                    }
                }
            }

            SettingRow {
                id: commandRow

                visible: expand.entry.command !== ""
                text: qsTr("Command")

                Text {
                    width: commandRow.width > 0 ? Math.min(implicitWidth, Math.max(120, commandRow.width * 0.55)) : implicitWidth
                    text: expand.entry.command
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    color: Theme.muted
                    font.family: Metrics.fontMono
                    font.pixelSize: Metrics.textLabel
                    font.weight: Metrics.weightBody
                }
            }

            Repeater {
                model: expand.entry.details

                SettingRow {
                    id: detailRow

                    required property var modelData

                    text: typeof modelData === "string" ? modelData : String(modelData.label ?? modelData.text ?? "")

                    Text {
                        visible: typeof detailRow.modelData === "object" && detailRow.modelData !== null && String(detailRow.modelData.value ?? "") !== ""
                        width: detailRow.width > 0 ? Math.min(implicitWidth, Math.max(120, detailRow.width * 0.55)) : implicitWidth
                        text: typeof detailRow.modelData === "object" && detailRow.modelData !== null ? String(detailRow.modelData.value ?? "") : ""
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: Theme.muted
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textBody
                        font.weight: Metrics.weightBody
                    }
                }
            }

            Loader {
                readonly property var entryData: expand.entry.raw
                readonly property int rowIndex: expand.entry.rowIndex

                width: parent ? parent.width : 0
                active: root.detailDelegate !== null
                visible: active
                sourceComponent: root.detailDelegate
            }
        }
    }
}

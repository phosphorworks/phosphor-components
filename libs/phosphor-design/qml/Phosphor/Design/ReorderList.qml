// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A list in an order that the user sets. Drag a row by its handle. With the keyboard, move the
// focus to a row and press Alt+Up or Alt+Down. `model` is an array of { id, text, icon }. A move
// puts the new order into `model` and sends `moved`. `numbered` shows the position of each row.
// A new `model` can come at any time. The row of an id stays, with its focus and in the hand of the
// pointer. When the row with the focus goes away, the next one gets the focus.
//
//   ReorderList {
//       numbered: true
//       model: [{ id: "rules", text: "Rules" }, { id: "active", text: "Active layout" }]
//       onMoved: (from, to) => settings.movePriority(from, to)
//   }
Item {
    id: root

    property var model: []
    property bool numbered: false

    signal moved(int from, int to)

    readonly property int _rowHeight: Metrics.listRowHeight
    property Item _held: null // the row that the pointer holds
    readonly property int _from: _held ? _held.index : -1 // its position, or -1
    property int _start: -1 // its position at the start of the drag
    property int _to: -1 // the position that it is above
    // The entry of each key. During a change, also the entries that go away, because their rows can still read them.
    property var _entries: new Map()

    // Moves a row and keeps the keyboard focus on it.
    function move(from: int, to: int) {
        if (from === to || from < 0 || to < 0 || from >= model.length || to >= model.length)
            return;
        const next = model.slice();
        next.splice(to, 0, next.splice(from, 1)[0]);
        model = next;
        moved(from, to);
    }

    // Gives each entry a row. A Repeater on the array itself makes all rows again at each change.
    function _sync() {
        const list = Array.from(model);
        // An entry that only moved keeps its key, also when a different one has the same id.
        const known = new Map(Array.from(_entries, ([key, entry]) => [entry, key]));
        const kept = list.map(entry => {
            const key = known.get(entry);
            known.delete(entry);
            return key;
        });
        const taken = new Set(kept);
        const next = new Map();
        list.forEach((entry, index) => {
            let key = kept[index];
            if (key === undefined) {
                key = String(entry.id);
                while (taken.has(key))
                    key += "+";
                taken.add(key);
            }
            next.set(key, entry);
        });
        const keys = Array.from(next.keys());
        const before = Array.from({
            length: entries.count
        }, (_, i) => entries.get(i).key);
        // In a window that is not active, the row has only `focus`, and gets the keyboard back with the window.
        const focused = before.findIndex((_, i) => rows.itemAt(i)?.focus);
        const isActive = focused >= 0 && rows.itemAt(focused).activeFocus;
        const reason = isActive && rows.itemAt(focused).visualFocus ? Qt.TabFocusReason : Qt.OtherFocusReason;
        // A row that goes away ends its drag.
        if (_held && !next.has(_held.key))
            _held = null;
        _entries = new Map([..._entries, ...next]);
        for (let i = entries.count - 1; i >= 0; --i) {
            if (!next.has(entries.get(i).key))
                entries.remove(i);
        }
        keys.forEach((key, index) => {
            let from = index;
            while (from < entries.count && entries.get(from).key !== key)
                ++from;
            if (from === entries.count)
                entries.insert(index, {
                    key: key
                });
            else if (from !== index)
                entries.move(from, index, 1);
        });
        _entries = next;
        if (_held)
            _to = Math.min(_to, keys.length - 1);
        if (focused < 0 || next.has(before[focused]) || keys.length === 0)
            return;
        const after = before.slice(focused).find(key => next.has(key));
        const heir = after === undefined ? Math.min(focused, keys.length - 1) : keys.indexOf(after);
        if (isActive)
            rows.itemAt(heir).forceActiveFocus(reason);
        else
            rows.itemAt(heir).focus = true;
    }

    // The position that a row shows while another row is above the list.
    function _slot(index: int): int {
        if (_from < 0 || index === _from)
            return index;
        if (_from < index && index <= _to)
            return index - 1;
        if (_to <= index && index < _from)
            return index + 1;
        return index;
    }

    implicitWidth: Metrics.pageWidth
    implicitHeight: model.length * _rowHeight

    Accessible.role: Accessible.List

    onModelChanged: _sync()

    Repeater {
        id: rows

        model: ListModel {
            id: entries
        }

        T.Control {
            id: row

            required property int index
            required property string key
            readonly property var modelData: root._entries.get(key) ?? ({})
            readonly property bool held: root._held === row

            width: root.width
            height: root._rowHeight
            // The place of a held row follows the pointer only, and not its place in a list that changes.
            y: (held ? Math.max(0, Math.min(root.model.length - 1, root._start + drag.activeTranslation.y / root._rowHeight)) : root._slot(index)) * root._rowHeight
            z: held ? 1 : 0
            activeFocusOnTab: true
            focusPolicy: Qt.StrongFocus

            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.text ?? ""
            Accessible.description: qsTr("Position %1 of %2").arg(index + 1).arg(root.model.length)

            Keys.onPressed: event => {
                if (!(event.modifiers & Qt.AltModifier) || (event.key !== Qt.Key_Up && event.key !== Qt.Key_Down))
                    return;
                event.accepted = true;
                const to = index + (event.key === Qt.Key_Up ? -1 : 1);
                if (to < 0 || to >= root.model.length)
                    return;
                root.move(index, to);
                row.forceActiveFocus(Qt.TabFocusReason);
            }

            onYChanged: {
                if (held)
                    root._to = Math.max(0, Math.min(root.model.length - 1, Math.round(y / root._rowHeight)));
            }

            Behavior on y {
                enabled: !row.held && root._from >= 0

                FlowSpring {}
            }

            background: Rectangle {
                radius: Metrics.radiusControl
                color: row.held ? Theme.track : row.enabled && row.hovered ? Theme.hover : "transparent"

                Behavior on color {
                    Tint {}
                }

                FocusRing {
                    target: row
                    anchors.margins: 0
                }
            }

            contentItem: Item {
                Icon {
                    id: grip

                    x: Metrics.space6
                    anchors.verticalCenter: parent.verticalCenter
                    name: "grip"
                    size: Metrics.iconSmall
                    color: (row.enabled && row.hovered) || row.held ? Theme.text : Theme.muted
                }

                Text {
                    id: position

                    anchors.left: grip.right
                    anchors.leftMargin: Metrics.space8
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.numbered
                    width: visible ? 18 : 0
                    text: root._slot(row.index) + 1
                    color: Theme.muted
                    font.family: Metrics.fontMono
                    font.pixelSize: Metrics.textLabel
                    font.weight: Metrics.weightBody
                }

                Icon {
                    id: mark

                    anchors.left: position.right
                    anchors.leftMargin: visible ? Metrics.space8 : 0
                    anchors.verticalCenter: parent.verticalCenter
                    visible: (row.modelData.icon ?? "") !== ""
                    width: visible ? size : 0
                    name: row.modelData.icon ?? ""
                    size: Metrics.iconSize
                    color: Theme.muted
                }

                Text {
                    anchors.left: mark.right
                    anchors.leftMargin: Metrics.iconGap
                    anchors.right: parent.right
                    anchors.rightMargin: Metrics.padRow
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.modelData.text ?? ""
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.text
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textRow
                    font.weight: Metrics.weightBody
                }
            }

            DragHandler {
                id: drag

                target: null
                xAxis.enabled: false
                cursorShape: Qt.ClosedHandCursor
                onActiveChanged: {
                    if (active) {
                        root._to = row.index;
                        root._start = row.index;
                        root._held = row;
                        return;
                    }
                    const from = root._from, to = root._to;
                    root._held = null;
                    root._to = -1;
                    root.move(from, to);
                }
            }
        }
    }
}

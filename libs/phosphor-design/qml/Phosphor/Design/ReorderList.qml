// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A list in an order that the user sets. Drag a row by its handle. With the keyboard, move the
// focus to a row and press Alt+Up or Alt+Down. `model` is an array of { id, text, icon }. A move
// puts the new order into `model` and sends `moved`. `numbered` shows the position of each row.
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
    property int _from: -1 // the row that the pointer holds, or -1
    property int _to: -1 // the position that it is above

    // Moves a row and keeps the keyboard focus on it.
    function move(from: int, to: int) {
        if (from === to || from < 0 || to < 0 || from >= model.length || to >= model.length)
            return;
        const next = model.slice();
        next.splice(to, 0, next.splice(from, 1)[0]);
        model = next;
        moved(from, to);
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

    Repeater {
        id: rows

        model: root.model

        T.Control {
            id: row

            required property int index
            required property var modelData
            readonly property bool held: root._from === index

            width: root.width
            height: root._rowHeight
            y: root._slot(index) * root._rowHeight
            z: held ? 1 : 0
            activeFocusOnTab: true
            focusPolicy: Qt.StrongFocus

            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.text
            Accessible.description: qsTr("Position %1 of %2").arg(index + 1).arg(root.model.length)

            Keys.onPressed: event => {
                if (!(event.modifiers & Qt.AltModifier) || (event.key !== Qt.Key_Up && event.key !== Qt.Key_Down))
                    return;
                event.accepted = true;
                const to = index + (event.key === Qt.Key_Up ? -1 : 1);
                if (to < 0 || to >= root.model.length)
                    return;
                root.move(index, to);
                Qt.callLater(() => {
                    const item = rows.itemAt(to);
                    if (item)
                        item.forceActiveFocus(Qt.TabFocusReason);
                });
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
                    text: row.modelData.text
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.text
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textRow
                    font.weight: Metrics.weightBody
                }
            }

            DragHandler {
                target: row
                xAxis.enabled: false
                yAxis.minimum: 0
                yAxis.maximum: (root.model.length - 1) * root._rowHeight
                cursorShape: Qt.ClosedHandCursor
                onActiveChanged: {
                    if (active) {
                        root._to = row.index;
                        root._from = row.index;
                        return;
                    }
                    const from = root._from, to = root._to;
                    root._from = -1;
                    root._to = -1;
                    root.move(from, to);
                }
                onTranslationChanged: {
                    if (active)
                        root._to = Math.max(0, Math.min(root.model.length - 1, Math.round(row.y / root._rowHeight)));
                }
            }
        }
    }
}

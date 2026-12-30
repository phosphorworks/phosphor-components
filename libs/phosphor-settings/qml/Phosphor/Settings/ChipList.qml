// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design

// A set of short words, for example the types of links that open directly. Each word is a chip
// with a remove button. "Add" opens a field for a new word.
//
//   ChipList {
//       label: "Link types to open directly"
//       values: links.schemes
//       problem: text => /^[a-z][a-z0-9+.-]*$/.test(text) ? "" : "Use a type such as https"
//       onEdited: values => links.schemes = values
//   }
//
// The part never changes `values`. It sends `edited` with the new list. Return adds the word, and
// Escape closes the field. `problem` gets a word and gives the reason why it is not valid, or an
// empty text. The part itself refuses a word that the list has.
//
// A line that is wider than `maximumWidth` continues on the next line. In a SettingRow, the list
// takes a part of the row, so the name of the row keeps its room. A chip cuts a word that is wider.
Item {
    id: root

    property string label
    property var values: []
    property string placeholder
    property var problem: text => ""
    property real maximumWidth: (_row?.width ?? Metrics.pageWidth) * 0.6

    signal edited(var values)

    property bool _adding: false
    // The row that has this list, at any depth.
    readonly property SettingRow _row: {
        let item = parent;
        while (item && !(item instanceof SettingRow))
            item = item.parent;
        return item;
    }

    function _add(): void {
        const word = field.text.trim();
        if (word === "") {
            _close();
            return;
        }
        const reason = Array.from(values).includes(word) ? qsTr("%1 is in the list").arg(word) : problem(word);
        field.errorText = reason;
        if (reason !== "")
            return;
        _close();
        edited([...values, word]);
    }

    function _close(): void {
        _adding = false;
        field.clear();
        field.errorText = "";
        addButton.forceActiveFocus(Qt.TabFocusReason);
    }

    implicitWidth: flow.implicitWidth
    implicitHeight: flow.implicitHeight

    Accessible.role: Accessible.List
    Accessible.name: label

    Flow {
        id: flow

        anchors.left: parent.left
        width: root.maximumWidth
        spacing: Metrics.space6

        Repeater {
            model: root.values
            // The button goes with its chip, so the keys go on at "Add". Each change makes all chips again.
            onItemRemoved: (index, item) => {
                if (item?.removeButton.activeFocus)
                    (root._adding ? field : addButton)?.forceActiveFocus(Qt.TabFocusReason);
            }

            Row {
                id: entry

                required property int index
                required property string modelData
                readonly property alias removeButton: removeButton

                height: Metrics.controlHeight

                Chip {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, flow.width - removeButton.width)
                    text: entry.modelData
                }

                IconButton {
                    id: removeButton

                    objectName: "chipRemove_" + entry.modelData
                    anchors.verticalCenter: parent.verticalCenter
                    iconName: "close"
                    text: qsTr("Remove %1 from %2").arg(entry.modelData).arg(root.label)
                    onClicked: {
                        const rest = Array.from(root.values);
                        rest.splice(entry.index, 1);
                        root.edited(rest);
                    }
                }
            }
        }

        // The field and its buttons stay on one line.
        Row {
            spacing: Metrics.space6

            InputField {
                id: field

                objectName: "chipField"
                anchors.verticalCenter: parent.verticalCenter
                width: 150
                visible: root._adding
                placeholderText: root.placeholder
                Accessible.name: qsTr("Add to %1").arg(root.label)
                onTextEdited: errorText = ""
                onAccepted: root._add()
                Keys.onEscapePressed: root._close()
            }

            IconButton {
                objectName: "chipCancel"
                anchors.verticalCenter: parent.verticalCenter
                visible: root._adding
                iconName: "close"
                text: qsTr("Cancel")
                onClicked: root._close()
            }

            PushButton {
                id: addButton

                objectName: "chipAdd"
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Add")
                Accessible.name: qsTr("Add to %1").arg(root.label)
                onClicked: {
                    if (root._adding) {
                        root._add();
                        return;
                    }
                    root._adding = true;
                    field.forceActiveFocus(Qt.TabFocusReason);
                }
            }
        }
    }
}

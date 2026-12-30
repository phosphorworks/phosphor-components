// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design

// Names with a value, for example the environment variables of a program. Each pair is a row with
// a remove button, and the last row adds a pair.
//
//   SettingSection {
//       text: "Environment variables"
//       PairList {
//           pairs: terminal.env
//           addText: "Add variable"
//           problem: (name, value) => /^[A-Za-z_]\w*$/.test(name) ? "" : "Use letters, digits and _"
//           onEdited: pairs => terminal.env = pairs
//       }
//   }
//
// `pairs` is an object. The rows have the order of the names. The part never changes `pairs`. It
// sends `edited` with the new object. Return in one of the fields adds the pair, and Escape closes
// the fields. `problem` gets a name and a value and gives the reason why they are not valid, or an
// empty text. The part itself refuses an empty name and a name that the list has.
SettingGroup {
    id: root

    property var pairs: ({})
    property string addText: qsTr("Add")
    property string namePlaceholder: qsTr("Name")
    property string valuePlaceholder: qsTr("Value")
    property var problem: (name, value) => ""

    signal edited(var pairs)

    property bool _adding: false
    readonly property var _names: Object.keys(pairs ?? {}).sort()

    function _add(): void {
        const key = nameField.text.trim();
        const reason = key === "" ? qsTr("Type a name") : _names.includes(key) ? qsTr("%1 is in the list").arg(key) : problem(key, valueField.text);
        nameField.errorText = reason;
        if (reason !== "") {
            nameField.forceActiveFocus(Qt.TabFocusReason);
            return;
        }
        const next = Object.assign({}, pairs);
        next[key] = valueField.text;
        _close();
        edited(next);
    }

    function _close(): void {
        _adding = false;
        nameField.clear();
        valueField.clear();
        nameField.errorText = "";
        addButton.forceActiveFocus(Qt.TabFocusReason);
    }

    width: parent ? parent.width : implicitWidth

    Repeater {
        model: root._names
        // The button goes with its row, so the keys go on at "Add". Each change makes all rows again.
        onItemRemoved: (index, item) => {
            if (item?.removeButton.activeFocus)
                addButton?.forceActiveFocus(Qt.TabFocusReason);
        }

        SettingRow {
            id: pair

            required property string modelData
            readonly property alias removeButton: removeButton

            objectName: "pair_" + modelData
            // The value as it is, also when the file holds a number.
            text: modelData + " = " + String(root.pairs[modelData] ?? "")

            IconButton {
                id: removeButton

                objectName: "pairRemove_" + pair.modelData
                iconName: "close"
                text: qsTr("Remove %1").arg(pair.modelData)
                onClicked: {
                    const next = Object.assign({}, root.pairs);
                    delete next[pair.modelData];
                    root.edited(next);
                }
            }
        }
    }

    SettingRow {
        text: root.addText

        Row {
            spacing: Metrics.space8

            InputField {
                id: nameField

                objectName: "pairName"
                anchors.verticalCenter: parent.verticalCenter
                width: 150
                visible: root._adding
                placeholderText: root.namePlaceholder
                Accessible.name: root.namePlaceholder
                onTextEdited: errorText = ""
                onAccepted: root._add()
                Keys.onEscapePressed: root._close()
            }

            InputField {
                id: valueField

                objectName: "pairValue"
                anchors.verticalCenter: parent.verticalCenter
                width: 150
                visible: root._adding
                placeholderText: root.valuePlaceholder
                Accessible.name: root.valuePlaceholder
                // The error can be about the value too.
                onTextEdited: nameField.errorText = ""
                onAccepted: root._add()
                Keys.onEscapePressed: root._close()
            }

            IconButton {
                objectName: "pairCancel"
                anchors.verticalCenter: parent.verticalCenter
                visible: root._adding
                iconName: "close"
                text: qsTr("Cancel")
                onClicked: root._close()
            }

            PushButton {
                id: addButton

                objectName: "pairAdd"
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Add")
                Accessible.name: root.addText
                onClicked: {
                    if (root._adding) {
                        root._add();
                        return;
                    }
                    root._adding = true;
                    nameField.forceActiveFocus(Qt.TabFocusReason);
                }
            }
        }
    }
}

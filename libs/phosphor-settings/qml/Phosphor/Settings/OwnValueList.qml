// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

// A list of values that also takes a value of the user, for example the program that opens links:
// "Follow desktop", "Firefox" or "Command…". The last item opens a field below the list.
//
//   OwnValueList {
//       label: "Open links in"
//       options: [{ value: "", text: "Follow desktop" }, { value: "firefox", text: "Firefox" }]
//       ownText: "Command…"
//       value: links.openWith
//       onEdited: value => links.openWith = value
//   }
//
// A `value` that is not in `options` is a value of the user, so the field shows it as it is. The
// part never changes `value`. It sends `edited` when the user selects an option, and for each valid
// text while the user types. The owner applies it at once, as a settings page does before "Apply".
//
// The field shows `value` when the user does not work in it, except a text that is not valid. That
// text stays with its reason and is never sent. An empty field sends nothing.
//
// `problem` gets a text and gives the reason why it is not valid, or an empty text.
Column {
    id: root

    property string label
    property var options: []
    property string value
    property string ownText: qsTr("Other…")
    property string placeholder
    property var problem: text => ""

    signal edited(string value)

    // The user selected the last item.
    property bool _opened: false
    readonly property int _index: options.findIndex(option => option.value === value)
    // A field with the focus always shows, so no key goes into a hidden field.
    readonly property bool _own: _opened || _index < 0 || field.editing || field.errorText !== ""

    function _show(): void {
        if (!field.editing && field.errorText === "")
            field.text = value;
    }

    function _close(): void {
        _opened = false;
        field.errorText = "";
        list.forceActiveFocus(Qt.TabFocusReason);
        _show();
    }

    // A new model sets the index of the list to 0, and a selection writes it. So connect it to the value again.
    function _follow(): void {
        list.currentIndex = Qt.binding(() => root._own ? root.options.length : root._index);
    }

    onValueChanged: {
        if (!field.editing && field.errorText === "")
            _opened = false;
        _show();
    }
    Component.onCompleted: _show()

    spacing: Metrics.space8

    Style.ComboBox {
        id: list

        objectName: "ownValueOptions"
        anchors.right: parent.right
        model: [...root.options.map(option => option.text), root.ownText]
        Accessible.name: root.label
        onModelChanged: root._follow()
        Component.onCompleted: root._follow()
        onActivated: index => {
            root._follow();
            if (index < root.options.length) {
                const chosen = root.options[index].value;
                root._close();
                if (chosen !== root.value)
                    root.edited(chosen);
                return;
            }
            root._opened = true;
            field.forceActiveFocus(Qt.TabFocusReason);
            // The value of an option is no start for a value of the user.
            if (root._index >= 0 && field.errorText === "")
                field.clear();
        }
    }

    InputField {
        id: field

        objectName: "ownValueField"
        anchors.right: parent.right
        width: Math.max(implicitWidth, 220)
        visible: root._own
        placeholderText: root.placeholder
        Accessible.name: root.label
        onEditingChanged: root._show()
        onTextEdited: {
            errorText = text === "" ? "" : root.problem(text);
            if (text !== "" && errorText === "" && text !== root.value)
                root.edited(text);
        }
        // Nothing to keep in the field: the value is an item of the list.
        onAccepted: if (root._index >= 0 && errorText === "")
            root._close()
        Keys.onEscapePressed: event => {
            event.accepted = root._opened || text !== root.value;
            if (event.accepted)
                root._close();
        }
    }
}

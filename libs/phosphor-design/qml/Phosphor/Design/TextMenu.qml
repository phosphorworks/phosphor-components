// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The menu of a text field. FieldMenu opens it.
//
// `editor` is the field: a TextInput, a TextEdit or a type that comes from one of them. An action
// that does not apply is dim. In a password field, Cut and Copy stay dim, so the password does not
// go to the clipboard. In a field that the user can only read, each action that changes the text
// stays dim.
MenuPanel {
    id: menu

    // TextInput and TextEdit have no common type with these properties.
    property var editor: null

    readonly property bool _selected: editor !== null && editor.selectionStart !== editor.selectionEnd
    readonly property bool _writable: editor !== null && !editor.readOnly
    // A TextEdit has no echo mode.
    readonly property bool _secret: (editor?.echoMode ?? TextInput.Normal) !== TextInput.Normal

    // The menu closes with no fade. T.Menu gives the focus back at the end of its fade. A click on another item in that
    // time would leave the field without the signal that the user is finished, and a right-click would open no menu.
    exit: null

    MenuEntry {
        text: qsTr("Undo")
        keys: ["Ctrl", "Z"]
        enabled: menu._writable && menu.editor.canUndo
        onTriggered: menu.editor.undo()
    }
    MenuEntry {
        text: qsTr("Redo")
        keys: ["Ctrl", "Shift", "Z"]
        enabled: menu._writable && menu.editor.canRedo
        onTriggered: menu.editor.redo()
    }
    MenuDivider {}
    MenuEntry {
        text: qsTr("Cut")
        keys: ["Ctrl", "X"]
        enabled: menu._writable && menu._selected && !menu._secret
        onTriggered: menu.editor.cut()
    }
    MenuEntry {
        text: qsTr("Copy")
        keys: ["Ctrl", "C"]
        enabled: menu._selected && !menu._secret
        onTriggered: menu.editor.copy()
    }
    MenuEntry {
        text: qsTr("Paste")
        keys: ["Ctrl", "V"]
        enabled: menu._writable && menu.editor.canPaste
        onTriggered: menu.editor.paste()
    }
    MenuEntry {
        text: qsTr("Delete")
        keys: ["Del"]
        enabled: menu._writable && menu._selected
        onTriggered: menu.editor.remove(menu.editor.selectionStart, menu.editor.selectionEnd)
    }
    MenuDivider {}
    MenuEntry {
        text: qsTr("Select all")
        keys: ["Ctrl", "A"]
        enabled: (menu.editor?.length ?? 0) > 0
        onTriggered: menu.editor.selectAll()
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// Gives a text field its TextMenu. InputField, SearchField and the other fields of the modules have
// it. The right button opens the menu at the pointer, and the menu key opens it at the text cursor.
// The field makes the menu when the user opens it for the first time.
//
// T.ContextMenu.menu does less. With the right button, it also opens the menu of a text field at the
// text cursor.
//
// The menu takes the focus, so Qt sends `editingFinished` when it opens. A field can write its text
// again at that signal. The menu then puts the text and the selection of the user back, which sends
// `textEdited`, and the field loses its history. A field that must not write its text again does
// nothing while isOpen().
// The field gets the focus back when the menu closes, before a click gives the focus to another item.
// Qt then sends `editingFinished` again, also after an action of the menu. When the app gave the focus
// to another item, a field that did nothing while isOpen() takes its text at `closed`.
//
//   T.TextField {
//       id: field
//
//       T.ContextMenu.onRequested: position => fieldMenu.open(position)
//
//       FieldMenu {
//           id: fieldMenu
//
//           editor: field
//       }
//   }
Item {
    id: root

    // A TextInput, a TextEdit or a type that comes from one of them.
    property var editor: null

    // The menu is gone. The field has the focus again, except when the app gave it to another item.
    signal closed

    // `position` is the place of the text cursor.
    //
    // A right-click on the open menu does not move it. The menu takes the press, so the field does not know its place.
    function open(position: point) {
        loader.active = true;
        const menu = loader.item;
        // A press of the right button gives no focus. The field takes it, so that it has the focus after the menu.
        if (!menu.visible)
            editor.forceActiveFocus(Qt.MouseFocusReason);
        // The field that had the focus before can have changed this one.
        const text = editor.text;
        const start = editor.selectionStart;
        const end = editor.selectionEnd;
        if (rightButton.active)
            menu.popup(rightButton.point.position);
        else if (!menu.visible)
            menu.popup(position);
        // An assignment would end a binding of the text.
        if (editor.text !== text) {
            editor.remove(0, editor.length);
            editor.insert(0, text);
            editor.select(start, end);
        }
    }

    // The menu shows. This is true before the menu takes the focus.
    function isOpen(): bool {
        return loader.item?.visible ?? false;
    }

    anchors.fill: parent

    PointHandler {
        id: rightButton

        acceptedButtons: Qt.RightButton
    }

    Loader {
        id: loader

        active: false
        sourceComponent: TextMenu {
            // Another item has the focus, because the app gave it the focus while the menu was open. The menu has no
            // focus any more here, so without the app only the root of the window has it.
            property bool _focusMoved: false

            parent: root
            editor: root.editor
            onAboutToHide: _focusMoved = (root.Window.activeFocusItem?.parent ?? null) !== null
            onClosed: {
                // Qt gives the focus to an item behind the popup of the field when that popup has no focus of its own.
                if (!_focusMoved && !root.editor.activeFocus)
                    root.editor.forceActiveFocus(Qt.PopupFocusReason);
                root.closed();
            }
        }
    }
}

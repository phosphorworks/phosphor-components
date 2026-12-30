// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick

// The rule for the keys of a button: one press is one click, and Return and Enter press it as Space does. Qt takes each
// repeat of a held key as a new click, and most platforms give a button only Space. Each button of the suite that can
// get the keyboard has this line:
//
//   Keys.forwardTo: HeldKeys
//
// A button that must go on while the user holds the key or the pointer sets `autoRepeat`. Qt then repeats the click with
// a timer. A check box, a radio button and a switch take only Space, and Return goes on to the dialog around them. All
// other keys go on to the button.
Item {
    id: root

    // The C++ side of Return (ReturnKey). Null where a program loads the module from its source files: Return then goes
    // on to the button.
    property QtObject _returnKey: null

    function _isRepeat(event: var): bool {
        return event.isAutoRepeat && [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter, Qt.Key_Select].includes(event.key);
    }

    function _isReturn(event: var): bool {
        return event.key === Qt.Key_Return || event.key === Qt.Key_Enter;
    }

    Component.onCompleted: {
        const component = Qt.createComponent("Phosphor.Design", "ReturnKey", Component.PreferSynchronous, root);
        if (component.status === Component.Ready)
            _returnKey = component.createObject(root);
        component.destroy();
    }

    Keys.onPressed: event => event.accepted = _isRepeat(event) || (_isReturn(event) && _returnKey !== null && _returnKey.press())
    Keys.onReleased: event => event.accepted = _isRepeat(event) || (_isReturn(event) && _returnKey !== null && _returnKey.release())
}

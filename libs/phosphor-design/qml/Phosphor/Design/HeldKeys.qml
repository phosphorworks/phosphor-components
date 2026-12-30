// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick

// The rule for a key that the user holds on a button: one press is one click. Qt takes each repeat of the key as a new
// click. Each button of the suite that can get the keyboard has this line:
//
//   Keys.forwardTo: HeldKeys
//
// A button that must go on while the user holds the key or the pointer sets `autoRepeat`. Qt then repeats the click with
// a timer. All other keys and each first press go on to the button.
Item {
    function _isRepeat(event: var): bool {
        return event.isAutoRepeat && [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter, Qt.Key_Select].includes(event.key);
    }

    Keys.onPressed: event => event.accepted = _isRepeat(event)
    Keys.onReleased: event => event.accepted = _isRepeat(event)
}

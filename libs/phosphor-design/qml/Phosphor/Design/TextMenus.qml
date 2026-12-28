// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick

// The open menu of a text field. The menu is in the overlay of the window, so it does not know that the panel of its
// field starts to close. A panel that closes with an animation calls closeIn() at the start. The menu then closes at
// once, and the field does not get the focus back.
// A menu in another window that opened earlier closes with its field. So does the menu of a field in a popup of the
// panel.
QtObject {
    // The FieldMenu that opened a menu last.
    property Item current: null

    // Closes the menu when its field is in `item`.
    function closeIn(item: Item) {
        for (let parent = current; parent; parent = parent.parent) {
            if (parent === item) {
                current.leave();
                return;
            }
        }
    }
}

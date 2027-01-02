// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A Repeater for a list of objects that comes as a new array with each change of a value. A plain Repeater then makes
// each item again, and the control that the user holds loses the focus. This one keeps its items while the list has the
// same keys in the same order, and only gives each item its new object. `keyOf` gives the key of an object.
// Without it, the whole object is the key.
//
// The delegate reads the object from a property `entry`, which it sets from `modelData`. A control in it that changes
// its own value ends the binding of that value, and the next list does not bring the binding back:
//
//   StableRepeater {
//       entries: page.rows
//       keyOf: entry => entry.id
//
//       SettingRow {
//           required property var modelData
//           property var entry: modelData
//
//           text: entry.label
//       }
//   }
Repeater {
    id: root

    property var entries: []
    property var keyOf: entry => entry
    property var _shown: []

    function _keys(list: var): string {
        return JSON.stringify(list.map(entry => keyOf(entry)));
    }

    onEntriesChanged: {
        const list = entries ?? [];
        const isSame = _keys(list) === _keys(_shown);
        const items = list.map((entry, i) => itemAt(i));
        _shown = list;
        // An asynchronous Loader can still be making the items.
        if (!isSame || items.includes(null)) {
            model = list;
            return;
        }
        items.forEach((item, i) => item.entry = list[i]);
    }
}

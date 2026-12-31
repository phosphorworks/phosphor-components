// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The reset button before a control. It shows while the value is `modified`, so it hides after a reset. An item that
// hides keeps the keyboard, so the next item, the control, takes it.
IconButton {
    id: root

    property bool modified: false

    visible: modified
    iconName: "restart"
    onModifiedChanged: {
        // An item of a hidden page can have the keyboard too, and the next visible item is then on another page.
        if (!modified && activeFocus && parent.visible)
            nextItemInFocusChain().forceActiveFocus(focusReason);
    }
}

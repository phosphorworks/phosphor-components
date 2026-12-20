// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The keyboard focus ring: 2 px of Theme.focus outside the control, with a 2 px gap of the
// ground, so that it shows on a control whose fill is the focus color. Theme.focus shows keyboard
// focus only: this ring, the cursor of the arrow keys and the cursor of the terminal. Put the ring
// in the background of a control.
Rectangle {
    property Item target: parent
    property real around: Metrics.radiusControl

    anchors.fill: parent
    anchors.margins: -Metrics.focusOffset
    radius: around + Metrics.focusOffset
    color: "transparent"
    border.width: Metrics.focusWidth
    border.color: Theme.focus
    visible: target !== null && target.visualFocus === true
}

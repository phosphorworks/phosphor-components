// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

// The stretch indicator shows the current tab. The sidebar and the segmented control use the same
// indicator.
T.TabBar {
    id: control

    readonly property ListView _list: control.contentItem as ListView

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    opacity: Theme.disabledOpacity(control)
    spacing: Metrics.space2

    contentItem: ListView {
        model: control.contentModel
        currentIndex: control.currentIndex
        spacing: control.spacing
        orientation: ListView.Horizontal
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.AutoFlickIfNeeded
        snapMode: ListView.SnapToItem
        highlightMoveDuration: 0
        highlightRangeMode: ListView.ApplyRange
        preferredHighlightBegin: 40
        preferredHighlightEnd: width - 40
    }

    background: Item {
        implicitHeight: 28
        // The mark of a tab that scrolled out of the bar does not show beside the bar.
        clip: control._list !== null && control._list.contentWidth > control._list.width

        StretchIndicator {
            // The mark moves with the tabs when the bar scrolls. That is not a change of selection.
            x: -(control._list?.contentX ?? 0)
            width: parent.width
            height: parent.height
            target: control.currentItem
            color: Theme.field
            radius: Metrics.radiusControl - 1
        }
    }
}

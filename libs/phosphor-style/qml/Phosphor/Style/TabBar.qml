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
    readonly property bool _scrolls: _list !== null && _list.contentWidth > _list.width
    // The tab that shows keyboard focus. It is not always the current one, because the Tab key goes to each tab. A press
    // of the pointer also gives the focus, but the bar must not move below the pointer.
    readonly property T.TabButton _keyTab: {
        const tab = control.activeFocus ? control.Window.activeFocusItem as T.TabButton : null;
        return tab !== null && tab.visualFocus && tab.T.TabBar.tabBar === control ? tab : null;
    }
    // The space that a tab in view has to the edge of the bar, so that a part of the next tab shows.
    readonly property real _lead: 40

    // Scrolls no more than it must, and never past the first or the last tab.
    function _show(index: int): void {
        const tab = control.itemAt(index);
        // The list itself puts a bar with room for all tabs at its start.
        if (tab === null || _list === null || _list.contentWidth <= _list.width)
            return;
        // A tab far outside the view has no place yet. This gives it one.
        _list.positionViewAtIndex(index, ListView.Contain);
        const toEnd = Math.max(_list.contentX, tab.x + tab.width + _lead - _list.width);
        const toStart = Math.min(toEnd, tab.x - _lead);
        const last = Math.max(0, _list.contentWidth - _list.width);
        _list.contentX = _list.originX + Math.max(0, Math.min(toStart - _list.originX, last));
    }

    function _showCurrent(): void {
        if (_list === null || _list.moving)
            return;
        // The tabs can still have their old places.
        _list.forceLayout();
        _show(control.currentIndex);
    }

    on_KeyTabChanged: if (_keyTab !== null)
        _show(_keyTab.T.TabBar.index)
    // A tab came, went or got another width, for example with a new name. The place of the current tab is no sign of
    // that: the list only estimates it for a tab far outside the view, and the estimate changes with each scroll.
    onImplicitContentWidthChanged: Qt.callLater(_showCurrent)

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
        highlightMoveDuration: 0
        highlightRangeMode: ListView.ApplyRange
        preferredHighlightBegin: control._lead
        preferredHighlightEnd: width - control._lead
        // A tab that scrolled out of the bar does not show beside the bar, and it takes no click there.
        clip: control._scrolls
        // No snap: it aligns any tab when the width changes, and not the current one.
        onWidthChanged: control._show(control.currentIndex)
    }

    background: Item {
        implicitHeight: 28

        Item {
            x: control._list?.x ?? 0
            width: control._list?.width ?? parent.width
            height: parent.height
            clip: control._scrolls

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

        // The ring is outside its tab, and the list cuts there. So the bar draws the ring, around the part of the tab
        // that is in view.
        Item {
            readonly property real _start: (control._keyTab?.x ?? 0) - (control._list?.contentX ?? 0)
            readonly property real _end: _start + (control._keyTab?.width ?? 0)
            readonly property real _left: Math.max(0, _start)

            x: (control._list?.x ?? 0) + _left
            y: (control._list?.y ?? 0) + (control._keyTab?.y ?? 0)
            width: Math.min(control._list?.width ?? 0, _end) - _left
            height: control._keyTab?.height ?? 0
            visible: width > 0

            FocusRing {
                target: control._keyTab
            }
        }
    }
}

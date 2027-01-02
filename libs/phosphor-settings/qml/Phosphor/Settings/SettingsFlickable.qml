// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design
import Phosphor.Style as Style
import "SearchAnchorHelpers.js" as SearchAnchors

// Scrollable root container for a settings page with search-anchor registration,
// deep-link reveal, model-swap scroll preservation, and centered page metrics. It keeps the control
// in view that gets the focus from a key.
Flickable {
    id: settingsFlickable

    property real pageMargin: Metrics.pageMargin
    property real maxContentWidth: Metrics.pageWidth
    readonly property real centeredContentWidth: Math.min(Math.max(0, width - 2 * pageMargin), maxContentWidth)
    readonly property real centeredContentX: Math.max(pageMargin, Math.round((width - centeredContentWidth) / 2))

    // The tab bar of a TabExtensionSlot is the first thing that the page shows. The tabs of a page belong to its title,
    // so they are nearer to it than a section is.
    readonly property bool startsWithTabs: {
        let items = contentItem?.children ?? [];
        while (true) {
            const first = Array.from(items).find(item => item.visible && item.height > 0 && item !== revealHighlight);
            if (!first || first.tabBarVisible === true)
                return first !== undefined;
            items = first.children;
        }
    }

    // The height of an item of the page that stays in view at the upper edge, for example a preview. The page keeps
    // a control that gets the focus and the setting of an address clear of it. So the item itself has neither.
    property real coveredTop: 0

    property real naturalContentHeight: 0
    property real _contentHeightFloor: 0

    // The page is closing, and its functions do not work any more. A page is often a type of its own, and QML closes the
    // contexts of its base types first. The items on the page close after that.
    property bool searchAnchorsClosed: false
    property var _searchAnchors: ({})
    property Item _revealPendingItem: null
    property var _revealPendingCards: []
    property Item _revealedItem: null
    property string _pendingRevealAnchor: ""
    property int _revealToken: 0
    property real _armedContentY: 0
    property int _pendingExpandDurationMs: Motion.fade

    flickableDirection: Flickable.VerticalFlick
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    topMargin: Metrics.space4
    contentHeight: Math.max(settingsFlickable.naturalContentHeight, settingsFlickable._contentHeightFloor)

    T.ScrollBar.vertical: Style.ScrollBar {}

    Component.onDestruction: settingsFlickable.searchAnchorsClosed = true

    function holdContentHeight() {
        settingsFlickable._contentHeightFloor = settingsFlickable.contentHeight;
        contentHeightFloorSettle.restart();
    }

    onNaturalContentHeightChanged: {
        if (settingsFlickable._contentHeightFloor <= 0)
            return;
        if (settingsFlickable.naturalContentHeight >= settingsFlickable._contentHeightFloor) {
            contentHeightFloorSettle.stop();
            settingsFlickable._contentHeightFloor = 0;
            return;
        }
        contentHeightFloorSettle.restart();
    }

    // The last control of this page with the focus. A window that is active again, or a popup that closes, gives the
    // focus back to it, which moves nothing.
    property Item _focused: null

    function _followFocus() {
        const waits = settingsFlickable._pendingRevealAnchor !== "" || settingsFlickable._revealPendingItem !== null;
        if (settingsFlickable.searchAnchorsClosed || waits || revealScrollAnim.running)
            return;
        const control = settingsFlickable._focused;
        if (!control)
            return;
        const top = control.mapToItem(settingsFlickable.contentItem, 0, 0).y - Metrics.space8;
        const bottom = top + control.height + 2 * Metrics.space8;
        const viewBottom = settingsFlickable.contentY + settingsFlickable.height;
        // A press of the pointer must not move the page. An item that does not tell the reason can only have a press
        // when a part of it is in view.
        let isFromKey = control.visualFocus ?? (bottom <= settingsFlickable.contentY + settingsFlickable.coveredTop || top >= viewBottom);
        if (control.focusReason !== undefined)
            isFromKey = [Qt.TabFocusReason, Qt.BacktabFocusReason, Qt.OtherFocusReason].includes(control.focusReason);
        if (!isFromKey)
            return;
        const highest = Math.max(0, settingsFlickable.contentHeight - settingsFlickable.height);
        // Qt 6.12 compiles Math.min() with three numbers wrong: 0, 9 and -0 give 9. `contentY` can be -0.
        settingsFlickable.contentY = Math.max(-settingsFlickable.topMargin, Math.min(Math.min(highest, top - settingsFlickable.coveredTop), Math.max(settingsFlickable.contentY, bottom - settingsFlickable.height)));
    }

    Connections {
        target: settingsFlickable.Window.window

        function onActiveFocusItemChanged() {
            const item = settingsFlickable.Window.activeFocusItem;
            // The text of a SpinBox has the focus for its control.
            const holder = item?.parent ?? null;
            const control = holder && holder.focusReason !== undefined && holder.contentItem === item ? holder : item;
            let ancestor = control?.parent ?? null;
            while (ancestor && ancestor !== settingsFlickable.contentItem)
                ancestor = ancestor.parent;
            if (!ancestor)
                return;
            if (control === settingsFlickable._focused && ![Qt.TabFocusReason, Qt.BacktabFocusReason].includes(control.focusReason))
                return;
            settingsFlickable._focused = control;
            Qt.callLater(settingsFlickable._followFocus);
        }
    }

    function registerSearchAnchor(anchorId, item) {
        if (!anchorId || anchorId.length === 0 || !item)
            return;

        settingsFlickable._searchAnchors[anchorId] = item;

        if (settingsFlickable._pendingRevealAnchor === anchorId) {
            settingsFlickable._pendingRevealAnchor = "";
            pendingRevealExpiry.stop();
            settingsFlickable.revealAnchor(anchorId);
        }
    }

    function unregisterSearchAnchor(anchorId, item) {
        if (!anchorId)
            return;
        if (settingsFlickable._searchAnchors[anchorId] === item)
            delete settingsFlickable._searchAnchors[anchorId];
    }

    function revealAnchor(anchorId) {
        const target = settingsFlickable._searchAnchors[anchorId];
        if (!target) {
            settingsFlickable._cancelPendingReveal([]);
            settingsFlickable._pendingRevealAnchor = anchorId;
            settingsFlickable._armedContentY = settingsFlickable.contentY;
            pendingRevealExpiry.restart();
            return;
        }

        const chain = SearchAnchors.cardChainFor(target);
        if (SearchAnchors.isCollapsibleCard(target))
            chain.unshift(target);
        const collapsibleChain = chain.filter(c => SearchAnchors.isCollapsibleCard(c));

        const carried = settingsFlickable._cancelPendingReveal(collapsibleChain);

        settingsFlickable._pendingRevealAnchor = "";
        pendingRevealExpiry.stop();

        SearchAnchors.activateTabsFor(target);

        const collapsedChain = collapsibleChain.filter(c => SearchAnchors.isCardCollapsed(c));
        // The cards that the last address opened can still move.
        const openingCards = collapsedChain.concat(carried);
        if (openingCards.length > 0) {
            settingsFlickable._revealPendingItem = target;
            settingsFlickable._armedContentY = settingsFlickable.contentY;
            settingsFlickable._revealPendingCards = openingCards;
            let longest = Motion.fade;
            for (let di = 0; di < openingCards.length; ++di) {
                if (openingCards[di] && openingCards[di].expandDurationMs > longest)
                    longest = openingCards[di].expandDurationMs;
            }
            settingsFlickable._pendingExpandDurationMs = longest;
            for (let ci = 0; ci < collapsedChain.length; ++ci)
                SearchAnchors.setCardCollapsed(collapsedChain[ci], false);
            revealSettleTimer.restart();
        } else if (!target.visible) {
            if (chain.length > 0) {
                settingsFlickable._scrollToReveal(chain[0]);
            } else {
                revealScrollAnim.to = 0;
                revealScrollAnim.restart();
            }
        } else {
            settingsFlickable._scrollToReveal(target);
        }
    }

    function _revertRevealCards(cards) {
        for (let ri = 0; ri < cards.length; ++ri) {
            if (cards[ri])
                SearchAnchors.setCardCollapsed(cards[ri], true);
        }
    }

    function _cancelRevealHighlight() {
        revealPulse.stop();
        revealHighlight.opacity = 0;
    }

    function _cancelPendingReveal(keepOpen) {
        const cards = settingsFlickable._revealPendingCards;
        settingsFlickable._revealPendingItem = null;
        settingsFlickable._revealPendingCards = [];
        const kept = [];
        const reverted = [];
        for (let i = 0; i < cards.length; ++i) {
            if (keepOpen && keepOpen.indexOf(cards[i]) >= 0)
                kept.push(cards[i]);
            else
                reverted.push(cards[i]);
        }
        settingsFlickable._revertRevealCards(reverted);
        settingsFlickable._cancelRevealHighlight();
        settingsFlickable._revealToken = settingsFlickable._revealToken + 1;
        revealSettleTimer.stop();
        return kept;
    }

    function _scrollToReveal(item) {
        const token = settingsFlickable._revealToken;
        Qt.callLater(function () {
            if (!item || token !== settingsFlickable._revealToken)
                return;

            settingsFlickable._revealedItem = item;
            settingsFlickable._aimAtRevealedItem();
            revealPulse.restart();
        });
    }

    function _aimAtRevealedItem() {
        const item = settingsFlickable._revealedItem;
        const pt = item.mapToItem(settingsFlickable.contentItem, 0, 0);
        const headroom = settingsFlickable.coveredTop + Metrics.space16;
        const maxY = Math.max(0, settingsFlickable.contentHeight - settingsFlickable.height);
        // The start of a page has its tabs, so the page leaves it only for a setting that is not in view there.
        const places = [settingsFlickable.contentY, -settingsFlickable.topMargin];
        revealScrollAnim.to = places.find(y => settingsFlickable._showsItemAt(item, y)) ?? Math.max(0, Math.min(pt.y - headroom, maxY));
        revealScrollAnim.restart();
        settingsFlickable._frameRevealedItem();
    }

    function _frameRevealedItem() {
        const item = settingsFlickable._revealedItem;
        if (!item)
            return;
        const pt = item.mapToItem(settingsFlickable.contentItem, 0, 0);
        revealHighlight.x = pt.x;
        revealHighlight.y = pt.y;
        revealHighlight.width = item.width;
        revealHighlight.height = item.height;
    }

    // The page shows the item when it is at the place `y`. An item that does not fit must start at the upper edge. Only
    // the first setting of the page can start a little lower, because the tabs are above it.
    function _showsItemAt(item, y) {
        const place = item.mapToItem(settingsFlickable.contentItem, 0, 0).y;
        const top = place - y - settingsFlickable.coveredTop;
        const height = settingsFlickable.height - settingsFlickable.coveredTop;
        if (top < 0)
            return false;
        if (top + item.height <= height || top <= Metrics.space16)
            return true;
        const isFirst = () => Object.values(settingsFlickable._searchAnchors).every(other => !other?.visible || other.mapToItem(settingsFlickable.contentItem, 0, 0).y >= place);
        return y === -settingsFlickable.topMargin && top <= Math.min(height, settingsFlickable.height / 4) && isFirst();
    }

    function _missesRevealedItem() {
        const item = settingsFlickable._revealedItem;
        return item !== null && item.visible && !settingsFlickable._showsItemAt(item, revealScrollAnim.to);
    }

    function _clampArmedContentY() {
        if (settingsFlickable._pendingRevealAnchor === "" && settingsFlickable._revealPendingItem === null)
            return;
        const minY = settingsFlickable.originY - settingsFlickable.topMargin;
        const maxY = Math.max(minY, settingsFlickable.originY + settingsFlickable.contentHeight + settingsFlickable.bottomMargin - settingsFlickable.height);
        if (settingsFlickable._armedContentY > maxY)
            settingsFlickable._armedContentY = maxY;
    }

    Timer {
        id: contentHeightFloorSettle

        interval: Motion.fade
        onTriggered: settingsFlickable._contentHeightFloor = 0
    }

    Timer {
        id: revealSettleTimer

        // With reduced motion a card still needs some frames to open.
        interval: (Motion.reduced ? 0 : settingsFlickable._pendingExpandDurationMs) + Motion.fadeFast
        onTriggered: {
            const pending = settingsFlickable._revealPendingItem;
            const pendingCards = settingsFlickable._revealPendingCards;
            settingsFlickable._revealPendingItem = null;
            settingsFlickable._revealPendingCards = [];
            if (!pending) {
                settingsFlickable._revertRevealCards(pendingCards);
                return;
            }
            if (!pending.visible) {
                settingsFlickable._revertRevealCards(pendingCards);
                settingsFlickable._cancelRevealHighlight();
                const settleChain = SearchAnchors.cardChainFor(pending);
                if (SearchAnchors.isCollapsibleCard(pending))
                    settleChain.unshift(pending);
                if (settleChain.length > 0) {
                    settingsFlickable._scrollToReveal(settleChain[0]);
                } else {
                    revealScrollAnim.to = 0;
                    revealScrollAnim.restart();
                }
                return;
            }
            settingsFlickable._scrollToReveal(pending);
        }
    }

    Connections {
        target: settingsFlickable

        function onContentHeightChanged() {
            settingsFlickable._clampArmedContentY();
            // On a slow computer, a card can still grow after the scroll started. A page that the user moved stays.
            const isOnItsWay = revealScrollAnim.running || settingsFlickable.contentY === revealScrollAnim.to;
            if (revealPulse.running && isOnItsWay && settingsFlickable._missesRevealedItem())
                settingsFlickable._aimAtRevealedItem();
        }

        function onContentYChanged() {
            if (revealScrollAnim.running)
                return;
            if (settingsFlickable._pendingRevealAnchor === "" && settingsFlickable._revealPendingItem === null)
                return;
            settingsFlickable._clampArmedContentY();
            if (Math.abs(settingsFlickable.contentY - settingsFlickable._armedContentY) < Metrics.space16)
                return;
            pendingRevealExpiry.stop();
            settingsFlickable._pendingRevealAnchor = "";
            settingsFlickable._cancelPendingReveal();
        }
    }

    Timer {
        id: pendingRevealExpiry

        interval: Motion.fade * 4
        onTriggered: {
            settingsFlickable._pendingRevealAnchor = "";
            settingsFlickable._cancelRevealHighlight();
            revealScrollAnim.to = 0;
            revealScrollAnim.restart();
        }
    }

    NumberAnimation {
        id: revealScrollAnim

        target: settingsFlickable
        properties: "contentY"
        duration: Motion.reduced ? 0 : Motion.fade
        easing.type: Easing.OutCubic
    }

    Rectangle {
        id: revealHighlight

        objectName: "revealHighlight"
        z: 100
        radius: Metrics.radiusControl
        color: "transparent"
        border.width: Metrics.focusWidth
        border.color: Theme.focus
        opacity: 0
        visible: opacity > 0

        // Something above the setting can appear or grow while the frame shows.
        FrameAnimation {
            running: revealHighlight.visible
            onTriggered: settingsFlickable._frameRevealedItem()
        }

        SequentialAnimation {
            id: revealPulse

            Fade {
                target: revealHighlight
                property: "opacity"
                from: 0
                to: 1
                duration: Motion.fadeFast
            }

            PauseAnimation {
                duration: Motion.reduced ? 0 : Motion.glowFade
            }

            Fade {
                target: revealHighlight
                property: "opacity"
                to: 0
                duration: Motion.fade
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Phosphor.Design
import Phosphor.Style as Style
import org.phosphor.control as PhosphorControl
import "LoaderHelpers.js" as PhosphorLoaderHelpers

// Settings sidebar backed by SidebarRows.navModel() and Phosphor.Design.NavList
// inside a scrollable Flickable that keeps the current row in view.
Rectangle {
    id: root

    required property PhosphorControl.ApplicationController controller
    property bool compact: false
    property alias searchText: searchField.text
    property bool searchEnabled: true
    property bool flattenTree: false
    property var flatTitleOverrides: ({})
    // Per-page badge counts folded into NavList row badges.
    property var badgeCounts: ({})
    property bool dirtyBadges: true
    property Component headerContent: null
    property Component footerContent: null
    readonly property string currentParentId: navList.scope
    readonly property var navModel: root._navEntries

    property var _navEntries: []
    property bool _initialScopeSynced: false
    property int _toggleTick: 0

    readonly property PhosphorControl.PageToggle _scopeToggle: {
        void root._toggleTick;
        if (!root.controller || root.currentParentId === "")
            return null;
        return root.controller.pageToggle(root.currentParentId);
    }

    // The name that NavList knows a group by.
    function _keyOf(entry): string {
        return String(entry.key ?? entry.id ?? entry.text ?? "");
    }

    function _firstPageId(entries): string {
        for (const entry of entries) {
            const id = String(entry.id ?? "") || (entry.children !== undefined ? root._firstPageId(entry.children) : "");
            if (id !== "")
                return id;
        }
        return "";
    }

    // The registry id of a group that has no page of its own. The model gives only its title, and
    // two groups can have the same one. The group is the first parent of its pages below the group
    // `above`. A heading is not a group, and the model has the entries of a heading beside it.
    function _groupId(children, above: string): string {
        const pageId = root._firstPageId(children);
        if (pageId === "" || !root.controller)
            return "";
        const chain = root.controller.parentChainFor(pageId);
        for (let i = chain.indexOf(above) + 1; i < chain.length; ++i) {
            if (!chain[i].startsWith("@category/"))
                return chain[i];
        }
        return "";
    }

    // The model with a `key` in each group that has no `id`. `above` is the key of the group that
    // contains the entries.
    function _withKeys(entries, above: string): var {
        return entries.map(entry => {
            if (entry.children === undefined)
                return entry;
            const group = Object.assign({}, entry);
            if (entry.id === undefined) {
                const key = root._groupId(entry.children, above);
                if (key !== "")
                    group.key = key;
            }
            group.children = root._withKeys(entry.children, root._keyOf(group));
            return group;
        });
    }

    function _findDrillScopeForPage(entries, pageId: string, activeDrillKey: string) {
        if (!entries)
            return null;
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            const isDrill = entry.drill === true && entry.children !== undefined;
            const entryKey = root._keyOf(entry);
            if (entry.id !== undefined && String(entry.id) === pageId)
                return isDrill ? entryKey : activeDrillKey;
            if (entry.children !== undefined) {
                const found = _findDrillScopeForPage(entry.children, pageId, isDrill ? entryKey : activeDrillKey);
                if (found !== null)
                    return found;
            }
        }
        return null;
    }

    function _hasDrillKey(entries, key: string): bool {
        if (key === "")
            return false;
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            if (entry.drill === true && entry.children !== undefined) {
                const entryKey = root._keyOf(entry);
                if (entryKey === key)
                    return true;
            }
            if (entry.children !== undefined && _hasDrillKey(entry.children, key))
                return true;
        }
        return false;
    }

    function drillInto(parentId: string): void {
        if (!root.flattenTree && root._hasDrillKey(root._navEntries, parentId))
            navList.enter(parentId);
    }

    function drillOut(): void {
        if (root.flattenTree)
            return;
        navList.leave();
    }

    function toggleCategory(id: string): void {
        if (id !== "")
            navList.toggle(id);
    }

    function _refreshNavModel(preserveScroll = false): void {
        if (preserveScroll && root._initialScopeSynced)
            listView.holdContentHeight();
        const next = root._withKeys(rowBuilder.navModel(root.flattenTree, root.flatTitleOverrides, root.badgeCounts), "");
        root._navEntries = next;
        if (navList.scope !== "" && (root.flattenTree || !root._hasDrillKey(next, navList.scope)))
            navList.scope = "";
        if (!root._initialScopeSynced && next.length > 0) {
            root._initialScopeSynced = true;
            if (!root.flattenTree && navList.scope === "" && root.controller && root.controller.currentPageId.length > 0) {
                const initialScope = root._findDrillScopeForPage(next, root.controller.currentPageId, "");
                if (initialScope !== null && initialScope.length > 0)
                    navList.scope = initialScope;
            }
            listView.requestReveal();
        }
    }

    function _refreshNavModelPreservingScroll(): void {
        root._refreshNavModel(true);
    }

    function _loadHeader(): void {
        if (root.headerContent !== null) {
            headerLoader.loadsControllerHeader = false;
            headerLoader.sourceComponent = root.headerContent;
            return;
        }
        const source = root.controller ? root.controller.sidebarHeaderSource.toString() : "";
        if (source.length > 0) {
            headerLoader.loadsControllerHeader = true;
            headerLoader.setSource(source, {
                "headerObject": root.controller.sidebarHeaderObject
            });
            return;
        }
        headerLoader.loadsControllerHeader = false;
        headerLoader.sourceComponent = null;
        headerLoader.source = "";
    }

    color: Theme.sidebar
    implicitWidth: root.compact ? Metrics.navRowHeight + Metrics.space12 + 2 * Metrics.space8 : Metrics.sidebarWidth

    onHeaderContentChanged: root._loadHeader()
    onCompactChanged: listView.requestReveal()
    onSearchTextChanged: listView.requestReveal()
    onFlattenTreeChanged: {
        if (root.flattenTree)
            navList.scope = "";
        listView.requestReveal();
        root._refreshNavModel(false);
    }
    onFlatTitleOverridesChanged: {
        if (root.flattenTree)
            root._refreshNavModel(true);
    }
    onBadgeCountsChanged: root._refreshNavModel(true)
    onDirtyBadgesChanged: root._refreshNavModel(true)

    Component.onCompleted: {
        root._loadHeader();
        root._refreshNavModel(false);
    }

    PhosphorControl.SidebarRows {
        id: rowBuilder

        registry: root.controller ? root.controller.registry : null
        controller: root.dirtyBadges ? root.controller : null
    }

    Connections {
        target: rowBuilder

        function onRegistryChanged() {
            Qt.callLater(root._refreshNavModelPreservingScroll);
        }

        function onControllerChanged() {
            Qt.callLater(root._refreshNavModelPreservingScroll);
        }
    }

    Connections {
        target: root.controller ? root.controller.registry : null

        function onPageRegistered() {
            Qt.callLater(root._refreshNavModelPreservingScroll);
        }

        function onVisibleSetChanged() {
            root._refreshNavModel(true);
        }
    }

    Connections {
        target: root.controller

        function onCurrentPageIdChanged() {
            listView.requestReveal();
        }

        function onDirtyPagesChanged() {
            root._refreshNavModel(true);
        }

        function onPageTogglesChanged() {
            root._toggleTick = root._toggleTick + 1;
        }

        function onSidebarHeaderChanged() {
            if (root.headerContent === null)
                root._loadHeader();
        }
    }

    Connections {
        target: root._scopeToggle

        function onCheckedChanged() {
            if (root._scopeToggle !== null && !root._scopeToggle.checked)
                root.drillOut();
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Loader {
            id: headerLoader

            readonly property bool _consumerIsCompactAware: item ? item.hasOwnProperty("compact") : false
            property bool loadsControllerHeader: false

            objectName: "sidebarHeaderLoader"
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            Layout.preferredHeight: item ? item.implicitHeight : 0
            visible: item !== null && (!root.compact || _consumerIsCompactAware)
            onLoaded: {
                PhosphorLoaderHelpers.bindItemWidthToLoader(headerLoader);
                PhosphorLoaderHelpers.injectIfAssignable(headerLoader.item, "compact", root.compact);
                if (headerLoader.loadsControllerHeader)
                    PhosphorLoaderHelpers.injectIfAssignable(headerLoader.item, "settingsApp", root.controller);
            }

            Connections {
                target: root

                function onCompactChanged() {
                    if (headerLoader.item)
                        PhosphorLoaderHelpers.injectIfAssignable(headerLoader.item, "compact", root.compact);
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: Metrics.lineWidth
            color: Theme.line
            visible: headerLoader.visible && headerLoader.item !== null && headerLoader.item.implicitHeight > 0
        }

        SearchField {
            id: searchField

            objectName: "sidebarSearchField"
            Layout.fillWidth: true
            Layout.leftMargin: Metrics.pad
            Layout.rightMargin: Metrics.pad
            Layout.topMargin: Metrics.space8
            Layout.bottomMargin: Metrics.gap
            visible: !root.compact && root.searchEnabled
            onVisibleChanged: {
                if (!visible)
                    root.searchText = "";
            }
        }

        Flickable {
            id: listView

            // The view clips, and the focus ring is outside its row. The list has this space around it for the ring.
            readonly property real _ringRoom: Metrics.focusOffset
            property bool _revealPending: true
            // The row with the focus that is, with its ring, below the end of the list while its category opens.
            property Item _cutRow: null
            property real _contentHeightFloor: 0

            function holdContentHeight(): void {
                if (_revealPending)
                    return;
                const currentHeight = Math.max(contentHeight - 2 * _ringRoom, navList.implicitHeight);
                if (currentHeight <= 0)
                    return;
                _contentHeightFloor = currentHeight;
                contentHeightFloorSettle.restart();
            }

            function releaseContentHeightFloor(): void {
                contentHeightFloorSettle.stop();
                _contentHeightFloor = 0;
            }

            function clampScroll(): void {
                if (_contentHeightFloor > 0 || height <= 0)
                    return;
                const maxY = Math.max(0, contentHeight - height);
                if (contentY > maxY)
                    contentY = maxY;
                else if (contentY < 0)
                    contentY = 0;
            }

            function requestReveal(): void {
                releaseContentHeightFloor();
                _cutRow = null;
                _revealPending = true;
                Qt.callLater(listView.reveal);
            }

            // Moves the view as little as possible to show the row, with a part of the next row.
            function _showRow(row: Item): void {
                const maxY = Math.max(0, contentHeight - height);
                const top = row.mapToItem(contentItem, 0, 0).y;
                if (top < contentY + Metrics.space24)
                    contentY = Math.min(maxY, Math.max(0, top - Metrics.space24));
                else if (top + row.height > contentY + height - Metrics.space24)
                    contentY = Math.min(maxY, top + row.height - height + Metrics.space24);
                else if (contentY > maxY)
                    contentY = maxY;
            }

            // Shows the row that gets the focus from the keyboard. A click must not move the list below the pointer.
            function _followFocus(): void {
                const row = Window.activeFocusItem;
                _cutRow = null;
                // The rows of a list that goes away can still get the focus.
                if (!row || row.visualFocus !== true || navList.shownScope !== navList.scope)
                    return;
                let ancestor = row.parent;
                while (ancestor && ancestor !== navList)
                    ancestor = ancestor.parent;
                if (!ancestor)
                    return;
                // The user moves in the list now, so a scroll to the current page that still waits must not follow.
                _revealPending = false;
                _showRow(row);
                if (row.mapToItem(listView, 0, row.height).y > height - _ringRoom)
                    _cutRow = row;
            }

            function reveal(): void {
                if (!_revealPending) {
                    clampScroll();
                    if (_cutRow)
                        _followFocus();
                    return;
                }
                if (height <= 0)
                    return;
                if (navList.shownScope !== navList.scope)
                    return;
                if (navList.implicitHeight <= 0) {
                    if (root._navEntries.length === 0) {
                        if (contentY !== 0)
                            contentY = 0;
                        _revealPending = false;
                    }
                    return;
                }
                if (contentHeight <= height) {
                    if (contentY !== 0)
                        contentY = 0;
                    _revealPending = false;
                    return;
                }
                const row = navList.currentItem;
                if (!row) {
                    const currentId = root.controller ? root.controller.currentPageId : "";
                    if (root._findDrillScopeForPage(root._navEntries, currentId, "") !== navList.scope || (navList.scope !== "" && root.currentParentId === currentId)) {
                        if (contentY !== 0)
                            contentY = 0;
                        _revealPending = false;
                    } else {
                        clampScroll();
                    }
                    return;
                }
                _showRow(row);
                _revealPending = false;
            }

            objectName: "sidebarFlickable"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: Metrics.space8 - _ringRoom
            Layout.rightMargin: Metrics.space8 - _ringRoom
            Layout.topMargin: (searchField.visible ? 0 : Metrics.space8) - _ringRoom
            Layout.bottomMargin: Metrics.space8 - _ringRoom
            contentWidth: width
            contentHeight: Math.max(navList.implicitHeight, listView._contentHeightFloor) + 2 * _ringRoom
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            onHeightChanged: Qt.callLater(listView.reveal)

            T.ScrollBar.vertical: Style.ScrollBar {
                topPadding: padding + listView._ringRoom
                leftPadding: padding + (mirrored ? listView._ringRoom : 0)
                rightPadding: padding + (mirrored ? 0 : listView._ringRoom)
                bottomPadding: padding + listView._ringRoom
            }

            Connections {
                target: listView.Window.window

                function onActiveFocusItemChanged() {
                    listView._followFocus();
                }
            }

            Timer {
                id: contentHeightFloorSettle

                interval: Motion.fade
                onTriggered: {
                    listView._contentHeightFloor = 0;
                    listView.clampScroll();
                }
            }

            NavList {
                id: navList

                objectName: "sidebarNavList"
                x: listView._ringRoom
                y: listView._ringRoom
                width: listView.width - 2 * listView._ringRoom
                model: root._navEntries
                current: root.controller ? root.controller.currentPageId : ""
                filter: root.searchText
                compact: root.compact
                onPicked: id => {
                    if (root.controller)
                        root.controller.currentPageId = id;
                }
                onScopeChanged: {
                    listView.releaseContentHeightFloor();
                    listView._cutRow = null;
                    listView._revealPending = true;
                    if (navList.shownScope === navList.scope)
                        Qt.callLater(listView.reveal);
                }
                onShownScopeChanged: {
                    if (listView._revealPending && navList.shownScope === navList.scope)
                        Qt.callLater(listView.reveal);
                }
                onCurrentItemChanged: {
                    if (listView._revealPending)
                        Qt.callLater(listView.reveal);
                }
                onImplicitHeightChanged: {
                    if (listView._contentHeightFloor > 0) {
                        if (navList.implicitHeight >= listView._contentHeightFloor)
                            listView.releaseContentHeightFloor();
                        else
                            contentHeightFloorSettle.restart();
                    }
                    Qt.callLater(listView.reveal);
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: Metrics.lineWidth
            color: Theme.line
            visible: footerLoader.visible && footerLoader.item !== null && footerLoader.item.implicitHeight > 0
        }

        Loader {
            id: footerLoader

            readonly property bool _consumerIsCompactAware: item ? item.hasOwnProperty("compact") : false

            objectName: "sidebarFooterLoader"
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            Layout.preferredHeight: item ? item.implicitHeight : 0
            active: root.footerContent !== null
            visible: active && (!root.compact || _consumerIsCompactAware)
            sourceComponent: root.footerContent
            onLoaded: {
                PhosphorLoaderHelpers.bindItemWidthToLoader(footerLoader);
                PhosphorLoaderHelpers.injectIfAssignable(footerLoader.item, "compact", root.compact);
            }

            Connections {
                target: root

                function onCompactChanged() {
                    if (footerLoader.item)
                        PhosphorLoaderHelpers.injectIfAssignable(footerLoader.item, "compact", root.compact);
                }
            }
        }
    }
}

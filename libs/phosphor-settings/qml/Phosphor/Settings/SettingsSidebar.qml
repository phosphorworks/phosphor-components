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
    readonly property string currentParentId: navList.scope === "" ? "" : (root._scopeKeyToPageId[navList.scope] ?? navList.scope)
    readonly property var navModel: root._navEntries

    property var _navEntries: []
    property var _scopeKeyToPageId: ({})
    property var _pageIdToScopeKey: ({})
    property var _categoryIdToTitle: ({})
    property bool _initialScopeSynced: false
    property int _toggleTick: 0

    readonly property PhosphorControl.PageToggle _scopeToggle: {
        void root._toggleTick;
        if (!root.controller || root.currentParentId === "")
            return null;
        return root.controller.pageToggle(root.currentParentId);
    }

    function _firstDescendantId(entries): string {
        if (!entries)
            return "";
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            if (entry.id !== undefined && String(entry.id).length > 0)
                return String(entry.id);
            if (entry.children !== undefined) {
                const nested = _firstDescendantId(entry.children);
                if (nested.length > 0)
                    return nested;
            }
        }
        return "";
    }

    function _resolveVirtualDrillId(entry): string {
        if (!root.controller)
            return "";
        const title = String(entry.text ?? "");
        const leafId = _firstDescendantId(entry.children);
        if (leafId.length === 0)
            return "";
        const chain = root.controller.parentChainFor(leafId);
        let fallback = "";
        for (let i = chain.length - 1; i >= 0; --i) {
            const ancId = String(chain[i]);
            const data = root.controller.registry.pageData(ancId);
            if (!data || !data.id)
                continue;
            if (String(data.title ?? "") === title) {
                if (data.hasQmlSource === false)
                    return ancId;
                if (fallback.length === 0)
                    fallback = ancId;
            }
        }
        return fallback;
    }

    function _collectNavMaps(entries, scopeMap, reverseScopeMap, categoryMap): void {
        if (!entries)
            return;
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            if (entry.children !== undefined) {
                if (entry.drill === true) {
                    const key = entry.id !== undefined ? String(entry.id) : String(entry.text ?? "");
                    const pageId = entry.id !== undefined && String(entry.id).length > 0 ? String(entry.id) : root._resolveVirtualDrillId(entry);
                    if (key.length > 0 && pageId.length > 0) {
                        scopeMap[key] = pageId;
                        reverseScopeMap[pageId] = key;
                    }
                } else if (entry.id !== undefined && String(entry.id).length > 0) {
                    categoryMap[String(entry.id)] = String(entry.text ?? "");
                }
                _collectNavMaps(entry.children, scopeMap, reverseScopeMap, categoryMap);
            }
        }
    }

    function _findDrillScopeForPage(entries, pageId: string, activeDrillKey: string) {
        if (!entries)
            return null;
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            const isDrill = entry.drill === true && entry.children !== undefined;
            const entryKey = entry.id !== undefined ? String(entry.id) : String(entry.text ?? "");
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

    function _findDrillKey(entries, parentId: string, parentTitle: string): string {
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            if (entry.drill === true && entry.children !== undefined) {
                const key = entry.id !== undefined ? String(entry.id) : String(entry.text ?? "");
                if (key === parentId || (parentTitle.length > 0 && entry.text === parentTitle))
                    return key;
            }
            if (entry.children !== undefined) {
                const nested = _findDrillKey(entry.children, parentId, parentTitle);
                if (nested.length > 0)
                    return nested;
            }
        }
        return "";
    }

    function _hasDrillKey(entries, key: string): bool {
        if (key === "")
            return false;
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            if (entry.drill === true && entry.children !== undefined) {
                const entryKey = entry.id !== undefined ? String(entry.id) : String(entry.text ?? "");
                if (entryKey === key)
                    return true;
            }
            if (entry.children !== undefined && _hasDrillKey(entry.children, key))
                return true;
        }
        return false;
    }

    function drillInto(parentId: string): void {
        if (root.flattenTree || parentId === "")
            return;
        const mapped = root._pageIdToScopeKey[parentId] ?? "";
        if (mapped.length > 0) {
            navList.enter(mapped);
            return;
        }
        const data = root.controller ? root.controller.registry.pageData(parentId) : null;
        const title = data && data.title ? String(data.title) : "";
        const resolved = root._findDrillKey(root._navEntries, parentId, title);
        if (resolved.length > 0)
            navList.enter(resolved);
    }

    function drillOut(): void {
        if (root.flattenTree)
            return;
        navList.leave();
    }

    function toggleCategory(id: string): void {
        if (id === "")
            return;
        let key = root._categoryIdToTitle[id] ?? "";
        if (key === "" && root.controller) {
            const data = root.controller.registry.pageData(id);
            if (data && data.title)
                key = String(data.title);
        }
        navList.toggle(key !== "" ? key : id);
    }

    function _refreshNavModel(preserveScroll = false): void {
        if (preserveScroll && root._initialScopeSynced)
            listView.holdContentHeight();
        const next = rowBuilder.navModel(root.flattenTree, root.flatTitleOverrides, root.badgeCounts);
        const scopeMap = {};
        const reverseScopeMap = {};
        const categoryMap = {};
        root._collectNavMaps(next, scopeMap, reverseScopeMap, categoryMap);
        root._scopeKeyToPageId = scopeMap;
        root._pageIdToScopeKey = reverseScopeMap;
        root._categoryIdToTitle = categoryMap;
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

            property bool _revealPending: true
            property real _contentHeightFloor: 0

            function holdContentHeight(): void {
                if (_revealPending)
                    return;
                const currentHeight = Math.max(contentHeight, navList.implicitHeight);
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
                _revealPending = true;
                Qt.callLater(listView.reveal);
            }

            function reveal(): void {
                if (!_revealPending) {
                    clampScroll();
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
                const maxY = contentHeight - height;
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
                const top = row.mapToItem(navList, 0, 0).y;
                if (top < contentY + Metrics.space24)
                    contentY = Math.min(maxY, Math.max(0, top - Metrics.space24));
                else if (top + row.height > contentY + height - Metrics.space24)
                    contentY = Math.min(maxY, top + row.height - height + Metrics.space24);
                else if (contentY > maxY)
                    contentY = maxY;
                _revealPending = false;
            }

            objectName: "sidebarFlickable"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: Metrics.space8
            Layout.rightMargin: Metrics.space8
            Layout.topMargin: searchField.visible ? 0 : Metrics.space8
            Layout.bottomMargin: Metrics.space8
            contentWidth: width
            contentHeight: Math.max(navList.implicitHeight, listView._contentHeightFloor)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            onHeightChanged: Qt.callLater(listView.reveal)

            T.ScrollBar.vertical: Style.ScrollBar {}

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
                width: listView.width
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

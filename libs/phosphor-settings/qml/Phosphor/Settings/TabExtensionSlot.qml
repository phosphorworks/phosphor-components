// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Phosphor.Design
import Phosphor.Style as Style
import org.phosphor.control as PhosphorControl
import "LoaderHelpers.js" as PhosphorLoaderHelpers

// Tabbed container combining optional built-in tabs with module-contributed
// extension tabs via TabExtensionModel. Uses Style.TabBar and Style.TabButton
// and wraps extension bodies in ExtensionFrame.
ColumnLayout {
    id: root

    required property PhosphorControl.ApplicationController settingsApp
    required property string pageId
    property string slot: "tabs"
    property var builtInTabs: []
    property bool hideTabBarWhenSingle: false
    property bool showFrameCaption: false
    property string currentTabId: ""
    readonly property int count: tabModel.count
    readonly property int extensionCount: tabModel.extensionCount
    readonly property int shownCount: root._shownCount
    readonly property int currentIndex: root._currentIndex
    readonly property bool tabBarVisible: root.shownCount > (root.hideTabBarWhenSingle ? 1 : 0)
    readonly property PhosphorControl.TabExtensionModel model: tabModel

    property int _shownCount: 0
    property int _currentIndex: -1
    property var _shownByTabId: ({})
    property bool _complete: false
    property bool _syncing: false
    property bool _pendingFocusRestore: false

    signal tabActivated(string tabId)

    function selectTab(tabId: string): bool {
        if (tabId.length === 0)
            return false;
        let targetPane = null;
        let hasEnabledShownTab = false;
        for (let i = 0; i < paneRepeater.count; ++i) {
            const pane = paneRepeater.itemAt(i);
            if (pane === null || !pane.tabShown)
                continue;
            if (pane.tabEnabled)
                hasEnabledShownTab = true;
            if (pane.tabId === tabId)
                targetPane = pane;
        }
        if (targetPane === null)
            return false;
        if (!targetPane.tabEnabled && hasEnabledShownTab)
            return false;
        const changed = root.currentTabId !== tabId;
        if (changed) {
            root.currentTabId = tabId;
            root.tabActivated(tabId);
        }
        return true;
    }

    function activateTabForItem(item: Item): bool {
        if (!item)
            return false;
        for (let p = item; p !== null && p !== root; p = p.parent) {
            if (p.parent !== root)
                continue;
            for (let i = 0; i < paneRepeater.count; ++i) {
                const pane = paneRepeater.itemAt(i);
                if (pane === p)
                    return pane.tabShown ? root.selectTab(pane.tabId) : false;
            }
        }
        return false;
    }

    function _syncTabs() {
        if (!root._complete || root._syncing)
            return;
        root._syncing = true;

        let focusedTabId = "";
        let focusedButtonDisabled = false;
        for (let i = 0; i < buttonRepeater.count; ++i) {
            const btn = buttonRepeater.itemAt(i);
            if (btn !== null && btn.activeFocus) {
                focusedTabId = btn.tabId;
                focusedButtonDisabled = !btn.enabled;
                break;
            }
        }

        const shownMap = {};
        const enabledMap = {};
        let shown = 0;
        let activeIndex = -1;
        let activeDisabledIndex = -1;
        let seenCurrentInRepeater = false;
        let firstShownIndex = -1;
        let firstShownId = "";
        let firstEnabledIndex = -1;
        let firstEnabledId = "";
        let allReady = paneRepeater.count === tabModel.count;

        for (let i = 0; i < paneRepeater.count; ++i) {
            const pane = paneRepeater.itemAt(i);
            if (pane === null || !pane._complete)
                allReady = false;
            if (pane === null)
                continue;
            const rowIndex = pane.index;
            const isShown = pane.tabShown === true;
            shownMap[pane.tabId] = isShown;
            enabledMap[pane.tabId] = pane.tabEnabled === true;
            if (pane.tabId === root.currentTabId)
                seenCurrentInRepeater = true;
            if (!isShown)
                continue;
            ++shown;
            if (firstShownIndex < 0 || rowIndex < firstShownIndex) {
                firstShownIndex = rowIndex;
                firstShownId = pane.tabId;
            }
            if (pane.tabEnabled && (firstEnabledIndex < 0 || rowIndex < firstEnabledIndex)) {
                firstEnabledIndex = rowIndex;
                firstEnabledId = pane.tabId;
            }
            if (pane.tabId === root.currentTabId) {
                if (pane.tabEnabled)
                    activeIndex = rowIndex;
                else
                    activeDisabledIndex = rowIndex;
            }
        }

        // A page that loads asynchronously gets its panes in any order. The first tab is known when each pane is there.
        const waitingForCurrentPane = !allReady || (root.currentTabId.length > 0 && tabModel.hasTab(root.currentTabId) && !seenCurrentInRepeater);

        root._shownByTabId = shownMap;
        root._shownCount = shown;

        if (activeIndex >= 0) {
            root._currentIndex = activeIndex;
        } else if (waitingForCurrentPane) {
            root._currentIndex = -1;
        } else if (firstEnabledIndex >= 0) {
            root._currentIndex = firstEnabledIndex;
            root.currentTabId = firstEnabledId;
        } else if (activeDisabledIndex >= 0) {
            root._currentIndex = activeDisabledIndex;
        } else if (firstShownIndex >= 0) {
            root._currentIndex = firstShownIndex;
            root.currentTabId = firstShownId;
        } else {
            root._currentIndex = -1;
            if (root.currentTabId.length > 0)
                root.currentTabId = "";
        }

        root._syncTabBarIndex();
        if (root._currentIndex >= 0 && tabBar.currentIndex !== root._currentIndex)
            Qt.callLater(root._syncTabBarIndex);

        const focusLost = root._pendingFocusRestore || (focusedTabId.length > 0 && (shownMap[focusedTabId] !== true || enabledMap[focusedTabId] !== true || focusedButtonDisabled || !root.tabBarVisible));
        if (focusLost && !waitingForCurrentPane) {
            root._pendingFocusRestore = false;
            let restored = false;
            if (root.tabBarVisible && root.currentTabId.length > 0) {
                for (let i = 0; i < buttonRepeater.count; ++i) {
                    const fallbackButton = buttonRepeater.itemAt(i);
                    if (fallbackButton !== null && fallbackButton.tabId === root.currentTabId && fallbackButton.visible && fallbackButton.enabled) {
                        fallbackButton.forceActiveFocus(Qt.TabFocusReason);
                        restored = true;
                        break;
                    }
                }
            }
            if (!restored && root.currentTabId.length > 0) {
                for (let i = 0; i < paneRepeater.count; ++i) {
                    const activePane = paneRepeater.itemAt(i);
                    if (activePane !== null && activePane.tabId === root.currentTabId && activePane.visible) {
                        activePane.forceActiveFocus(Qt.TabFocusReason);
                        restored = true;
                        break;
                    }
                }
            }
            if (!restored && root.visible)
                root.forceActiveFocus(Qt.TabFocusReason);
            for (let i = 0; i < buttonRepeater.count; ++i) {
                const btn = buttonRepeater.itemAt(i);
                if (btn !== null && !btn.activeFocus)
                    btn._hadActiveFocus = false;
            }
        }

        root._syncing = false;
    }

    function _syncTabBarIndex(): void {
        if (root._currentIndex >= 0 && root._currentIndex < tabBar.count && tabBar.currentIndex !== root._currentIndex)
            tabBar.currentIndex = root._currentIndex;
    }

    function _moveFocus(fromIndex: int, delta: int) {
        const total = buttonRepeater.count;
        if (total <= 0)
            return;
        const reason = delta < 0 ? Qt.BacktabFocusReason : Qt.TabFocusReason;
        for (let step = 1; step <= total; ++step) {
            const candidate = (fromIndex + delta * step + total * step) % total;
            const button = buttonRepeater.itemAt(candidate);
            if (button !== null && button.visible && button.enabled) {
                button.forceActiveFocus(reason);
                root.selectTab(button.tabId);
                return;
            }
        }
    }

    function _focusEdge(fromStart: bool) {
        const total = buttonRepeater.count;
        const reason = fromStart ? Qt.TabFocusReason : Qt.BacktabFocusReason;
        for (let step = 0; step < total; ++step) {
            const candidate = fromStart ? step : (total - 1 - step);
            const button = buttonRepeater.itemAt(candidate);
            if (button !== null && button.visible && button.enabled) {
                button.forceActiveFocus(reason);
                root.selectTab(button.tabId);
                return;
            }
        }
    }

    visible: root.shownCount > 0
    spacing: Metrics.space16
    onCurrentTabIdChanged: root._syncTabs()
    onTabBarVisibleChanged: {
        if (!root._complete || root._syncing || root.tabBarVisible)
            return;
        let hadButtonFocus = false;
        for (let i = 0; i < buttonRepeater.count; ++i) {
            const btn = buttonRepeater.itemAt(i);
            if (btn !== null && (btn.activeFocus || btn._hadActiveFocus)) {
                btn._hadActiveFocus = false;
                hadButtonFocus = true;
            }
        }
        if (hadButtonFocus) {
            root._pendingFocusRestore = true;
            root._syncTabs();
        }
    }
    Component.onCompleted: {
        root._complete = true;
        root._syncTabs();
    }

    PhosphorControl.TabExtensionModel {
        id: tabModel

        settingsApp: root.settingsApp
        pageId: root.pageId
        slot: root.slot
        builtInTabs: root.builtInTabs
    }

    ColumnLayout {
        id: tabBarContainer

        objectName: "tab-extension-bar"
        Layout.fillWidth: true
        visible: root.tabBarVisible
        spacing: Metrics.space8

        Style.TabBar {
            id: tabBar

            Layout.fillWidth: true
            Accessible.role: Accessible.PageTabList
            Accessible.name: root.Accessible.name.length > 0 ? root.Accessible.name : qsTr("Tabs")
            onCountChanged: Qt.callLater(root._syncTabBarIndex)

            Repeater {
                id: buttonRepeater

                model: tabModel
                onItemAdded: Qt.callLater(root._syncTabBarIndex)
                onItemRemoved: (index, item) => {
                    if (item !== null && (item.activeFocus || item._hadActiveFocus)) {
                        root._pendingFocusRestore = true;
                        Qt.callLater(root._syncTabs);
                    } else {
                        Qt.callLater(root._syncTabBarIndex);
                    }
                }

                delegate: Style.TabButton {
                    id: tabButton

                    required property int index
                    required property string tabId
                    required property string title
                    required property string iconName
                    required property bool tabEnabled

                    property bool _hadActiveFocus: false

                    objectName: "tab-extension-button:" + tabButton.tabId
                    visible: root._shownByTabId[tabButton.tabId] === true
                    width: visible ? implicitWidth : 0
                    enabled: tabButton.tabEnabled
                    text: tabButton.title
                    icon.name: tabButton.iconName
                    checked: root.currentTabId === tabButton.tabId
                    Accessible.role: Accessible.PageTab
                    Accessible.name: tabButton.title
                    Accessible.checked: tabButton.checked
                    Accessible.selectable: true
                    Accessible.selected: tabButton.checked

                    onActiveFocusChanged: {
                        if (tabButton.activeFocus) {
                            tabButton._hadActiveFocus = true;
                        } else if (tabButton.enabled && tabButton.visible && tabButton.parent !== null) {
                            tabButton._hadActiveFocus = false;
                        }
                    }
                    onVisibleChanged: {
                        if (tabButton.visible && !tabButton.activeFocus)
                            tabButton._hadActiveFocus = false;
                    }
                    onEnabledChanged: {
                        if (!tabButton.enabled && tabButton._hadActiveFocus) {
                            tabButton._hadActiveFocus = false;
                            root._pendingFocusRestore = true;
                            Qt.callLater(root._syncTabs);
                        } else if (tabButton.enabled && !tabButton.activeFocus) {
                            tabButton._hadActiveFocus = false;
                        }
                    }
                    onClicked: root.selectTab(tabButton.tabId)
                    Keys.onLeftPressed: root._moveFocus(tabButton.index, tabBar.LayoutMirroring.enabled ? 1 : -1)
                    Keys.onRightPressed: root._moveFocus(tabButton.index, tabBar.LayoutMirroring.enabled ? -1 : 1)
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Home) {
                            root._focusEdge(true);
                            event.accepted = true;
                        } else if (event.key === Qt.Key_End) {
                            root._focusEdge(false);
                            event.accepted = true;
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: Metrics.lineWidth
            color: Theme.line
        }
    }

    Repeater {
        id: paneRepeater

        model: tabModel
        onItemAdded: root._syncTabs()
        onItemRemoved: root._syncTabs()

        delegate: ColumnLayout {
            id: pane

            required property int index
            required property string tabId
            required property string title
            required property string iconName
            required property bool isExtension
            required property url qmlSource
            required property Component tabComponent
            required property var initialProperties
            required property bool tabVisible
            required property bool tabEnabled
            required property string extensionId
            required property string moduleName
            required property string modulePageId
            required property QtObject domain
            required property bool failed
            required property bool moduleFailed
            required property bool disabledAfterCrash
            required property string error

            readonly property bool tabShown: pane.isExtension ? (pane.tabVisible && (extensionLoader.item === null || extensionLoader.item.shown)) : pane.tabVisible
            readonly property bool isActive: pane.tabShown && root.currentTabId === pane.tabId

            property bool _complete: false

            function _applyBuiltInProperties() {
                if (!builtInLoader.item)
                    return;
                PhosphorLoaderHelpers.injectIfAssignable(builtInLoader.item, "settingsApp", root.settingsApp);
                if (pane.tabComponent && pane.initialProperties) {
                    const keys = Object.keys(pane.initialProperties);
                    for (let i = 0; i < keys.length; ++i)
                        PhosphorLoaderHelpers.injectIfAssignable(builtInLoader.item, keys[i], pane.initialProperties[keys[i]]);
                }
            }

            function _loadBuiltIn() {
                if (pane.isExtension) {
                    builtInLoader.source = "";
                    builtInLoader.sourceComponent = null;
                    return;
                }
                if (pane.tabComponent) {
                    builtInLoader.source = "";
                    if (builtInLoader.sourceComponent === pane.tabComponent && builtInLoader.item)
                        pane._applyBuiltInProperties();
                    else
                        builtInLoader.sourceComponent = pane.tabComponent;
                } else if (pane.qmlSource.toString().length > 0) {
                    builtInLoader.sourceComponent = null;
                    builtInLoader.setSource(pane.qmlSource, pane.initialProperties ? pane.initialProperties : ({}));
                } else {
                    builtInLoader.source = "";
                    builtInLoader.sourceComponent = null;
                }
            }

            function _scheduleBuiltInLoad() {
                if (pane._complete)
                    builtInReloadTimer.restart();
            }

            objectName: "tab-extension-pane:" + pane.tabId
            Layout.fillWidth: true
            visible: pane.isActive
            spacing: 0
            Accessible.role: Accessible.Pane
            Accessible.name: pane.title

            onIndexChanged: root._syncTabs()
            onTabShownChanged: root._syncTabs()
            onTabEnabledChanged: root._syncTabs()
            onIsExtensionChanged: pane._scheduleBuiltInLoad()
            onQmlSourceChanged: pane._scheduleBuiltInLoad()
            onTabComponentChanged: pane._scheduleBuiltInLoad()
            onInitialPropertiesChanged: pane._scheduleBuiltInLoad()
            Component.onCompleted: {
                pane._complete = true;
                if (!pane.isExtension)
                    pane._loadBuiltIn();
                root._syncTabs();
            }

            Timer {
                id: builtInReloadTimer

                interval: 0
                onTriggered: pane._loadBuiltIn()
            }

            Loader {
                id: builtInLoader

                objectName: "tab-extension-builtin-loader"
                active: !pane.isExtension
                visible: !pane.isExtension && builtInLoader.status === Loader.Ready
                Layout.fillWidth: true
                Layout.preferredHeight: builtInLoader.item ? builtInLoader.item.implicitHeight : 0

                onLoaded: {
                    PhosphorLoaderHelpers.bindItemWidthToLoader(builtInLoader);
                    pane._applyBuiltInProperties();
                }
            }

            Connections {
                target: root

                function onSettingsAppChanged() {
                    if (!pane.isExtension && builtInLoader.item)
                        PhosphorLoaderHelpers.injectIfAssignable(builtInLoader.item, "settingsApp", root.settingsApp);
                }
            }

            Loader {
                id: extensionLoader

                objectName: "tab-extension-frame-loader"
                active: pane.isExtension
                visible: pane.isExtension
                Layout.fillWidth: true
                Layout.preferredHeight: extensionLoader.item ? extensionLoader.item.implicitHeight : 0

                sourceComponent: Component {
                    ExtensionFrame {
                        width: extensionLoader.width
                        extensionId: pane.extensionId
                        moduleName: pane.moduleName
                        modulePageId: pane.modulePageId
                        qmlSource: pane.qmlSource
                        domain: pane.domain
                        failed: pane.failed
                        moduleFailed: pane.moduleFailed
                        disabledAfterCrash: pane.disabledAfterCrash
                        error: pane.error
                        settingsApp: root.settingsApp
                        showCaption: root.showFrameCaption
                    }
                }
            }
        }
    }

    Connections {
        target: tabModel

        function onRowsMoved() {
            root._syncTabs();
        }
    }
}

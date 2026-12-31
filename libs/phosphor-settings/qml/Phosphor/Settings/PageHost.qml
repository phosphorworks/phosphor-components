// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Phosphor.Design
import org.phosphor.control as PhosphorControl
import "LoaderHelpers.js" as PhosphorLoaderHelpers

// Hosts the QML page for ApplicationController.currentPageId with a lazy-build
// instance cache, passesContext injection, revealAnchor() dispatch, top and
// bottom ExtensionSlots, Fade transitions, and Spinner / EmptyState overlays.
Item {
    id: root

    required property PhosphorControl.ApplicationController controller
    // The margin at each side but the top one. The top of a page is as far from the title as the design has it: a section
    // is 20 below the title, and tabs are 12 below it. The title bar and SettingsFlickable have 12 of that.
    property real contentMargins: Metrics.pageMargin

    property int _registryRevision: 0
    property string _loadingPageId: ""
    property string _unavailablePageId: ""

    readonly property var _currentEntry: {
        void root._registryRevision;
        if (!root.controller || root.controller.currentPageId === "")
            return null;
        return root.controller.registry.pageData(root.controller.currentPageId);
    }

    function _cachePage(id: string): void {
        if (id === "")
            return;
        for (let i = 0; i < cacheModel.count; ++i) {
            if (cacheModel.get(i).pageId === id)
                return;
        }
        cacheModel.append({
            "pageId": id
        });
    }

    function _reportIncubating(id: string, incubating: bool): void {
        if (incubating)
            root._loadingPageId = id;
        else if (root._loadingPageId === id)
            root._loadingPageId = "";
    }

    function _reportUnavailable(id: string, unavailable: bool): void {
        if (unavailable)
            root._unavailablePageId = id;
        else if (root._unavailablePageId === id)
            root._unavailablePageId = "";
    }

    function _refreshPage(id: string): void {
        root._registryRevision++;
        if (!root.controller)
            return;
        const pageController = root.controller.registry.controller(id);
        for (let i = 0; i < cacheModel.count; ++i) {
            if (cacheModel.get(i).pageId !== id)
                continue;
            const ld = pageRepeater.itemAt(i) as Loader;
            if (ld && ld.item)
                PhosphorLoaderHelpers.injectIfAssignable(ld.item, "controller", pageController);
            return;
        }
    }

    Component.onCompleted: {
        if (root.controller)
            root._cachePage(root.controller.currentPageId);
    }

    ListModel {
        id: cacheModel
    }

    Connections {
        target: root.controller

        function onCurrentPageIdChanged() {
            if (root.controller)
                root._cachePage(root.controller.currentPageId);
        }
    }

    Connections {
        target: root.controller ? root.controller.registry : null

        function onPageBound(id: string) {
            root._refreshPage(id);
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.contentMargins
        anchors.topMargin: 0
        spacing: Metrics.gapLoose

        ExtensionSlot {
            Layout.fillWidth: true
            Layout.topMargin: Metrics.space12
            settingsApp: root.controller
            pageId: root.controller ? root.controller.currentPageId : ""
            slot: "top"
        }

        Item {
            id: pageArea

            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater {
                id: pageRepeater

                model: cacheModel

                delegate: Loader {
                    id: pageLoader

                    required property string pageId
                    readonly property bool isCurrent: root.controller !== null && root.controller.currentPageId === pageLoader.pageId
                    property bool _everCurrent: false
                    readonly property bool isIncubating: pageLoader.isCurrent && pageLoader.status === Loader.Loading
                    readonly property bool isUnavailable: pageLoader.isCurrent && (pageLoader.status === Loader.Error || pageLoader._refused)
                    readonly property var _entry: {
                        void root._registryRevision;
                        return root.controller ? root.controller.registry.pageData(pageLoader.pageId) : null;
                    }
                    property string _loadedUrl: ""
                    property bool _refused: false

                    function _maybeReveal(): void {
                        if (!pageLoader.item || !pageLoader.isCurrent || pageLoader.status !== Loader.Ready || !root.controller)
                            return;
                        // qmllint disable missing-property
                        if (typeof pageLoader.item.revealAnchor !== "function")
                            return;
                        const anchor = root.controller.takePendingAnchor(pageLoader.pageId);
                        if (anchor.length > 0)
                            pageLoader.item.revealAnchor(anchor);
                        // qmllint enable missing-property
                    }

                    function _load(): void {
                        const entry = pageLoader._entry;
                        if (!entry)
                            return;
                        const url = String(entry.qmlSource ?? "");
                        if (url === pageLoader._loadedUrl)
                            return;
                        if (url !== "" && entry.passesContext) {
                            const pageController = root.controller.registry.controller(pageLoader.pageId);
                            if (!pageController) {
                                if (!pageLoader._refused)
                                    console.warn("PageHost: page", pageLoader.pageId, "passes context but has no controller, so it is created once it is bound to one");
                                pageLoader._refused = true;
                                pageLoader._loadedUrl = "";
                                pageLoader.source = "";
                                return;
                            }
                            pageLoader._refused = false;
                            pageLoader._loadedUrl = url;
                            pageLoader.setSource(url, {
                                "controller": pageController,
                                "settingsApp": root.controller
                            });
                            return;
                        }
                        pageLoader._refused = false;
                        pageLoader._loadedUrl = url;
                        pageLoader.source = url;
                    }

                    anchors.fill: pageLoader.isCurrent ? parent : undefined
                    anchors.topMargin: (pageLoader.item as SettingsFlickable)?.startsWithTabs ? 0 : Metrics.space8
                    asynchronous: true
                    active: pageLoader.isCurrent || pageLoader._everCurrent
                    visible: pageLoader.isCurrent
                    enabled: pageLoader.isCurrent
                    opacity: 0

                    onIsIncubatingChanged: root._reportIncubating(pageLoader.pageId, pageLoader.isIncubating)
                    onIsUnavailableChanged: root._reportUnavailable(pageLoader.pageId, pageLoader.isUnavailable)
                    on_EntryChanged: pageLoader._load()

                    Component.onCompleted: {
                        if (pageLoader.isCurrent)
                            pageLoader._everCurrent = true;
                        pageLoader._load();
                    }

                    onIsCurrentChanged: {
                        if (pageLoader.isCurrent) {
                            pageLoader._everCurrent = true;
                            if (pageLoader.status === Loader.Ready) {
                                pageFadeIn.restart();
                                pageLoader._maybeReveal();
                            }
                        } else {
                            pageFadeIn.stop();
                            pageLoader.opacity = 0;
                        }
                    }

                    Fade {
                        id: pageFadeIn

                        target: pageLoader
                        property: "opacity"
                        from: 0
                        to: 1
                    }

                    onLoaded: {
                        if (!pageLoader.item || !root.controller)
                            return;
                        const pageController = root.controller.registry.controller(pageLoader.pageId);
                        PhosphorLoaderHelpers.injectIfAssignable(pageLoader.item, "controller", pageController);
                        PhosphorLoaderHelpers.injectIfAssignable(pageLoader.item, "settingsApp", root.controller);

                        if (pageLoader.isCurrent) {
                            pageFadeIn.restart();
                            pageLoader._maybeReveal();
                        }
                    }

                    Connections {
                        target: root.controller

                        function onPendingAnchorChanged() {
                            pageLoader._maybeReveal();
                        }
                    }
                }
            }

            Item {
                id: loadingOverlay

                property bool _pastGrace: false
                readonly property bool _loading: root._loadingPageId !== ""

                objectName: "page-host-loading"
                anchors.fill: parent
                z: 1
                visible: _loading && _pastGrace
                opacity: visible ? 1 : 0

                on_LoadingChanged: {
                    if (_loading) {
                        graceTimer.restart();
                    } else {
                        graceTimer.stop();
                        _pastGrace = false;
                    }
                }

                Component.onCompleted: {
                    if (_loading)
                        graceTimer.restart();
                }

                Behavior on opacity {
                    Fade {}
                }

                Timer {
                    id: graceTimer

                    interval: 200
                    onTriggered: loadingOverlay._pastGrace = true
                }

                Spinner {
                    anchors.centerIn: parent
                    size: 24
                    Accessible.role: Accessible.Indicator
                    Accessible.name: qsTr("Loading")
                }
            }

            EmptyState {
                objectName: "page-host-select-page"
                anchors.centerIn: parent
                width: Math.min(parent.width, Metrics.readingWidth)
                z: 1
                visible: root._currentEntry === null || !root._currentEntry.hasQmlSource
                iconName: "tune"
                text: qsTr("Select a page from the sidebar")
            }

            EmptyState {
                objectName: "page-host-page-unavailable"
                anchors.centerIn: parent
                width: Math.min(parent.width, Metrics.readingWidth)
                z: 1
                visible: root._unavailablePageId !== ""
                iconName: "warning"
                text: qsTr("This page could not be shown")
            }
        }

        ExtensionSlot {
            Layout.fillWidth: true
            settingsApp: root.controller
            pageId: root.controller ? root.controller.currentPageId : ""
            slot: "bottom"
        }
    }
}

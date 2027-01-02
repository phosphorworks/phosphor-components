// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Phosphor.Design
import Phosphor.Style as Style
import org.phosphor.control as PhosphorControl
import "LoaderHelpers.js" as PhosphorLoaderHelpers

// Top-level Kirigami-free settings application window built on
// Style.ApplicationWindow and Phosphor.Design. Wires ApplicationController to
// SettingsSidebar, SettingsBreadcrumbs, Notice banners, PageHost,
// UnsavedChangesFooter, Toast notifications, DiscardChangesDialog, async close
// confirmation, and keyboard/mouse history navigation.
Style.ApplicationWindow {
    id: root

    required property PhosphorControl.ApplicationController controller
    property alias headerExtras: headerExtrasLoader.sourceComponent
    property alias headerTrailing: headerTrailingLoader.sourceComponent
    property alias breadcrumbTrailing: breadcrumbsBar.trailing
    property alias sidebar: sidebarItem
    property alias sidebarHeader: sidebarItem.headerContent
    property alias sidebarFooter: sidebarItem.footerContent
    property alias closeDialog: discardDialog
    property alias windowOverlay: overlayLayer.data
    property string unsavedChangesMessage: ""
    property bool closePromptShowsApply: false
    property bool sidebarCompact: width < 760
    property bool navigationShortcutsEnabled: true
    property bool showHistoryButtons: true
    property string hostStatusMessage: ""
    property string hostStatusActionText: qsTr("Start")
    readonly property bool historyInputHeld: root._historyHolds.length > 0

    property list<QtObject> _historyHolds
    readonly property bool _historyInputEnabled: root.navigationShortcutsEnabled && !root.historyInputHeld
    readonly property bool _canGoBack: pageHostItem.currentTask !== "" || (root.controller !== null && root.controller.canGoBack)

    signal applyOnCloseFailed(var dirtyPageIds, var errors)
    signal discardOnCloseFailed(var errors)
    signal noticeActionTriggered(QtObject notice)
    signal hostStatusActionRequested

    function holdHistoryInput(owner: QtObject): void {
        const holds = root._historyHolds.filter(o => o !== null && o !== owner);
        if (owner !== null)
            holds.push(owner);
        root._historyHolds = holds;
    }

    function releaseHistoryInput(owner: QtObject): void {
        root._historyHolds = root._historyHolds.filter(o => o !== null && o !== owner);
    }

    // Back goes from the task of a page to the page, and then to the page before it.
    function _goBack(): void {
        if (pageHostItem.currentTask !== "")
            pageHostItem.endTask(true);
        else
            root.controller.goBack();
    }

    function collectDirtyPageIds() {
        return root.controller ? root.controller.dirtyPageIds() : [];
    }

    function showPassiveNotification(text, duration) {
        if (!text || String(text).length === 0)
            return;
        passiveToast.duration = duration !== undefined && duration >= 0 ? duration : 4000;
        passiveToast.show(String(text));
    }

    width: 1040
    height: 760
    minimumWidth: 520
    minimumHeight: 420
    title: qsTr("Settings")
    color: Theme.surface

    onClosing: function (close) {
        if (closeFlow.forceClosing) {
            closeFlow.forceClosing = false;
            return;
        }
        if (closeFlow.waitingApply || closeFlow.waitingDiscard || (root.controller && (root.controller.applying || root.controller.discarding))) {
            close.accepted = false;
            return;
        }
        if (root.controller && root.controller.dirty) {
            close.accepted = false;
            if (!discardDialog.visible)
                discardDialog.open();
        }
    }

    QtObject {
        id: closeFlow

        property bool waitingApply: false
        property bool waitingDiscard: false
        property bool forceClosing: false
    }

    DiscardChangesDialog {
        id: discardDialog

        objectName: "windowDiscardDialog"
        applyAvailable: root.closePromptShowsApply
        onDiscardConfirmed: {
            if (!root.controller || closeFlow.waitingApply || closeFlow.waitingDiscard || root.controller.applying || root.controller.discarding)
                return;
            closeFlow.waitingDiscard = true;
            root.controller.discardAllAsync();
        }
        onApplyConfirmed: {
            if (!root.controller || closeFlow.waitingApply || closeFlow.waitingDiscard || root.controller.applying || root.controller.discarding)
                return;
            closeFlow.waitingApply = true;
            root.controller.applyAllAsync();
        }
    }

    Connections {
        target: root.controller

        function onApplyAllComplete(ok, errors) {
            if (!closeFlow.waitingApply)
                return;
            closeFlow.waitingApply = false;
            if (!ok || root.controller.dirty) {
                const dirtyIds = root.collectDirtyPageIds();
                root.applyOnCloseFailed(dirtyIds, errors);
                return;
            }
            closeFlow.forceClosing = true;
            Qt.callLater(root.close);
        }

        function onNotificationRequested(text) {
            root.showPassiveNotification(text);
        }

        function onDiscardAllComplete(ok, errors) {
            if (!closeFlow.waitingDiscard)
                return;
            closeFlow.waitingDiscard = false;
            if (!ok && errors && errors.length > 0)
                root.discardOnCloseFailed(errors);
            closeFlow.forceClosing = true;
            Qt.callLater(root.close);
        }
    }

    FocusScope {
        id: rootScope

        anchors.fill: parent
        focus: true

        Keys.onShortcutOverride: event => {
            if (!root._historyInputEnabled || !root.controller)
                return;
            if ((event.matches(StandardKey.Back) && root._canGoBack) || (event.matches(StandardKey.Forward) && root.controller.canGoForward))
                event.accepted = true;
        }
        Keys.onPressed: event => {
            if (!root._historyInputEnabled || !root.controller)
                return;
            if (event.matches(StandardKey.Back) && root._canGoBack) {
                root._goBack();
                event.accepted = true;
            } else if (event.matches(StandardKey.Forward) && root.controller.canGoForward) {
                root.controller.goForward();
                event.accepted = true;
            }
        }

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.BackButton | Qt.ForwardButton
            onPressed: function (mouse) {
                if (!root._historyInputEnabled || !root.controller)
                    return;
                if (mouse.button === Qt.BackButton)
                    root._goBack();
                else if (mouse.button === Qt.ForwardButton)
                    root.controller.goForward();
            }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Optional full-width header band (headerExtras + module headerControls + headerTrailing).
            Rectangle {
                id: headerBand

                readonly property bool _hasVisibleExtras: headerExtrasLoader.item !== null && headerExtrasLoader.item.visible
                readonly property bool _hasVisibleTrailing: headerTrailingGroup.implicitHeight > 0

                Layout.fillWidth: true
                implicitHeight: (headerBand._hasVisibleExtras || headerBand._hasVisibleTrailing) ? headerExtrasRow.implicitHeight + Metrics.space16 : 0
                visible: headerExtrasLoader.item !== null || headerTrailingLoader.item !== null || headerControlsModel.count > 0
                color: Theme.sidebar

                RowLayout {
                    id: headerExtrasRow

                    readonly property real _trailingWidth: headerTrailingGroup.implicitWidth

                    anchors.fill: parent
                    anchors.leftMargin: Metrics.pad
                    anchors.rightMargin: Metrics.pad
                    anchors.topMargin: Metrics.space8
                    anchors.bottomMargin: Metrics.space8
                    spacing: 0

                    Item {
                        Layout.preferredWidth: headerBand._hasVisibleExtras ? Math.max(0, Math.min(headerExtrasRow._trailingWidth, headerExtrasRow.width - headerExtrasLoader.Layout.preferredWidth - headerExtrasRow._trailingWidth)) : 0
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Loader {
                        id: headerExtrasLoader

                        Layout.alignment: Qt.AlignVCenter
                        Layout.preferredWidth: (item !== null && item.visible) ? item.implicitWidth : 0
                        Layout.preferredHeight: (item !== null && item.visible) ? item.implicitHeight : 0
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        id: headerTrailingGroup

                        property var _controlById: ({})
                        property int _layoutRevision: 0

                        function syncHeaderControls(): void {
                            const list = root.controller ? root.controller.headerControls : [];
                            const nextById = {};
                            const nextIds = [];
                            for (let i = 0; i < list.length; ++i) {
                                const entry = list[i];
                                if (!entry || !entry.id)
                                    continue;
                                const id = String(entry.id);
                                nextById[id] = entry;
                                nextIds.push(id);
                            }
                            _controlById = nextById;
                            for (let i = headerControlsModel.count - 1; i >= 0; --i) {
                                const rowId = headerControlsModel.get(i).controlId;
                                if (!Object.prototype.hasOwnProperty.call(nextById, rowId))
                                    headerControlsModel.remove(i, 1);
                            }
                            for (let i = 0; i < nextIds.length; ++i) {
                                const targetId = nextIds[i];
                                if (i < headerControlsModel.count && headerControlsModel.get(i).controlId === targetId)
                                    continue;
                                let existing = -1;
                                for (let j = i + 1; j < headerControlsModel.count; ++j) {
                                    if (headerControlsModel.get(j).controlId === targetId) {
                                        existing = j;
                                        break;
                                    }
                                }
                                if (existing >= 0) {
                                    headerControlsModel.move(existing, i, 1);
                                } else {
                                    headerControlsModel.insert(i, {
                                        "controlId": targetId
                                    });
                                }
                            }
                            _layoutRevision += 1;
                        }

                        function hasVisibleControlBefore(limit: int): bool {
                            void _layoutRevision;
                            const n = Math.min(limit, moduleHeaderControlsRepeater.count);
                            for (let i = 0; i < n; ++i) {
                                const delegateItem = moduleHeaderControlsRepeater.itemAt(i);
                                if (delegateItem && delegateItem._hasVisibleContent)
                                    return true;
                            }
                            return false;
                        }

                        Layout.alignment: Qt.AlignVCenter
                        spacing: 0
                        Component.onCompleted: syncHeaderControls()

                        ListModel {
                            id: headerControlsModel
                        }

                        Connections {
                            target: root.controller

                            function onHeaderControlsChanged(): void {
                                headerTrailingGroup.syncHeaderControls();
                            }
                        }

                        Repeater {
                            id: moduleHeaderControlsRepeater

                            model: headerControlsModel
                            onItemAdded: headerTrailingGroup._layoutRevision += 1
                            onItemRemoved: headerTrailingGroup._layoutRevision += 1

                            delegate: Loader {
                                id: controlLoader

                                required property string controlId
                                required property int index

                                readonly property bool _hasVisibleContent: item !== null && item.visible && item.implicitWidth > 0
                                property string _loadedSource: ""
                                property QtObject _loadedObject: null
                                property bool _loadedHasObject: false

                                function _loadControl(): void {
                                    const entry = headerTrailingGroup._controlById[controlId];
                                    if (!entry || !entry.qmlSource) {
                                        _loadedSource = "";
                                        _loadedObject = null;
                                        _loadedHasObject = false;
                                        source = "";
                                        return;
                                    }
                                    const nextSource = entry.qmlSource.toString();
                                    const nextObject = entry.object ?? null;
                                    const nextHasObject = entry.hasObject === true;
                                    if (nextHasObject && nextObject === null) {
                                        _loadedSource = "";
                                        _loadedObject = null;
                                        _loadedHasObject = false;
                                        source = "";
                                        return;
                                    }
                                    if (nextSource === _loadedSource && nextObject === _loadedObject && nextHasObject === _loadedHasObject)
                                        return;
                                    _loadedSource = nextSource;
                                    _loadedObject = nextObject;
                                    _loadedHasObject = nextHasObject;
                                    if (nextSource.length === 0) {
                                        source = "";
                                        return;
                                    }
                                    if (nextHasObject) {
                                        setSource(entry.qmlSource, {
                                            "headerObject": nextObject
                                        });
                                    } else {
                                        setSource(entry.qmlSource);
                                    }
                                }

                                objectName: "moduleHeaderControl"
                                Layout.alignment: Qt.AlignVCenter
                                Layout.leftMargin: (controlLoader._hasVisibleContent && headerTrailingGroup.hasVisibleControlBefore(controlLoader.index)) ? Metrics.gap : 0
                                Layout.preferredWidth: (item !== null && item.visible) ? item.implicitWidth : 0
                                Layout.preferredHeight: (item !== null && item.visible) ? item.implicitHeight : 0
                                Component.onCompleted: _loadControl()
                                onControlIdChanged: _loadControl()
                                onLoaded: {
                                    if (!controlLoader._loadedHasObject)
                                        PhosphorLoaderHelpers.injectIfAssignable(item, "headerObject", null);
                                    PhosphorLoaderHelpers.injectIfAssignable(item, "settingsApp", root.controller);
                                }
                            }
                        }

                        Loader {
                            id: headerTrailingLoader

                            Layout.alignment: Qt.AlignVCenter
                            Layout.leftMargin: (item !== null && item.visible && item.implicitWidth > 0 && headerTrailingGroup.hasVisibleControlBefore(moduleHeaderControlsRepeater.count)) ? Metrics.gap : 0
                            Layout.preferredWidth: (item !== null && item.visible) ? item.implicitWidth : 0
                            Layout.preferredHeight: (item !== null && item.visible) ? item.implicitHeight : 0
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: Metrics.lineWidth
                color: Theme.line
                visible: headerBand.visible && headerBand.implicitHeight > 0
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                SettingsSidebar {
                    id: sidebarItem

                    property bool _ready: false
                    property real targetWidth: root.sidebarCompact ? Metrics.navRowHeight + Metrics.space12 + 2 * Metrics.space8 : Metrics.sidebarWidth

                    Component.onCompleted: _ready = true
                    Layout.fillHeight: true
                    Layout.preferredWidth: Math.max(0, targetWidth)
                    Layout.minimumWidth: Math.max(0, targetWidth)
                    Layout.maximumWidth: Math.max(0, targetWidth)
                    controller: root.controller
                    compact: root.sidebarCompact

                    Behavior on targetWidth {
                        enabled: sidebarItem._ready

                        FlowSpring {
                            epsilon: 0.05
                        }
                    }
                }

                Rectangle {
                    Layout.fillHeight: true
                    implicitWidth: Metrics.lineWidth
                    color: Theme.line
                }

                ColumnLayout {
                    id: contentColumn

                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    spacing: 0

                    SettingsBreadcrumbs {
                        id: breadcrumbsBar

                        objectName: "windowBreadcrumbs"
                        Layout.fillWidth: true
                        Layout.leftMargin: Metrics.pageMargin
                        Layout.rightMargin: Metrics.pageMargin
                        Layout.topMargin: Metrics.space12
                        Layout.bottomMargin: Metrics.space8
                        controller: root.controller
                        flattenTree: sidebarItem.flattenTree
                        flatTitleOverrides: sidebarItem.flatTitleOverrides
                        showHistoryButtons: root.showHistoryButtons
                        task: pageHostItem.currentTask
                        onTaskLeft: pageHostItem.endTask(true)
                    }

                    InlineMessage {
                        id: hostStatusBanner

                        objectName: "hostStatusNotice"
                        Layout.fillWidth: true
                        Layout.leftMargin: Metrics.pageMargin
                        Layout.rightMargin: Metrics.pageMargin
                        Layout.topMargin: Metrics.space4
                        visible: root.hostStatusMessage.length > 0
                        kind: "info"
                        text: root.hostStatusMessage

                        PushButton {
                            objectName: "hostStatusActionButton"
                            visible: root.hostStatusActionText.length > 0
                            text: root.hostStatusActionText
                            onClicked: root.hostStatusActionRequested()
                        }
                    }

                    Repeater {
                        model: root.controller ? root.controller.notices : []

                        delegate: InlineMessage {
                            id: noticeBanner

                            required property PhosphorControl.Notice modelData
                            readonly property string _actionText: (modelData !== null && modelData.hasOwnProperty("actionText") && modelData.actionText) ? String(modelData.actionText) : ""

                            objectName: "notice"
                            Layout.fillWidth: true
                            Layout.leftMargin: Metrics.pageMargin
                            Layout.rightMargin: Metrics.pageMargin
                            Layout.topMargin: Metrics.space4
                            visible: modelData !== null && modelData.text.length > 0
                            text: {
                                if (modelData === null)
                                    return "";
                                return modelData.detail.length > 0 ? modelData.text + "\n" + modelData.detail : modelData.text;
                            }
                            kind: {
                                if (modelData === null)
                                    return "info";
                                switch (modelData.severity) {
                                case PhosphorControl.Notice.Error:
                                    return "error";
                                case PhosphorControl.Notice.Warning:
                                    return "warning";
                                default:
                                    return "info";
                                }
                            }

                            PushButton {
                                visible: noticeBanner._actionText.length > 0
                                text: noticeBanner._actionText
                                onClicked: {
                                    if (noticeBanner.modelData !== null && typeof noticeBanner.modelData.triggerAction === "function")
                                        noticeBanner.modelData.triggerAction();
                                    root.noticeActionTriggered(noticeBanner.modelData);
                                }
                            }
                        }
                    }

                    PageHost {
                        id: pageHostItem

                        readonly property bool _isBelowMessage: root.hostStatusMessage.length > 0 || (root.controller?.notices ?? []).some(notice => notice !== null && notice.text.length > 0)

                        objectName: "windowPageHost"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        // A page is as far from a message as from its title.
                        Layout.topMargin: _isBelowMessage ? Metrics.space8 : 0
                        controller: root.controller
                    }

                    UnsavedChangesFooter {
                        id: footerBar

                        objectName: "windowUnsavedFooter"
                        Layout.fillWidth: true
                        controller: root.controller
                        message: root.unsavedChangesMessage
                    }
                }
            }
        }

        Toast {
            id: passiveToast

            objectName: "passiveNotificationToast"
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: footerBar.height + Metrics.space16
            z: 50
        }

        Item {
            id: overlayLayer

            anchors.fill: parent
            z: 100
        }
    }
}

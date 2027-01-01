// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Layouts
import Phosphor.Design
import org.phosphor.control as PhosphorControl
import "LoaderHelpers.js" as PhosphorLoaderHelpers
import "SearchAnchorHelpers.js" as SearchAnchors

// One section another module adds to a page, as ExtensionSlot lists it.
// Preserves the exact objectName contract (`module-extension:<id>`,
// `module-extension-caption`, `module-extension-section`,
// `module-extension-error`, `module-extension-reason`,
// `module-extension-open-module`) and search-anchor registration.
// The caption shows only in a fault state when `showCaption` is true.
// It stays hidden when the section loads normally.
ColumnLayout {
    id: root

    required property string extensionId
    required property string moduleName
    required property string modulePageId
    required property url qmlSource
    required property QtObject domain
    required property bool failed
    required property bool moduleFailed
    required property bool disabledAfterCrash
    required property string error
    required property PhosphorControl.ApplicationController settingsApp
    // The text of the button to `modulePageId`, for a page of the app. A page of the module has a text of its own.
    property string modulePageAction: ""
    property bool showCaption: true

    readonly property bool shown: root._hasFault || sectionLoader.item === null || sectionLoader.item.sectionShown !== false
    readonly property bool _qmlFailed: !root.failed && sectionLoader.status === Loader.Error
    readonly property bool _domainGone: !root.failed && root.domain === null
    readonly property bool _hasFault: root.failed || root._qmlFailed || root._domainGone

    property bool _complete: false
    property Item _anchorRegistry: null
    property string _registeredAnchor: ""

    function _registerSearchAnchor() {
        if (root._anchorRegistry !== null || root.extensionId.length === 0)
            return;
        for (let p = root.parent; p; p = p.parent) {
            if (typeof p.registerSearchAnchor === "function") {
                p.registerSearchAnchor(root.extensionId, root);
                root._anchorRegistry = p;
                root._registeredAnchor = root.extensionId;
                return;
            }
        }
    }

    function _unregisterSearchAnchor() {
        SearchAnchors.unregisterAnchor(root._anchorRegistry, root._registeredAnchor, root);
        root._anchorRegistry = null;
        root._registeredAnchor = "";
    }

    function _load() {
        if (root.failed || root.domain === null) {
            sectionLoader.source = "";
            return;
        }
        sectionLoader.setSource(root.qmlSource, {
            "domain": root.domain
        });
    }

    function _scheduleLoad() {
        if (root._complete)
            reloadTimer.restart();
    }

    objectName: "module-extension:" + root.extensionId
    visible: root.shown
    spacing: Metrics.space8
    Component.onCompleted: {
        root._complete = true;
        root._load();
        Qt.callLater(root._registerSearchAnchor);
    }
    Component.onDestruction: root._unregisterSearchAnchor()
    onFailedChanged: root._scheduleLoad()
    onQmlSourceChanged: root._scheduleLoad()
    onDomainChanged: root._scheduleLoad()

    Timer {
        id: reloadTimer

        interval: 0
        onTriggered: root._load()
    }

    Text {
        objectName: "module-extension-caption"
        Layout.fillWidth: true
        visible: root.showCaption && root._hasFault
        text: qsTr("From %1").arg(root.moduleName)
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: Theme.muted
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textLabel
        font.weight: Metrics.weightBody
    }

    Loader {
        id: sectionLoader

        objectName: "module-extension-section"
        Layout.fillWidth: true
        Layout.preferredHeight: item ? item.implicitHeight : 0
        visible: !root.failed && !root._domainGone && sectionLoader.status === Loader.Ready
        onLoaded: {
            PhosphorLoaderHelpers.bindItemWidthToLoader(sectionLoader);
            PhosphorLoaderHelpers.injectIfAssignable(sectionLoader.item, "settingsApp", root.settingsApp);
        }
    }

    InlineMessage {
        id: errorCard

        objectName: "module-extension-error"
        Layout.fillWidth: true
        visible: root._hasFault
        kind: root.disabledAfterCrash ? "warning" : "error"
        text: {
            if (root.disabledAfterCrash)
                return qsTr("This section is turned off because %1 closed unexpectedly the last time it loaded the module it comes from.").arg(Qt.application.displayName || qsTr("the settings host"));
            if (root.moduleFailed)
                return qsTr("This section could not be shown because the module it comes from did not load.");
            if (root._qmlFailed)
                return qsTr("This section could not be shown because its QML did not load.");
            return qsTr("This section could not be shown.");
        }

        PushButton {
            objectName: "module-extension-open-module"
            visible: root.moduleFailed && root.modulePageId.length > 0
            text: root.modulePageAction.length > 0 ? root.modulePageAction : qsTr("Open module page")
            onClicked: {
                if (root.settingsApp)
                    root.settingsApp.currentPageId = root.modulePageId;
            }
        }
    }

    TextEdit {
        objectName: "module-extension-reason"
        Layout.fillWidth: true
        Layout.preferredWidth: 0
        visible: root.failed && !root.disabledAfterCrash && root.error.length > 0
        readOnly: true
        selectByMouse: true
        text: root.error
        textFormat: TextEdit.PlainText
        wrapMode: TextEdit.Wrap
        color: Theme.muted
        selectionColor: Theme.tint(Theme.accent, 0.45)
        selectedTextColor: Theme.text
        font.family: Metrics.fontMono
        font.pixelSize: Metrics.textLabel
        font.weight: Metrics.weightBody
        activeFocusOnTab: true
        Accessible.name: qsTr("Technical details")
    }
}

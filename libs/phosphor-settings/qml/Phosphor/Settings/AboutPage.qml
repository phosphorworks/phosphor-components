// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design
import org.phosphor.control as PhosphorControl
import "LoaderHelpers.js" as PhosphorLoaderHelpers

// Standard About page built on Phosphor.Design primitives: app icon, title and
// version chip, Modules section fed by ModuleHost.moduleSummaries, external
// links group, and system info group.
SettingsFlickable {
    id: root

    property string appName: Qt.application.displayName
    property string appIcon: "phosphor"
    property string appVersion: Qt.application.version
    property string description: ""
    property string copyright: ""
    property string license: ""
    property string qtVersion: ""
    property string desktopInfo: ""
    property string docsUrl: ""
    property string sourceUrl: ""
    property string issueUrl: ""
    property string communityUrl: ""
    property bool showWhatsNew: false
    property bool hasUnseenReleases: false
    // The row Credits. The page has no text for it: the app shows its credits at creditsRequested.
    property bool showCredits: false
    property var unseenModuleIds: []
    property PhosphorControl.ModuleHost moduleHost: null
    property var moduleSummaries: moduleHost ? moduleHost.moduleSummaries : []
    property Component topContent: null
    property alias extraContent: extraColumn.data
    property bool openLinksExternally: true

    signal whatsNewRequested
    signal creditsRequested
    signal retryModuleRequested(string moduleId)
    signal linkActivated(string kind, string url)

    function isSafeExternalUrl(rawUrl: string): bool {
        const raw = String(rawUrl ?? "");
        if (/[\u0000-\u001f\u007f]/.test(raw))
            return false;
        const trimmed = raw.trim();
        if (trimmed.length === 0 || /\s/.test(trimmed))
            return false;
        return /^https?:\/\/[^/\s?#]+/i.test(trimmed);
    }

    function _isModuleUnseen(moduleId: string): bool {
        const list = root.unseenModuleIds;
        if (!list || typeof list === "string" || typeof list.length !== "number")
            return false;
        for (let i = 0; i < list.length; ++i) {
            if (String(list[i]) === moduleId)
                return true;
        }
        return false;
    }

    function _retryModule(moduleId: string): void {
        if (root.moduleHost)
            root.moduleHost.retryModule(moduleId);
        root.retryModuleRequested(moduleId);
    }

    function _openLink(kind: string, rawUrl: string): void {
        if (!root.isSafeExternalUrl(rawUrl))
            return;
        const trimmed = rawUrl.trim();
        root.linkActivated(kind, trimmed);
        if (root.openLinksExternally)
            Qt.openUrlExternally(trimmed);
    }

    readonly property var _modules: {
        const list = root.moduleSummaries;
        if (!list || typeof list === "string" || typeof list.length !== "number")
            return [];
        const out = [];
        for (let i = 0; i < list.length; ++i) {
            const item = list[i];
            if (item && typeof item === "object")
                out.push(item);
        }
        return out;
    }

    readonly property var _links: {
        const out = [];
        if (root.showWhatsNew) {
            out.push({
                "kind": "whatsNew",
                "text": qsTr("What's new"),
                "action": qsTr("Read"),
                "url": "",
                "badge": root.hasUnseenReleases
            });
        }
        if (root.isSafeExternalUrl(root.docsUrl)) {
            out.push({
                "kind": "docs",
                "text": qsTr("Documentation"),
                "action": qsTr("Open"),
                "url": root.docsUrl.trim(),
                "badge": false
            });
        }
        if (root.isSafeExternalUrl(root.sourceUrl)) {
            out.push({
                "kind": "source",
                "text": qsTr("Source code"),
                "action": qsTr("Open"),
                "url": root.sourceUrl.trim(),
                "badge": false
            });
        }
        if (root.isSafeExternalUrl(root.issueUrl)) {
            out.push({
                "kind": "issue",
                "text": qsTr("Report a problem"),
                "action": qsTr("Make a report"),
                "url": root.issueUrl.trim(),
                "badge": false
            });
        }
        if (root.isSafeExternalUrl(root.communityUrl)) {
            out.push({
                "kind": "community",
                "text": qsTr("Community"),
                "action": qsTr("Open"),
                "url": root.communityUrl.trim(),
                "badge": false
            });
        }
        if (root.showCredits) {
            out.push({
                "kind": "credits",
                "text": qsTr("Credits"),
                "action": qsTr("Read"),
                "url": "",
                "badge": false
            });
        }
        return out;
    }

    readonly property var _systemRows: {
        const out = [];
        if (root.license.length > 0) {
            out.push({
                "id": "license",
                "text": qsTr("License"),
                "value": root.license
            });
        }
        if (root.qtVersion.length > 0) {
            out.push({
                "id": "qt",
                "text": qsTr("Qt"),
                "value": root.qtVersion
            });
        }
        if (root.desktopInfo.length > 0) {
            out.push({
                "id": "desktop",
                "text": qsTr("Desktop"),
                "value": root.desktopInfo
            });
        }
        if (root.copyright.length > 0) {
            out.push({
                "id": "copyright",
                "text": qsTr("Copyright"),
                "value": root.copyright
            });
        }
        return out;
    }

    implicitWidth: Metrics.pageWidth
    implicitHeight: contentColumn.implicitHeight + Metrics.space24
    contentWidth: width
    naturalContentHeight: contentColumn.implicitHeight + Metrics.space24

    Column {
        id: contentColumn

        width: Math.min(root.width, Metrics.pageWidth)
        spacing: Metrics.gapSection

        Loader {
            id: topLoader

            width: parent.width
            height: item ? item.implicitHeight : 0
            active: root.topContent !== null
            visible: active
            sourceComponent: root.topContent
            onLoaded: PhosphorLoaderHelpers.bindItemWidthToLoader(topLoader)
        }

        Column {
            width: parent.width
            spacing: Metrics.gapLoose

            Row {
                spacing: Metrics.space16

                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.appIcon.length > 0
                    name: root.appIcon
                    size: 56
                    color: Theme.accent
                }

                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Metrics.space6

                    Text {
                        objectName: "aboutAppName"
                        visible: root.appName.length > 0
                        text: root.appName
                        textFormat: Text.PlainText
                        color: Theme.text
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textTitle
                        font.weight: Metrics.weightStrong
                        Accessible.role: Accessible.Heading
                        Accessible.name: text
                    }

                    Chip {
                        objectName: "aboutAppVersion"
                        visible: root.appVersion.length > 0
                        text: root.appVersion
                    }
                }
            }

            Text {
                width: parent.width
                visible: root.description.length > 0
                text: root.description
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightBody
            }
        }

        SettingSection {
            objectName: "aboutModulesSection"
            width: parent.width
            visible: root._modules.length > 0
            text: qsTr("Modules")

            SettingGroup {
                width: parent.width

                Repeater {
                    model: root._modules

                    SettingRow {
                        id: moduleRow

                        required property var modelData
                        readonly property string moduleId: String(modelData.id ?? "")
                        readonly property string moduleTitle: String(modelData.name ?? modelData.id ?? "")
                        readonly property string moduleState: String(modelData.state ?? "available")
                        readonly property bool isStopped: moduleState === "stopped"
                        readonly property bool isRefused: moduleState === "refused"
                        readonly property bool isFailed: moduleState === "failed"
                        readonly property bool isFaulty: isStopped || isRefused || isFailed

                        objectName: "aboutModuleRow:" + moduleRow.moduleId
                        text: moduleRow.moduleTitle

                        Row {
                            spacing: Metrics.space8

                            Chip {
                                objectName: "aboutModuleChip:" + moduleRow.moduleId
                                anchors.verticalCenter: parent.verticalCenter
                                visible: moduleRow.isFaulty
                                text: moduleRow.isStopped ? qsTr("Stopped at the last start") : moduleRow.isRefused ? qsTr("Incompatible version") : qsTr("Failed to load")
                                tone: moduleRow.isRefused ? "warning" : "danger"
                            }

                            PushButton {
                                objectName: "aboutModuleRetry:" + moduleRow.moduleId
                                anchors.verticalCenter: parent.verticalCenter
                                visible: (moduleRow.isStopped || moduleRow.isFailed) && moduleRow.modelData.canRetry === true
                                text: qsTr("Try again")
                                Accessible.name: qsTr("Try %1 again").arg(moduleRow.moduleTitle)
                                onClicked: root._retryModule(moduleRow.moduleId)
                            }

                            Badge {
                                objectName: "aboutModuleBadge:" + moduleRow.moduleId
                                anchors.verticalCenter: parent.verticalCenter
                                visible: !moduleRow.isFaulty && root._isModuleUnseen(moduleRow.moduleId)
                            }

                            Text {
                                objectName: "aboutModuleVersion:" + moduleRow.moduleId
                                anchors.verticalCenter: parent.verticalCenter
                                visible: !moduleRow.isFaulty && String(moduleRow.modelData.version ?? "").length > 0
                                text: String(moduleRow.modelData.version ?? "")
                                textFormat: Text.PlainText
                                color: Theme.muted
                                font.family: Metrics.fontMono
                                font.pixelSize: Metrics.textLabel
                                font.weight: Metrics.weightBody
                            }
                        }
                    }
                }
            }
        }

        SettingGroup {
            objectName: "aboutLinksGroup"
            width: parent.width
            visible: root._links.length > 0

            Repeater {
                model: root._links

                SettingRow {
                    id: linkRow

                    required property var modelData

                    objectName: "aboutLinkRow:" + modelData.kind
                    text: modelData.text

                    Row {
                        spacing: Metrics.space10

                        Badge {
                            objectName: "aboutLinkBadge:" + linkRow.modelData.kind
                            anchors.verticalCenter: parent.verticalCenter
                            visible: linkRow.modelData.badge === true
                        }

                        PushButton {
                            objectName: "aboutLinkButton:" + linkRow.modelData.kind
                            text: linkRow.modelData.action
                            Accessible.name: linkRow.modelData.text
                            onClicked: {
                                if (linkRow.modelData.kind === "whatsNew")
                                    root.whatsNewRequested();
                                else if (linkRow.modelData.kind === "credits")
                                    root.creditsRequested();
                                else
                                    root._openLink(linkRow.modelData.kind, linkRow.modelData.url);
                            }
                        }
                    }
                }
            }
        }

        SettingGroup {
            objectName: "aboutSystemGroup"
            width: parent.width
            visible: root._systemRows.length > 0

            Repeater {
                model: root._systemRows

                SettingRow {
                    id: sysRow

                    required property var modelData

                    objectName: "aboutSystemRow:" + modelData.id
                    text: modelData.text

                    Text {
                        width: sysRow.width > 0 ? Math.min(implicitWidth, Math.max(120, sysRow.width * 0.55)) : implicitWidth
                        text: sysRow.modelData.value
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: Theme.muted
                        font.family: Metrics.fontMono
                        font.pixelSize: Metrics.textLabel
                        font.weight: Metrics.weightBody
                    }
                }
            }
        }

        Column {
            id: extraColumn

            width: parent.width
            visible: children.length > 0
            spacing: Metrics.gapLoose
        }
    }
}

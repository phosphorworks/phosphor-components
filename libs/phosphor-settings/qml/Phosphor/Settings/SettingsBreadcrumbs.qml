// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Phosphor.Design
import Phosphor.Style as Style
import org.phosphor.control as PhosphorControl

// Breadcrumb title bar for the current settings page: `Parent /` (muted,
// clickable) + `Current Page` (strong), with optional Back/Forward history
// buttons and a trailing component slot. While the page shows a `task`, the
// trail is `Current Page /` + `Task`, and the page and Back give `taskLeft`.
RowLayout {
    id: root

    required property PhosphorControl.ApplicationController controller
    property real maxSegmentWidth: 280
    property bool flattenTree: false
    property var flatTitleOverrides: ({})
    property bool showHistoryButtons: true
    property Component trailing: null
    property string task: ""

    property int _registryTick: 0

    readonly property var segments: {
        const pages = root._pages;
        if (root.task === "" || pages.length === 0)
            return pages;
        const page = pages[pages.length - 1];
        return [page,
            {
                "id": "",
                "title": root.task,
                "fullTitle": page.title + ", " + root.task
            }
        ];
    }

    readonly property var _pages: {
        void root._registryTick;
        if (!root.controller)
            return [];
        if (root.flattenTree) {
            if (!titleResolver.registry)
                return [];
            const leaf = titleResolver.flatPageData(root.controller.currentPageId, root.flatTitleOverrides);
            if (!leaf || !leaf.id)
                return [];
            return [leaf];
        }
        if (!root.controller.registry)
            return [];
        const out = [];
        let id = root.controller.currentPageId;
        while (id) {
            const data = root.controller.registry.pageData(id);
            if (!data || !data.id)
                break;
            out.unshift(data);
            id = data.parentId;
        }
        return out;
    }

    signal taskLeft

    function _bumpRegistryTick(): void {
        root._registryTick = root._registryTick + 1;
    }

    spacing: Metrics.space8

    PhosphorControl.SidebarRows {
        id: titleResolver

        registry: root.controller ? root.controller.registry : null
    }

    Connections {
        target: root.controller ? root.controller.registry : null

        function onPageRegistered() {
            Qt.callLater(root._bumpRegistryTick);
        }

        function onPageBound() {
            Qt.callLater(root._bumpRegistryTick);
        }

        function onVisibleSetChanged() {
            root._bumpRegistryTick();
        }
    }

    Row {
        id: historyButtons

        Layout.alignment: Qt.AlignVCenter
        visible: root.showHistoryButtons
        spacing: Metrics.space4

        IconButton {
            id: backButton

            objectName: "breadcrumbBackButton"
            iconName: "chevronLeft"
            text: qsTr("Back")
            enabled: root.task !== "" || (root.controller !== null && root.controller.canGoBack)
            onClicked: {
                if (root.task !== "")
                    root.taskLeft();
                else if (root.controller)
                    root.controller.goBack();
            }

            Style.ToolTip {
                parent: backButton
                visible: backButton.hovered && backButton.enabled
                text: backButton.text
            }
        }

        IconButton {
            id: forwardButton

            objectName: "breadcrumbForwardButton"
            iconName: "chevronRight"
            text: qsTr("Forward")
            enabled: root.controller !== null && root.controller.canGoForward
            onClicked: if (root.controller)
                root.controller.goForward()

            Style.ToolTip {
                parent: forwardButton
                visible: forwardButton.hovered && forwardButton.enabled
                text: forwardButton.text
            }
        }
    }

    Repeater {
        model: root.segments

        delegate: RowLayout {
            id: segmentRow

            required property int index
            required property var modelData
            readonly property bool isLast: index === root.segments.length - 1
            readonly property string targetId: {
                void root._registryTick;
                if (isLast || !root.controller)
                    return "";
                if (root.task !== "" || modelData.hasQmlSource)
                    return modelData.id;
                return root.controller.registry.firstVisibleLeafId(modelData.id);
            }
            readonly property bool clickable: targetId.length > 0

            Layout.minimumWidth: 0
            spacing: Metrics.space8

            T.AbstractButton {
                id: ancestorButton

                Keys.forwardTo: HeldKeys

                objectName: !segmentRow.isLast ? "breadcrumbSegment:" + segmentRow.modelData.id : ""
                visible: !segmentRow.isLast
                Layout.alignment: Qt.AlignVCenter
                Layout.minimumWidth: 0
                Layout.maximumWidth: root.maxSegmentWidth
                implicitWidth: Math.min(ancestorLabel.implicitWidth, root.maxSegmentWidth)
                implicitHeight: Math.max(Metrics.lineTitle, ancestorLabel.implicitHeight)
                enabled: segmentRow.clickable
                hoverEnabled: segmentRow.clickable
                focusPolicy: segmentRow.clickable ? Qt.TabFocus : Qt.NoFocus
                Accessible.role: segmentRow.clickable ? Accessible.Link : Accessible.StaticText
                Accessible.name: segmentRow.modelData.title
                onClicked: {
                    if (root.task !== "")
                        root.taskLeft();
                    else if (segmentRow.clickable && root.controller)
                        root.controller.currentPageId = segmentRow.targetId;
                }

                contentItem: Text {
                    id: ancestorLabel

                    text: segmentRow.modelData.title
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    verticalAlignment: Text.AlignVCenter
                    color: segmentRow.clickable && (ancestorButton.hovered || ancestorButton.activeFocus) ? Theme.text : Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textTitle
                    font.weight: Metrics.weightBody

                    Behavior on color {
                        Tint {}
                    }
                }

                background: Item {
                    FocusRing {
                        target: ancestorButton
                        around: Metrics.radiusInner
                    }
                }
            }

            Text {
                Layout.alignment: Qt.AlignVCenter
                visible: !segmentRow.isLast
                text: "/"
                textFormat: Text.PlainText
                color: Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textTitle
                font.weight: Metrics.weightBody
                Accessible.ignored: true
            }

            Text {
                objectName: segmentRow.isLast ? "breadcrumbCurrent" : ""
                Layout.alignment: Qt.AlignVCenter
                Layout.minimumWidth: 0
                Layout.maximumWidth: root.maxSegmentWidth
                visible: segmentRow.isLast
                text: segmentRow.modelData.title
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Theme.text
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textTitle
                font.weight: Metrics.weightStrong
                Accessible.role: Accessible.Heading
                Accessible.name: segmentRow.modelData.fullTitle ?? text
            }
        }
    }

    Item {
        Layout.fillWidth: true
    }

    Loader {
        id: trailingLoader

        objectName: "breadcrumbTrailingLoader"
        Layout.alignment: Qt.AlignVCenter
        Layout.preferredWidth: (item !== null && item.visible) ? item.implicitWidth : 0
        Layout.preferredHeight: (item !== null && item.visible) ? item.implicitHeight : 0
        sourceComponent: root.trailing
    }
}

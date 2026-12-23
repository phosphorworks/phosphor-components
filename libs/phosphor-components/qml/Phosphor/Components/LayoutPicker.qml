// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Templates as T
import Phosphor.Design as Design

/**
 * Data-driven layout picker button and popup built on Phosphor.Design and
 * LayoutThumbnail.
 *
 * Accepts a plain layouts array of { id, name/displayName, zones, category,
 * aspectRatioClass, autoAssign, zoneCount, ... }, optional leading Default and
 * explicit None rows, category ordering/labels, and optional thumbnail previews.
 * Emits layoutSelected(layoutId) when the user chooses an entry.
 */
Item {
    id: root

    /// Layout descriptors: [{ id, name, displayName, zones, category, ... }].
    property var layouts: []
    /// Currently selected layout ID ("" matches the Default/None row when enabled).
    property string currentLayoutId: ""
    /// Optional layout ID that the Default row resolves to for preview/subtitle.
    property string resolvedDefaultId: ""
    /// Show a LayoutThumbnail and subtitle in each popup row.
    property bool showPreview: false
    /// Show a leading default/none row carrying value "".
    property bool showNoneOption: true
    property string noneText: qsTr("Default", "@item:inlistbox")
    /// Show a second leading row carrying a non-empty explicitNoneValue token.
    property bool showExplicitNoneOption: false
    property string explicitNoneText: qsTr("None", "@item:inlistbox")
    property string explicitNoneValue: "none"
    /// Optional category filter (-1 shows all categories).
    property int layoutFilter: -1
    /// Ordering of categories in the popup list.
    property var categoryOrder: [0, 1, 2]
    /// Optional map from category value (string or int key) to section header text.
    property var categoryLabels: ({})
    property bool globalAutoAssign: false
    property string placeholderText: qsTr("Select layout", "@action:button")
    property string accessibleName: qsTr("Layout picker", "@label")

    /// Emitted when the user picks an entry ("" for Default, explicitNoneValue
    /// for explicit None, or a layout's id).
    signal layoutSelected(string layoutId)

    readonly property bool popupOpen: popup.visible

    function _layoutName(layout) {
        if (!layout)
            return "";
        if (layout.displayName !== undefined && String(layout.displayName).length > 0)
            return String(layout.displayName);
        if (layout.name !== undefined && String(layout.name).length > 0)
            return String(layout.name);
        return String(layout.id || "");
    }

    function _layoutCategory(layout) {
        if (!layout)
            return -1;
        if (layout.category !== undefined)
            return layout.category;
        if (layout.isScrollingTemplate === true)
            return 2;
        if (layout.isAutotile === true)
            return 1;
        return 0;
    }

    function _findLayout(id) {
        if (!id || !root.layouts)
            return null;
        for (let i = 0; i < root.layouts.length; ++i) {
            if (root.layouts[i] && String(root.layouts[i].id) === String(id))
                return root.layouts[i];
        }
        return null;
    }

    function _categoryRank(cat) {
        const order = root.categoryOrder || [];
        for (let i = 0; i < order.length; ++i) {
            if (String(order[i]) === String(cat))
                return i;
        }
        return order.length + (typeof cat === "number" ? cat : 999);
    }

    function _categoryHeader(cat) {
        if (!root.categoryLabels)
            return "";
        let label = root.categoryLabels[cat];
        if (label === undefined)
            label = root.categoryLabels[String(cat)];
        return label !== undefined && label !== null ? String(label) : "";
    }

    /// Flat list of selectable entries in display order.
    readonly property var entries: {
        const out = [];
        if (root.showNoneOption) {
            const resolved = root._findLayout(root.resolvedDefaultId);
            out.push({
                "id": "",
                "text": root.noneText,
                "layout": resolved,
                "category": resolved ? root._layoutCategory(resolved) : -1,
                "isDefaultOption": true,
                "isExplicitNone": false,
                "sectionHeader": ""
            });
        }
        if (root.showExplicitNoneOption && root.explicitNoneValue !== "") {
            out.push({
                "id": root.explicitNoneValue,
                "text": root.explicitNoneText,
                "layout": null,
                "category": -1,
                "isDefaultOption": false,
                "isExplicitNone": true,
                "sectionHeader": ""
            });
        }

        const items = [];
        const src = root.layouts || [];
        for (let i = 0; i < src.length; ++i) {
            const layout = src[i];
            if (!layout)
                continue;
            const cat = root._layoutCategory(layout);
            if (root.layoutFilter >= 0 && Number(cat) !== root.layoutFilter)
                continue;
            items.push({
                "id": String(layout.id || ""),
                "text": root._layoutName(layout),
                "layout": layout,
                "category": cat,
                "isDefaultOption": false,
                "isExplicitNone": false,
                "sectionHeader": ""
            });
        }

        items.sort(function (a, b) {
            const ra = root._categoryRank(a.category);
            const rb = root._categoryRank(b.category);
            if (ra !== rb)
                return ra - rb;
            return a.text.localeCompare(b.text, undefined, {
                "sensitivity": "base"
            });
        });

        let lastCat = null;
        for (let j = 0; j < items.length; ++j) {
            const catKey = String(items[j].category);
            if (catKey !== lastCat) {
                items[j].sectionHeader = root._categoryHeader(items[j].category);
                lastCat = catKey;
            }
            out.push(items[j]);
        }
        return out;
    }

    readonly property int currentEntryIndex: {
        const list = root.entries;
        for (let i = 0; i < list.length; ++i) {
            if (String(list[i].id) === String(root.currentLayoutId))
                return i;
        }
        return -1;
    }

    readonly property string displayText: {
        if (root.currentEntryIndex >= 0 && root.currentEntryIndex < root.entries.length)
            return root.entries[root.currentEntryIndex].text;
        return root.placeholderText;
    }

    function open() {
        popup.open();
    }

    function close() {
        popup.close();
    }

    function _selectEntry(index) {
        if (index < 0 || index >= root.entries.length)
            return;
        const chosen = root.entries[index];
        popup.close();
        root.layoutSelected(chosen.id);
    }

    function _subtitleFor(entry) {
        if (!entry)
            return "";
        if (entry.isExplicitNone)
            return qsTr("No layout", "@info:status");
        if (entry.isDefaultOption && !entry.layout)
            return qsTr("No default layout", "@info:status");
        if (!entry.layout)
            return "";
        const zones = entry.layout.zones || [];
        const count = entry.layout.zoneCount !== undefined ? entry.layout.zoneCount : zones.length;
        const countText = qsTr("%n zone", "@info:status", count);
        if (entry.isDefaultOption)
            return qsTr("%1 (%2)", "@info:status").arg(root._layoutName(entry.layout)).arg(countText);
        return countText;
    }

    implicitWidth: Math.max(200, trigger.implicitWidth)
    implicitHeight: trigger.implicitHeight

    T.AbstractButton {
        id: trigger

        objectName: "layoutPickerTrigger"
        anchors.fill: parent
        implicitWidth: Math.max(180, triggerText.implicitWidth + Design.Metrics.space12 + Design.Metrics.space32)
        implicitHeight: Design.Metrics.controlHeight
        hoverEnabled: true
        activeFocusOnTab: true
        onClicked: popup.visible ? popup.close() : popup.open()

        Keys.onDownPressed: popup.open()
        Keys.onReturnPressed: popup.open()
        Keys.onEnterPressed: popup.open()
        Keys.onSpacePressed: popup.open()

        Accessible.role: Accessible.ComboBox
        Accessible.name: root.accessibleName
        Accessible.description: root.displayText

        background: Rectangle {
            radius: Design.Metrics.radiusControl - 1
            opacity: trigger.enabled ? 1 : Design.Theme.disabled
            color: trigger.hovered || popup.visible ? Design.Theme.track : Design.Theme.field
            border.width: Design.Metrics.lineWidth
            border.color: Design.Theme.line

            Behavior on color {
                Design.Tint {}
            }

            Design.FocusRing {
                target: trigger
                around: parent.radius
            }
        }

        contentItem: Item {
            Text {
                id: triggerText

                anchors.left: parent.left
                anchors.leftMargin: Design.Metrics.space12
                anchors.right: chevron.left
                anchors.rightMargin: Design.Metrics.space8
                anchors.verticalCenter: parent.verticalCenter
                text: root.displayText
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: root.currentEntryIndex >= 0 ? Design.Theme.text : Design.Theme.muted
                font.family: Design.Metrics.fontUi
                font.pixelSize: Design.Metrics.textBody
                font.weight: Design.Metrics.weightStrong
            }

            Design.Icon {
                id: chevron

                anchors.right: parent.right
                anchors.rightMargin: Design.Metrics.space10
                anchors.verticalCenter: parent.verticalCenter
                name: "chevronDown"
                size: Design.Metrics.iconSmall
                color: Design.Theme.muted
                rotation: popup.visible ? 180 : 0

                Behavior on rotation {
                    Design.FlowSpring {}
                }
            }
        }
    }

    T.Popup {
        id: popup

        objectName: "layoutPickerPopup"
        property int highlightedIndex: -1

        y: root.height + Design.Metrics.space4
        width: Math.max(root.width, root.showPreview ? 320 : 220)
        height: root.entries.length === 0 ? emptyPopupLabel.implicitHeight + topPadding + bottomPadding + Design.Metrics.space16 : Math.min(popupList.contentHeight + topPadding + bottomPadding, 360)
        padding: Design.Metrics.space6
        focus: true
        closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent

        onAboutToShow: {
            highlightedIndex = root.currentEntryIndex >= 0 ? root.currentEntryIndex : (root.entries.length > 0 ? 0 : -1);
            if (highlightedIndex >= 0)
                Qt.callLater(function () {
                    if (popup.visible && popup.highlightedIndex >= 0)
                        popupList.positionViewAtIndex(popup.highlightedIndex, ListView.Contain);
                });
        }

        background: Rectangle {
            radius: Design.Metrics.radiusCard
            color: Design.Theme.surface
            border.width: Design.Metrics.lineWidth
            border.color: Design.Theme.line
        }

        contentItem: Item {
            implicitWidth: popup.width - popup.leftPadding - popup.rightPadding
            implicitHeight: root.entries.length === 0 ? emptyPopupLabel.implicitHeight + Design.Metrics.space16 : popupList.contentHeight

            Text {
                id: emptyPopupLabel

                objectName: "layoutPickerEmptyLabel"
                anchors.centerIn: parent
                visible: root.entries.length === 0
                text: qsTr("No layouts available", "@info:placeholder")
                textFormat: Text.PlainText
                color: Design.Theme.muted
                font.family: Design.Metrics.fontUi
                font.pixelSize: Design.Metrics.textBody
                font.weight: Design.Metrics.weightBody
            }

            ListView {
                id: popupList

                objectName: "layoutPickerList"
                anchors.fill: parent
                visible: root.entries.length > 0
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: popup.visible ? root.entries : []
                currentIndex: popup.highlightedIndex
                highlightFollowsCurrentItem: false
                focus: true
                spacing: Design.Metrics.space2

                Keys.onDownPressed: {
                    if (count > 0) {
                        popup.highlightedIndex = Math.min(popup.highlightedIndex + 1, count - 1);
                        popupList.positionViewAtIndex(popup.highlightedIndex, ListView.Contain);
                    }
                }
                Keys.onUpPressed: {
                    if (count > 0) {
                        popup.highlightedIndex = Math.max(popup.highlightedIndex - 1, 0);
                        popupList.positionViewAtIndex(popup.highlightedIndex, ListView.Contain);
                    }
                }
                Keys.onReturnPressed: root._selectEntry(popup.highlightedIndex)
                Keys.onEnterPressed: root._selectEntry(popup.highlightedIndex)
                Keys.onSpacePressed: root._selectEntry(popup.highlightedIndex)

                Accessible.role: Accessible.List

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                delegate: Column {
                    id: rowContainer

                    required property var modelData
                    required property int index

                    width: popupList.width
                    spacing: Design.Metrics.space2

                    Text {
                        visible: rowContainer.modelData.sectionHeader !== ""
                        width: parent.width - Design.Metrics.space16
                        x: Design.Metrics.space8
                        topPadding: rowContainer.index > 0 ? Design.Metrics.space6 : Design.Metrics.space2
                        bottomPadding: Design.Metrics.space2
                        text: rowContainer.modelData.sectionHeader
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: Design.Theme.muted
                        font.family: Design.Metrics.fontUi
                        font.pixelSize: Design.Metrics.textCaption
                        font.weight: Design.Metrics.weightStrong
                    }

                    T.AbstractButton {
                        id: rowButton

                        objectName: "layoutPickerEntry"
                        readonly property bool isCurrent: rowContainer.index === root.currentEntryIndex
                        readonly property bool isHighlighted: rowContainer.index === popup.highlightedIndex
                        readonly property string entryId: rowContainer.modelData.id

                        width: parent.width
                        implicitHeight: root.showPreview ? 64 : Design.Metrics.listRowHeight
                        hoverEnabled: true
                        focusPolicy: Qt.NoFocus
                        onHoveredChanged: if (hovered)
                            popup.highlightedIndex = rowContainer.index
                        onClicked: root._selectEntry(rowContainer.index)

                        Accessible.role: Accessible.ListItem
                        Accessible.name: rowContainer.modelData.text
                        Accessible.selected: isCurrent

                        background: Rectangle {
                            radius: Design.Metrics.radiusControl
                            color: rowButton.isCurrent ? Design.Theme.selected : (rowButton.isHighlighted || rowButton.hovered) ? Design.Theme.hover : "transparent"

                            Behavior on color {
                                Design.Tint {}
                            }
                        }

                        contentItem: RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Design.Metrics.padRow
                            anchors.rightMargin: Design.Metrics.padRow
                            spacing: Design.Metrics.space8

                            LayoutThumbnail {
                                visible: root.showPreview
                                Layout.preferredWidth: 72
                                Layout.preferredHeight: 46
                                Layout.alignment: Qt.AlignVCenter
                                layout: rowContainer.modelData.layout || ({})
                                showLabel: false
                                showZoneNumbers: false
                                minZoneSize: 2
                                fitWidth: 72
                                fitHeight: 46
                                isHovered: true
                                isSelected: rowButton.isCurrent
                                placeholderIcon: rowContainer.modelData.layout ? "" : "zones"
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignVCenter
                                spacing: Design.Metrics.space2

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: Design.Metrics.space6

                                    Text {
                                        Layout.fillWidth: true
                                        text: rowContainer.modelData.text
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        color: Design.Theme.text
                                        font.family: Design.Metrics.fontUi
                                        font.pixelSize: Design.Metrics.textBody
                                        font.weight: rowButton.isCurrent ? Design.Metrics.weightStrong : Design.Metrics.weightBody
                                    }

                                    CategoryBadge {
                                        visible: rowContainer.modelData.layout !== null && rowContainer.modelData.category >= 0
                                        category: rowContainer.modelData.category >= 0 ? rowContainer.modelData.category : 0
                                        autoAssign: rowContainer.modelData.layout ? rowContainer.modelData.layout.autoAssign === true : false
                                        globalAutoAssign: root.globalAutoAssign
                                    }

                                    AspectRatioBadge {
                                        visible: rowContainer.modelData.layout !== null && badgeText !== ""
                                        aspectRatioClass: rowContainer.modelData.layout ? (rowContainer.modelData.layout.aspectRatioClass || "any") : "any"
                                    }
                                }

                                Text {
                                    visible: root.showPreview
                                    Layout.fillWidth: true
                                    text: root._subtitleFor(rowContainer.modelData)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    color: Design.Theme.muted
                                    font.family: Design.Metrics.fontUi
                                    font.pixelSize: Design.Metrics.textCaption
                                    font.weight: Design.Metrics.weightBody
                                }
                            }

                            Design.Icon {
                                Layout.alignment: Qt.AlignVCenter
                                visible: rowButton.isCurrent
                                name: "check"
                                size: Design.Metrics.iconSmall
                                color: Design.Theme.accent
                            }
                        }
                    }
                }
            }
        }
    }
}

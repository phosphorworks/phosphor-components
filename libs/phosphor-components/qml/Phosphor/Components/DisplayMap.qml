// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Phosphor.Design as Design

/**
 * Placement-aware display selector built on Phosphor.Design.ScreenMap.
 *
 * Accepts a screens array of { name, x, y, width, height, label, isVirtual,
 * overrideCount, hasOverrides, windows }. Shows an optional "All displays"
 * button when showAll is true. Delegates spatial layout to ScreenMap and shows
 * clickable override summary pills for screens carrying overrides. Emits
 * screenPicked(name), where "" means all displays.
 */
Item {
    id: root

    /// Screen descriptors: [{ name, x, y, width, height, label, isVirtual,
    /// overrideCount, hasOverrides, windows }].
    property var screens: []
    /// Selected screen name, or "" for all displays.
    property string selectedScreenName: ""
    /// Show the leading "All displays" button.
    property bool showAll: true
    /// Label of the "All displays" button.
    property string allLabel: qsTr("All displays", "@action:button")
    /// Collapse or filter virtual screens when true.
    property bool physicalOnly: true
    /// Accessible name for the spatial map.
    property string accessibleLabel: qsTr("Displays", "@label")
    /// Height of the embedded ScreenMap.
    property real mapHeight: 160

    signal screenPicked(string name)

    readonly property bool isPerScreen: selectedScreenName !== ""

    function _physicalBaseName(screen) {
        if (!screen)
            return "";
        if (screen.physicalScreenId && String(screen.physicalScreenId).length > 0)
            return String(screen.physicalScreenId);
        const name = String(screen.name || "");
        const idx = name.indexOf("/vs:");
        return idx > 0 ? name.substring(0, idx) : name;
    }

    /// Filtered and geometry-normalized screens list.
    readonly property var visibleScreens: {
        const raw = root.screens || [];
        const filtered = [];
        const seen = Object.create(null);

        for (let i = 0; i < raw.length; ++i) {
            const s = raw[i];
            if (!s)
                continue;
            const isVirt = s.isVirtual === true || s.isVirtualScreen === true;
            if (root.physicalOnly && isVirt) {
                const base = root._physicalBaseName(s);
                if (!base || seen[base])
                    continue;
                // Only skip if a physical entry exists or deduplicate virtual children.
                let hasPhysical = false;
                for (let p = 0; p < raw.length; ++p) {
                    const cand = raw[p];
                    if (cand && !(cand.isVirtual === true || cand.isVirtualScreen === true) && String(cand.name || "") === base) {
                        hasPhysical = true;
                        break;
                    }
                }
                if (hasPhysical)
                    continue;
                seen[base] = true;
                filtered.push(Object.assign({}, s, {
                    "name": base,
                    "isVirtual": false
                }));
                continue;
            }
            const key = String(s.name || "");
            if (root.physicalOnly && key !== "") {
                if (seen[key])
                    continue;
                seen[key] = true;
            }
            filtered.push(s);
        }

        // Verify all screens have finite positive geometry. If any lacks valid
        // geometry, assign equal 16:9 side-by-side rects so ScreenMap lays out cleanly.
        let haveGeo = filtered.length > 0;
        for (let j = 0; j < filtered.length; ++j) {
            const gx = filtered[j].x === undefined ? 0 : Number(filtered[j].x);
            const gy = filtered[j].y === undefined ? 0 : Number(filtered[j].y);
            const gw = Number(filtered[j].width);
            const gh = Number(filtered[j].height);
            if (!(isFinite(gx) && isFinite(gy) && isFinite(gw) && isFinite(gh) && gw > 0 && gh > 0)) {
                haveGeo = false;
                break;
            }
        }

        const out = [];
        for (let k = 0; k < filtered.length; ++k) {
            const item = filtered[k];
            const captionParts = [];
            if (item.label && String(item.label) !== String(item.name))
                captionParts.push(String(item.label));
            const rawCount = item.overrideCount !== undefined ? Number(item.overrideCount) : 0;
            const count = isFinite(rawCount) && rawCount > 0 ? Math.floor(rawCount) : 0;
            if (count > 0)
                captionParts.push(qsTr("%n override", "@label:badge", count));
            else if (item.hasOverrides === true)
                captionParts.push(qsTr("Custom", "@label:badge"));

            out.push({
                "name": String(item.name || ""),
                "label": item.label ? String(item.label) : String(item.name || ""),
                "x": haveGeo ? (item.x === undefined ? 0 : Number(item.x)) : k * 1920,
                "y": haveGeo ? (item.y === undefined ? 0 : Number(item.y)) : 0,
                "width": haveGeo ? Number(item.width) : 1920,
                "height": haveGeo ? Number(item.height) : 1080,
                "caption": captionParts.join(" · "),
                "windows": item.windows || [],
                "overrideCount": count,
                "hasOverrides": item.hasOverrides === true || count > 0
            });
        }
        return out;
    }

    readonly property var _overrideScreens: {
        const out = [];
        for (let i = 0; i < root.visibleScreens.length; ++i) {
            if (root.visibleScreens[i].hasOverrides)
                out.push(root.visibleScreens[i]);
        }
        return out;
    }

    function _selectScreen(name) {
        root.screenPicked(name);
        // ScreenMap mutates its own `current` on click. Re-sync it to the
        // host-controlled selectedScreenName in case the host vetoed the pick.
        screenMap.current = root.selectedScreenName;
    }

    implicitWidth: Math.max(480, contentColumn.implicitWidth)
    implicitHeight: contentColumn.implicitHeight

    ColumnLayout {
        id: contentColumn

        anchors.left: parent.left
        anchors.right: parent.right
        spacing: Design.Metrics.space8

        RowLayout {
            Layout.fillWidth: true
            spacing: Design.Metrics.gapLoose

            // "All displays" button
            T.AbstractButton {
                id: allButton

                Keys.forwardTo: Design.HeldKeys

                objectName: "displayMapAllButton"
                visible: root.showAll
                Layout.preferredHeight: root.mapHeight
                implicitWidth: Math.max(112, allColumn.implicitWidth + Design.Metrics.padCard * 2)
                hoverEnabled: true
                activeFocusOnTab: true
                onClicked: root._selectScreen("")

                Accessible.role: Accessible.RadioButton
                Accessible.name: root.allLabel
                Accessible.checked: !root.isPerScreen

                background: Rectangle {
                    radius: Design.Metrics.radiusControl
                    color: !root.isPerScreen ? Design.Theme.tint(Design.Theme.accent, 0.16) : allButton.enabled && allButton.hovered ? Design.Theme.track : Design.Theme.field
                    border.width: !root.isPerScreen ? Design.Metrics.focusWidth : Design.Metrics.lineWidth
                    border.color: !root.isPerScreen ? Design.Theme.accent : Design.Theme.line

                    Behavior on color {
                        Design.Tint {}
                    }

                    Design.FocusRing {
                        target: allButton
                        around: parent.radius
                    }
                }

                contentItem: Column {
                    id: allColumn

                    anchors.centerIn: parent
                    spacing: Design.Metrics.space6

                    Design.Icon {
                        anchors.horizontalCenter: parent.horizontalCenter
                        name: "screen"
                        size: Design.Metrics.iconSize
                        color: !root.isPerScreen ? Design.Theme.accent : Design.Theme.muted
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: root.allLabel
                        textFormat: Text.PlainText
                        color: !root.isPerScreen ? Design.Theme.text : Design.Theme.muted
                        font.family: Design.Metrics.fontUi
                        font.pixelSize: Design.Metrics.textLabel
                        font.weight: Design.Metrics.weightStrong
                    }
                }
            }

            // Spatial display map delegated directly to Phosphor.Design.ScreenMap
            Design.ScreenMap {
                id: screenMap

                objectName: "displayMapScreenMap"
                Layout.fillWidth: true
                Layout.preferredHeight: root.mapHeight
                screens: root.visibleScreens
                label: root.accessibleLabel
                onPicked: name => root._selectScreen(name)

                Binding on current {
                    value: root.selectedScreenName
                    restoreMode: Binding.RestoreNone
                }
            }
        }

        // Per-screen override summary pills
        Flow {
            id: overrideRow

            visible: root._overrideScreens.length > 0
            Layout.fillWidth: true
            spacing: Design.Metrics.space6

            Repeater {
                model: root._overrideScreens

                delegate: T.AbstractButton {
                    id: overridePill

                    Keys.forwardTo: Design.HeldKeys

                    objectName: "displayMapOverridePill"
                    required property var modelData
                    readonly property bool isCurrent: root.selectedScreenName === modelData.name
                    readonly property string pillText: modelData.overrideCount > 0 ? qsTr("%1: %n override", "@label:badge", modelData.overrideCount).arg(modelData.label) : qsTr("%1: Custom", "@label:badge").arg(modelData.label)

                    implicitWidth: chip.implicitWidth
                    implicitHeight: chip.implicitHeight
                    hoverEnabled: true
                    activeFocusOnTab: true
                    onClicked: root._selectScreen(modelData.name)

                    Accessible.role: Accessible.Button
                    Accessible.name: pillText

                    contentItem: Design.Chip {
                        id: chip

                        text: overridePill.pillText
                        iconName: "tune"
                        tone: overridePill.isCurrent ? "accent" : "neutral"
                        hovered: overridePill.enabled && overridePill.hovered
                    }

                    background: Item {
                        Design.FocusRing {
                            target: overridePill
                            around: chip.radius
                        }
                    }
                }
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import Phosphor.Design as Design

/**
 * Framed aspect-ratio thumbnail of a placement layout.
 *
 * Wraps ZonePreview inside a Phosphor.Design surface and computes the preview
 * well at the layout's aspect ratio (aspectRatioClass, fixedGeometry,
 * referenceAspectRatio, or screenAspectRatio). Set showLabel to false for
 * compact inline thumbnails such as LayoutPicker rows.
 */
Item {
    id: root

    /// Layout map: { displayName/name, zones, aspectRatioClass,
    /// referenceAspectRatio, fixedGeometry, useFixedGeometry, category,
    /// autoAssign, zoneNumberDisplay, producesOverlappingZones, isAutotile,
    /// supportsMasterCount, masterCount, ... }.
    property var layout: ({})
    property bool isSelected: false
    property bool isHovered: false
    property bool isActive: false
    property bool autoAssign: false
    property bool globalAutoAssign: false
    property bool showLabel: true
    property bool showBadges: true
    property bool showZoneNumbers: true
    property string zoneNumberDisplay: ""
    property int minZoneSize: 8
    property real zonePadding: 1
    property real edgeGap: 1
    property real screenAspectRatio: 0
    property real fitWidth: 0
    property real fitHeight: 0
    property real baseHeight: _fitMode ? _fitBaseHeight : Design.Metrics.lineBody * 9
    property real minThumbnailWidth: Design.Metrics.lineBody * 5
    property real maxThumbnailWidth: Design.Metrics.lineBody * 26
    property string stripAxisHint: "none"
    property string stripEmptyCaption: ""
    property string placeholderIcon: ""
    /// Override fixed-geometry mode from the host. Falls back to layout.useFixedGeometry.
    property bool useFixedGeometry: false
    /// Optional fixed reference bounds { width, height }. Falls back to layout.fixedGeometry.
    property var fixedGeometry: null
    /// Typography passthroughs for ZonePreview zone numbers.
    property string fontFamily: ""
    property real fontSizeScale: 1
    property int fontWeight: Font.Bold
    property bool fontItalic: false
    property bool fontUnderline: false
    property bool fontStrikeout: false
    /// Color and opacity overrides (default to ZoneColorDefaults / Design.Theme).
    property real activeOpacity: (ZoneColorDefaults.settingsSource && ZoneColorDefaults.settingsSource.activeOpacity !== undefined) ? ZoneColorDefaults.settingsSource.activeOpacity : 0.5
    property real inactiveOpacity: (ZoneColorDefaults.settingsSource && ZoneColorDefaults.settingsSource.inactiveOpacity !== undefined) ? ZoneColorDefaults.settingsSource.inactiveOpacity : 0.3
    property color highlightColor: (ZoneColorDefaults.settingsSource && ZoneColorDefaults.settingsSource.highlightColor !== undefined) ? ZoneColorDefaults.settingsSource.highlightColor : Design.Theme.accent
    property color zoneHighlightColor: ZoneColorDefaults.previewActiveZoneColor
    property color zoneInactiveColor: ZoneColorDefaults.previewInactiveZoneColor
    property color zoneBorderColor: ZoneColorDefaults.previewZoneBorderColor

    readonly property var _layoutData: root.layout || ({})
    readonly property bool _effectiveUseFixedGeometry: root.useFixedGeometry || (_layoutData.useFixedGeometry === true)
    readonly property var _effectiveFixedGeometry: root.fixedGeometry || _layoutData.fixedGeometry || null
    readonly property bool _effectiveAutoAssign: root.autoAssign || (_layoutData.autoAssign === true)
    readonly property bool _fitMode: fitWidth > 0 && fitHeight > 0
    readonly property real _sidePadding: showLabel ? Design.Metrics.padCard : Design.Metrics.space4
    readonly property real _verticalChrome: showLabel ? (Design.Metrics.padCard + Design.Metrics.space8 + Design.Metrics.lineRow + Design.Metrics.space8) : (Design.Metrics.space4 * 2)

    readonly property real layoutAspectRatio: {
        if (root.screenAspectRatio > 0)
            return root.screenAspectRatio;

        const cls = _layoutData.aspectRatioClass || "any";
        switch (cls) {
        case "standard":
            return 16 / 9;
        case "ultrawide":
            return 21 / 9;
        case "super-ultrawide":
            return 32 / 9;
        case "portrait":
            return 9 / 16;
        default:
            if (root._effectiveUseFixedGeometry && root._effectiveFixedGeometry && root._effectiveFixedGeometry.width > 0 && root._effectiveFixedGeometry.height > 0)
                return root._effectiveFixedGeometry.width / root._effectiveFixedGeometry.height;
            {
                const refAR = _layoutData.referenceAspectRatio || 0;
                return refAR > 0 ? refAR : (16 / 9);
            }
        }
    }

    readonly property real _fitBaseHeight: Math.max(Design.Metrics.lineBody, Math.min(fitHeight - _verticalChrome, (fitWidth - _sidePadding * 2) / Math.max(0.1, layoutAspectRatio)))
    readonly property real _calculatedWidth: baseHeight * layoutAspectRatio
    readonly property real _fitWidthBudget: Math.max(1, fitWidth - _sidePadding * 2)
    readonly property real previewBoxWidth: {
        if (_fitMode)
            return Math.min(_calculatedWidth, maxThumbnailWidth, _fitWidthBudget);
        return Math.max(minThumbnailWidth, Math.min(_calculatedWidth, maxThumbnailWidth));
    }
    readonly property real previewBoxHeight: previewBoxWidth / Math.max(0.1, layoutAspectRatio)

    readonly property string _displayName: {
        if (_layoutData.displayName && String(_layoutData.displayName).length > 0)
            return String(_layoutData.displayName);
        if (_layoutData.name && String(_layoutData.name).length > 0)
            return String(_layoutData.name);
        return qsTr("Unnamed", "@label fallback layout name");
    }

    // Normalize fixed-geometry zones to relative coordinates when useFixedGeometry
    // is active. Otherwise forward zones verbatim to ZonePreview.
    readonly property var _normalizedZones: {
        const raw = _layoutData.zones || [];
        if (!root._effectiveUseFixedGeometry || raw.length === 0)
            return raw;

        let refW = 0;
        let refH = 0;
        if (root._effectiveFixedGeometry && root._effectiveFixedGeometry.width > 0 && root._effectiveFixedGeometry.height > 0) {
            refW = root._effectiveFixedGeometry.width;
            refH = root._effectiveFixedGeometry.height;
        } else {
            for (let i = 0; i < raw.length; ++i) {
                if (!raw[i])
                    continue;
                const fg0 = raw[i].fixedGeometry || raw[i];
                const rx = (fg0.x || 0) + (fg0.width || 0);
                const ry = (fg0.y || 0) + (fg0.height || 0);
                if (rx > refW)
                    refW = rx;
                if (ry > refH)
                    refH = ry;
            }
        }
        if (refW <= 0 || refH <= 0)
            return raw;

        const out = [];
        for (let j = 0; j < raw.length; ++j) {
            const z = raw[j];
            if (!z)
                continue;
            const fg = z.fixedGeometry;
            const hasPixelBox = fg !== undefined && fg !== null && fg.width !== undefined && fg.height !== undefined;
            const isRawPixels = !hasPixelBox && ((z.width !== undefined && z.width > 1) || (z.height !== undefined && z.height > 1));
            if (hasPixelBox || isRawPixels) {
                const box = hasPixelBox ? fg : z;
                out.push(Object.assign({}, z, {
                    "x": (box.x || 0) / refW,
                    "y": (box.y || 0) / refH,
                    "width": (box.width || 0) / refW,
                    "height": (box.height || 0) / refH
                }));
            } else {
                out.push(z);
            }
        }
        return out;
    }

    readonly property bool _showPlaceholder: root.placeholderIcon !== "" && root.stripEmptyCaption === "" && root._normalizedZones.length === 0

    implicitWidth: Math.round(previewBoxWidth + _sidePadding * 2)
    implicitHeight: Math.round(previewBoxHeight + _verticalChrome)

    Accessible.role: Accessible.Graphic
    Accessible.name: root.showLabel ? root._displayName : ""

    Rectangle {
        id: frame

        anchors.fill: parent
        radius: root.showLabel ? Design.Metrics.radiusCard : Design.Metrics.radiusInner
        color: root.showLabel ? Design.Theme.card : Design.Theme.field
        border.width: (root.isActive || root.isSelected) ? Design.Metrics.focusWidth : Design.Metrics.lineWidth
        border.color: (root.isActive || root.isSelected) ? root.highlightColor : root.isHovered ? Design.Theme.tint(root.highlightColor, 0.5) : Design.Theme.line

        Behavior on border.color {
            Design.Tint {}
        }

        // Translucent selection/hover tint over the opaque base ground.
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: (root.isActive || root.isSelected) ? Design.Theme.tint(root.highlightColor, 0.14) : root.isHovered ? Design.Theme.hover : Design.Theme.tint(Design.Theme.hover, 0)

            Behavior on color {
                Design.Tint {}
            }
        }

        // Aspect-ratio preview well
        Rectangle {
            id: previewWell

            anchors.top: parent.top
            anchors.topMargin: root._sidePadding
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.max(0, Math.min(root.previewBoxWidth, parent.width - root._sidePadding * 2))
            height: Math.max(0, Math.min(root.previewBoxHeight, parent.height - root._verticalChrome))
            radius: Design.Metrics.radiusInner
            color: Design.Theme.desktop
            clip: true

            ZonePreview {
                id: zonePreview

                anchors.fill: parent
                anchors.margins: Design.Metrics.space2
                visible: root.stripEmptyCaption === "" && !root._showPlaceholder
                zones: root._normalizedZones
                isActive: root.isActive
                isHovered: root.isHovered || root.isSelected
                showZoneNumbers: root.showZoneNumbers
                zoneNumberDisplay: root.zoneNumberDisplay !== "" ? root.zoneNumberDisplay : (root._layoutData.zoneNumberDisplay || "all")
                producesOverlappingZones: root._layoutData.producesOverlappingZones === true
                zonePadding: root.zonePadding
                edgeGap: root.edgeGap
                minZoneSize: root.minZoneSize
                activeOpacity: root.activeOpacity
                inactiveOpacity: root.inactiveOpacity
                highlightColor: root.zoneHighlightColor
                inactiveColor: root.zoneInactiveColor
                borderColor: root.zoneBorderColor
                fontFamily: root.fontFamily
                fontSizeScale: root.fontSizeScale
                fontWeight: root.fontWeight
                fontItalic: root.fontItalic
                fontUnderline: root.fontUnderline
                fontStrikeout: root.fontStrikeout
                showMasterDot: root._layoutData.isAutotile === true && root._layoutData.supportsMasterCount === true
                masterCount: root._layoutData.masterCount !== undefined ? root._layoutData.masterCount : 1
                stripAxisHint: root.stripAxisHint
                stripAxisHintColor: Design.Theme.text
            }

            StripEmptyState {
                objectName: "layoutThumbnailStripEmpty"
                anchors.fill: parent
                anchors.margins: Design.Metrics.space2
                clip: true
                visible: root.stripEmptyCaption !== ""
                verticalAxis: root.stripAxisHint === "vertical"
                caption: root.stripEmptyCaption
                contentColor: Design.Theme.text
            }

            Design.Icon {
                anchors.centerIn: parent
                visible: root._showPlaceholder && Design.Icons.has(root.placeholderIcon)
                name: Design.Icons.has(root.placeholderIcon) ? root.placeholderIcon : ""
                size: Math.max(Design.Metrics.iconSmall, Math.round(Math.min(previewWell.width, previewWell.height) * 0.4))
                color: Design.Theme.muted
            }
        }

        // Optional name and badges row
        Row {
            id: labelRow

            visible: root.showLabel
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: previewWell.bottom
            anchors.topMargin: Design.Metrics.space8
            height: Design.Metrics.lineRow
            spacing: Design.Metrics.space4

            CategoryBadge {
                id: categoryBadge

                visible: root.showBadges && root._layoutData.category !== undefined
                anchors.verticalCenter: parent.verticalCenter
                category: root._layoutData.category !== undefined ? root._layoutData.category : 0
                autoAssign: root._effectiveAutoAssign
                globalAutoAssign: root.globalAutoAssign
            }

            CapabilityBadgeRow {
                id: capabilityBadges

                visible: root.showBadges && (root._layoutData.supportsMemory === true || root._layoutData.reflowsOnResize === true || root._layoutData.supportsScriptState === true || root._layoutData.supportsSingleWindow === true || root._layoutData.reflowsOnFocus === true)
                anchors.verticalCenter: parent.verticalCenter
                layoutData: root._layoutData
            }

            AspectRatioBadge {
                id: aspectBadge

                visible: root.showBadges && badgeText !== ""
                anchors.verticalCenter: parent.verticalCenter
                aspectRatioClass: root._layoutData.aspectRatioClass || "any"
            }

            Text {
                id: nameText

                readonly property real _badgesWidth: (categoryBadge.visible ? categoryBadge.width + labelRow.spacing : 0) + (capabilityBadges.visible ? capabilityBadges.width + labelRow.spacing : 0) + (aspectBadge.visible ? aspectBadge.width + labelRow.spacing : 0)

                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, Math.max(0, previewWell.width - _badgesWidth))
                text: root._displayName
                textFormat: Text.PlainText
                elide: Text.ElideRight
                maximumLineCount: 1
                font.family: Design.Metrics.fontUi
                font.pixelSize: Design.Metrics.textBody
                font.weight: (root.isActive || root.isSelected) ? Design.Metrics.weightStrong : Design.Metrics.weightBody
                color: (root.isActive || root.isSelected) ? Design.Theme.text : Design.Theme.muted
            }
        }
    }
}

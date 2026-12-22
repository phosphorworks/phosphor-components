// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick

/**
 * Data-driven tiling algorithm zone preview wrapping ZonePreview.
 *
 * Accepts precomputed zones and algorithm capability metadata without
 * depending on any C++ settings controller.
 */
Item {
    id: root

    /// Precomputed zone rectangles: [{ x, y, width, height, zoneNumber? }] or
    /// [{ relativeGeometry: { x, y, width, height }, zoneNumber? }].
    property var zones: []
    /// Zone numbering mode: "all", "first", "last", "firstAndLast", "none".
    property string zoneNumberDisplay: "all"
    /// Number of windows represented in the preview.
    property int windowCount: 4
    /// Primary split ratio metadata (0..1).
    property real splitRatio: 0.6
    /// Number of master windows marked with indicator dots when supported.
    property int masterCount: 1
    /// Capability flags map ({ supportsMasterCount, producesOverlappingZones, ... }).
    property var capabilities: ({})
    property bool showZoneNumbers: true
    property bool isHovered: true
    property bool isActive: false
    property real zonePadding: 1
    property real edgeGap: 0
    property int minZoneSize: 4
    property int animationDuration: 0
    property color highlightColor: ZoneColorDefaults.previewActiveZoneColor
    property color inactiveColor: ZoneColorDefaults.previewInactiveZoneColor
    property color borderColor: ZoneColorDefaults.previewZoneBorderColor

    readonly property var _caps: root.capabilities || ({})
    readonly property bool _supportsMasterCount: _caps.supportsMasterCount === true
    readonly property bool _producesOverlappingZones: _caps.producesOverlappingZones === true

    implicitWidth: 240
    implicitHeight: 135

    Accessible.role: Accessible.Graphic
    Accessible.name: qsTr("Algorithm preview", "@label")

    ZonePreview {
        id: zonePreview

        objectName: "algorithmPreviewZones"
        anchors.fill: parent
        zones: root.zones || []
        isActive: root.isActive
        isHovered: root.isHovered
        showZoneNumbers: root.showZoneNumbers
        zoneNumberDisplay: root.zoneNumberDisplay
        producesOverlappingZones: root._producesOverlappingZones
        highlightColor: root.highlightColor
        inactiveColor: root.inactiveColor
        borderColor: root.borderColor
        zonePadding: root.zonePadding
        edgeGap: root.edgeGap
        minZoneSize: root.minZoneSize
        showMasterDot: root._supportsMasterCount && root.masterCount > 0
        masterCount: root.masterCount
        animationDuration: root.animationDuration
    }
}

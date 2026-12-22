// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls
import Phosphor.Design as Design

/**
 * Aspect ratio class badge for layout cards.
 *
 * Shows a compact label indicating the monitor type a layout is designed for:
 * "16:9", "21:9", "32:9", "9:16", or hidden for "any" (universal layouts).
 *
 * Uses an icon-like shorthand ratio rather than the raw class string
 * so the badge stays compact in tight layout card UIs.
 */
Rectangle {
    id: root

    // aspectRatioClass string from C++ (via layoutData): "any", "standard", "ultrawide", "super-ultrawide", "portrait"
    property string aspectRatioClass: "any"
    readonly property real heightScale: 0.9
    readonly property real backgroundOpacity: 0.15
    readonly property real textOpacity: 0.7
    readonly property real fontScale: 0.75
    readonly property string badgeText: {
        switch (aspectRatioClass) {
        case "standard":
            return "16:9";
        case "ultrawide":
            return "21:9";
        case "super-ultrawide":
            return "32:9";
        case "portrait":
            return "9:16";
        default:
            return "";
        }
    }
    // Per-category hues were deliberately retired — every class uses the plain text color.
    readonly property color badgeColor: Design.Theme.text

    // Hide badge whenever there is no shorthand to show: universal ("any")
    // layouts, empty strings, and unknown class strings all map to an
    // empty badgeText, and an empty pill must not render.
    visible: badgeText !== ""
    implicitWidth: badgeLabel.implicitWidth + Design.Metrics.space6
    implicitHeight: Math.round(Design.Metrics.lineBody * heightScale)
    radius: Design.Metrics.space2
    color: Design.Theme.tint(badgeColor, backgroundOpacity)

    Label {
        id: badgeLabel

        anchors.centerIn: parent
        text: root.badgeText
        font.family: Design.Metrics.fontUi
        font.pixelSize: Design.Metrics.textCaption
        font.weight: Design.Metrics.weightBody
        color: root.badgeColor
        opacity: root.textOpacity
    }
}

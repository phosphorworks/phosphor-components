// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls
import Phosphor.Design as Design

/**
 * Category badge for layout type (Manual/Auto/Dynamic layouts, templates).
 * - category 0 (Manual): shows "Auto" or "Manual" based on autoAssign flag
 * - category 1 (Dynamic): shows "Dynamic" for autotile algorithm entries
 * - category 2 (Template): shows "Template" for scrolling template entries
 */
Rectangle {
    id: root

    property int category: 0 // 0=Manual, 1=Autotile, 2=ScrollingTemplate (matches LayoutCategory in C++)
    property bool autoAssign: false
    // Forces the badge into the "Auto" appearance regardless of the per-layout
    // autoAssign flag, used when the "Auto-assign for all layouts" master toggle
    // is on so the displayed state matches actual snap behavior (#370).
    property bool globalAutoAssign: false
    readonly property bool effectiveAutoAssign: autoAssign || globalAutoAssign
    // Convenience: true when this entry is a dynamic tiling algorithm
    readonly property bool isDynamic: category === 1
    // Convenience: true when this entry is a native scrolling template
    readonly property bool isTemplate: category === 2
    readonly property real heightScale: 0.9
    readonly property real backgroundOpacity: 0.15
    // 0.7 matches the sibling badge recipe (AspectRatioBadge) and keeps the
    // "Manual" label above the 4.5:1 contrast threshold; 0.6 fell to ~3.7:1.
    readonly property real textOpacity: 0.7
    readonly property real fontScale: 0.75

    implicitWidth: categoryLabel.implicitWidth + Design.Metrics.space6
    implicitHeight: Math.round(Design.Metrics.lineBody * heightScale)
    radius: Design.Metrics.space2
    color: {
        if (root.isDynamic || root.isTemplate || root.effectiveAutoAssign)
            return Design.Theme.tint(Design.Theme.accent, backgroundOpacity);

        return Design.Theme.tint(Design.Theme.text, backgroundOpacity);
    }

    Label {
        id: categoryLabel

        anchors.centerIn: parent
        text: {
            if (root.isDynamic)
                return qsTr("Dynamic", "@label:badge");

            if (root.isTemplate)
                return qsTr("Template", "@label:badge");

            return root.effectiveAutoAssign ? qsTr("Auto", "@label:badge") : qsTr("Manual", "@label:badge");
        }
        font.family: Design.Metrics.fontUi
        font.pixelSize: Design.Metrics.textCaption
        font.weight: Design.Metrics.weightBody
        // Per-category label hues were deliberately retired — all states use the plain text color.
        color: Design.Theme.text
        opacity: (root.isDynamic || root.isTemplate || root.effectiveAutoAssign) ? 0.8 : root.textOpacity
    }
}

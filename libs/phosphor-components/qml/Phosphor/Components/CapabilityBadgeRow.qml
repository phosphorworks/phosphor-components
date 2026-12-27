// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls
import Phosphor.Design as Design

/**
 * Autotile capability badges for layout cards.
 *
 * Shows a compact icon per capability an autotile algorithm advertises
 * (persistent split memory, resize reflow, persistent script state, single-window
 * layout, follows focus). Manual layouts leave every flag false, so the whole row
 * hides and reserves no space.
 *
 * Driven by the serialized LayoutPreview shape (flattened autotile metadata):
 * supportsMemory, reflowsOnResize, supportsScriptState, supportsSingleWindow,
 * reflowsOnFocus. Shared by the settings layout grid and the overlay layout card
 * so the badge set stays identical.
 */
Row {
    id: root

    property var layoutData: ({})

    // Null-safe view of layoutData — hosts may bind null/undefined before the
    // layout payload arrives, so every capability read goes through this.
    readonly property var _d: layoutData || ({})

    // A capability shows a badge. `visible` is also false while a parent hides, so a parent that depends on the badges
    // uses this.
    readonly property bool hasBadges: _d.supportsMemory === true || _d.reflowsOnResize === true || _d.supportsScriptState === true || _d.supportsSingleWindow === true || _d.reflowsOnFocus === true

    spacing: Design.Metrics.space4
    // Hidden (and space-free in the enclosing positioner) when the layout
    // advertises no capabilities — i.e. every manual layout.
    visible: hasBadges

    // Shared icon-badge primitive: a small vector icon with a hover tooltip.
    // Each instance sets only visible/name/color/tooltipText.
    component CapabilityBadge: Design.Icon {
        id: badge

        property string tooltipText

        size: Design.Metrics.iconSmall
        opacity: 0.7
        ToolTip.delay: 700
        ToolTip.visible: badgeHover.hovered && badge.visible
        ToolTip.text: badge.tooltipText

        HoverHandler {
            id: badgeHover
        }
    }

    // Memory indicator for algorithms that persist split state.
    CapabilityBadge {
        visible: root._d.supportsMemory === true
        name: "save"
        color: Design.Theme.text
        Accessible.name: qsTr("Persistent algorithm")
        tooltipText: qsTr("Remembers split positions across window changes")
    }

    // Reflow indicator for algorithms that adjust the layout when a tiled
    // window is interactively resized.
    CapabilityBadge {
        visible: root._d.reflowsOnResize === true
        name: "expand"
        color: Design.Theme.accent
        Accessible.name: qsTr("Reflows")
        tooltipText: qsTr("Reflows neighboring windows when you resize a tiled window")
    }

    // Script-state indicator for scripted algorithms that persist an opaque
    // per-screen state bag across retiles. Distinct color from the reflow
    // badge so the two are tellable apart when both show.
    CapabilityBadge {
        visible: root._d.supportsScriptState === true
        name: "code"
        color: Design.Theme.text
        Accessible.name: qsTr("Persistent script state")
        tooltipText: qsTr("Remembers script-managed layout state across window changes")
    }

    // Single-window indicator for algorithms that lay out a lone window
    // themselves (centering or sizing it) instead of letting it fill the screen.
    CapabilityBadge {
        visible: root._d.supportsSingleWindow === true
        name: "window"
        color: Design.Theme.text
        Accessible.name: qsTr("Single-window layout")
        tooltipText: qsTr("Lays out a single window itself instead of filling the screen")
    }

    // Follows-focus indicator for algorithms that rearrange as focus moves
    // between tiled windows (e.g. a spotlight that brings the focused window
    // to the center).
    CapabilityBadge {
        visible: root._d.reflowsOnFocus === true
        name: "eye"
        color: Design.Theme.text
        Accessible.name: qsTr("Follows focus")
        tooltipText: qsTr("Rearranges to follow the focused window")
    }
}

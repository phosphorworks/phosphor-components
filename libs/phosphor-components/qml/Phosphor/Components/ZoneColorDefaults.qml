// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Singleton registration is driven by the `QT_QML_SINGLETON_TYPE TRUE`
// source property in this repository's CMakeLists.txt; the `pragma Singleton`
// line documents intent for readers.
pragma Singleton

import QtQuick
import Phosphor.Design as Design

/**
 * @brief Single source of truth for the default zone fill/border colors.
 *
 * Replaces the copy-pasted trio (`highlightColor@0.7` active fill,
 * `textColor@0.4` inactive fill, `textColor@0.9` border) that was
 * duplicated across the compositor overlays and the settings previews.
 * Inactive fills stay in the background-family roles so the
 * wallpaper-generated scheme reaches them; the naked border starts from
 * the same family but blends toward textColor at 0.5 for contrast over
 * arbitrary desktop content.
 *
 * Two flavors are provided. The split is panel-hosted vs naked, NOT
 * settings vs overlay process:
 * - `activeZoneColor` / `inactiveZoneColor` / `zoneBorderColor` —
 *   zones drawn NAKED over arbitrary desktop content (ZoneItem,
 *   ZoneOverlayContent, RenderNodeOverlay, SnapAssist highlights);
 *   fills need alpha to keep the desktop visible underneath.
 * - `preview*` — zone cards that sit ON A PANEL (settings previews AND
 *   the PopupFrame-hosted picker/selector/OSD contents), resolved
 *   opaquely (against the ambient theme roles a singleton can read; see
 *   the note above the preview properties) so the same card renders
 *   identically in every context. Translucent fills on a panel
 *   composited differently per host and read as a different theme.
 *   The two FILL colors are therefore alpha-stripped at this boundary;
 *   the BORDER deliberately carries the pipeline's alpha to match the
 *   live overlay. The `tab*` fallbacks below are exempt from the
 *   alpha-stripping too: they are what the compositor's own
 *   resolveTabColor resolves to, and a preview of a tab bar that
 *   dropped their alpha would stop matching the bar it depicts.
 *
 * All consumers keep their own `property color` hooks; this singleton
 * only supplies the default expressions.
 */
QtObject {
    id: root

    /// Strip a pipeline color's carried alpha — preview FILLS are opaque
    /// by contract (consumers bake their configured fill opacity into the
    /// fill color's alpha themselves, see ZonePreview's delegate `color`).
    function _opaque(c) {
        return Qt.rgba(c.r, c.g, c.b, 1);
    }

    function _blend(a, b, t) {
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
    }

    // Compositor-overlay defaults (over arbitrary desktop content)
    readonly property color activeZoneColor: Design.Theme.tint(Design.Theme.accent, 0.7)
    readonly property color inactiveZoneColor: Design.Theme.tint(Design.Theme.surface, 0.4)
    // Naked overlays need mid-contrast borders — the subtle separator line is
    // too faint over arbitrary desktop content where the fill is a same-family
    // film; panel-hosted previews keep the softer Design.Theme.line recipe.
    readonly property color zoneBorderColor: root._blend(Design.Theme.surface, Design.Theme.text, 0.5)

    // The preview fallbacks read Design.Theme directly from Phosphor.Design.
    // Every host with a settings object injects the pipeline colors over these
    // via settingsSource anyway.

    // Effective zone colors from the SETTINGS PIPELINE. The owner of a
    // settings object sets it here, once for each engine: a host from its
    // C++ or QML, or a library that installs the settings object for its
    // pages. Only one owner sets it in an engine. A daemon instead pushes
    // pipeline values into its overlay slots, which override these defaults. NOTE: this must be an explicit assignment — a compiled
    // QML module's singleton has no creation-context chain, so it can NOT
    // resolve engine root context properties like `appSettings` by name
    // (tried; it silently fell back and settings previews mismatched the
    // popups). A preview must show what a zone will actually look like:
    // the pipeline's resolved colors follow the palette while a color's
    // stored theme-fallback value is empty, and show the user's picks
    // otherwise. The theme-role expressions below are the fallback for
    // engines with no injection and no push.
    // Lifetime: the injected object must outlive the engine; if it is
    // deleted externally QML nulls this property and the previews fall
    // back to the theme defaults (or go stale), without crashing.
    property QtObject settingsSource: null

    // Settings-embedded preview defaults. A zone in a picture is a solid tile
    // in the color of the user. Without one, it has the tile and the line of
    // LayoutPreview: an empty inactiveColorRaw or borderColorRaw of the
    // settings source means that the user saved no color.
    readonly property color previewActiveZoneColor: root._opaque(root.settingsSource ? root.settingsSource.highlightColor : Design.Theme.accent)
    readonly property color previewInactiveZoneColor: root._opaque(root.settingsSource && root.settingsSource.inactiveColorRaw !== "" ? root.settingsSource.inactiveColor : Design.Theme.field)
    readonly property color previewZoneBorderColor: root.settingsSource && root.settingsSource.borderColorRaw !== "" ? root.settingsSource.borderColor : Design.Theme.line

    // Scroll tab-indicator theme fallbacks — what an EMPTY tab color key
    // resolves to, as the settings page's swatch previews (ScrollingTabsPage)
    // show them. The compositor-drawn pills cannot read this singleton (the
    // KWin effect has no QML engine), so the SAME four fallbacks are
    // MIRRORED BY HAND in resolveTabColor() in
    // kwin-effect/compositor/scrolltabindicatorpainter_raster.cpp, resolved
    // there from KColorScheme's View and Selection sets: active = highlight,
    // urgent = negativeText, inactive bar = text at 0.35, inactive chip =
    // transparent. Change one, change both. The inactive fallback differs
    // per style ON PURPOSE: a chip carries its title, so its resting state
    // is no fill at all; a bar segment has nothing but its fill, so an
    // unfilled one would under-report the tab count.
    readonly property color tabActiveColor: Design.Theme.accent
    readonly property color tabInactiveChipColor: "transparent"
    readonly property color tabInactiveBarColor: Design.Theme.tint(Design.Theme.text, 0.35)
    readonly property color tabUrgentColor: Design.Theme.danger
}

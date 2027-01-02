// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick

// Color. A surface is dark and does not move. Color shows a state.
//
// A component reads the roles below and does not contain a color value. The values come from
// one of three sources, in this order: `palette`, the roles of a theme of the app; the
// appearance that the desktop shell publishes, while `followDesktop` is true; else `palettes`,
// one table for each scheme, or the active Qt platform palette when `scheme` is "system". Thus
// the guide can show each scheme, and a component does not know its scheme. The brand colors are
// the colors in branding/palette/phosphor.toml. The brand is the built-in theme: with a palette,
// every role follows the palette, the focus and the spectrum included.
QtObject {
    id: theme

    // ── Inputs: an app or a settings page writes these ──────────────────────
    property string scheme: "dark" // "dark", "light" or "system"
    property string accentName: "blue" // "blue", "cyan", "purple" or "rose"
    // The stop of `spectrum` that shows focus, 0 to 3, or -1 to follow the theme: the brand cyan
    // with no palette, the secondary role of a palette.
    property int focusStop: -1
    property bool glow: true
    // The material of the shell: "solid", or "glass". Glass lets a small part of the desktop show
    // through the bar and its panels. The compositor adds the blur. A window of an app is solid.
    property string material: "glass"
    // The mean relative luminance of what shows behind the glass (the wallpaper), 0 to 1, or -1
    // when it is not known. Glass then moves its lightness so that text keeps its contrast.
    property real backdropLuminance: -1
    // The luminance of the darkest and the lightest parts of that backdrop (the 1st and the 99th
    // percentiles), or -1 when they are not known. With them, glass lets the backdrop show
    // through as far as text keeps its contrast over the worst part.
    property real backdropLuminanceLow: -1
    property real backdropLuminanceHigh: -1

    // A palette with the role names of matugen (background, surface_container, primary,
    // secondary, tertiary, error, on_surface, source_color) or Theme names (focus, target,
    // danger, success, warning, line, hover, shade, brand_stop_0 to brand_stop_3). A Theme name
    // replaces the role as it is. A wallpaper palette or a platform bridge reaches each component
    // in this way. The palette also decides `dark`: its `dark` key (a bool) when it has one, else
    // the luminance of its background role. A palette that knows its mode gives the key, so that
    // a mid-gray ground does not pick the role names of the other mode. The default is empty:
    // the brand theme.
    property var palette: ({})
    // Follow the appearance of the desktop shell: its roles, its mode and its focus choice, when
    // a shell publishes them (DesktopAppearance). An app that has colors of its own turns it off.
    // The order: a `palette` of the app that is not empty comes first, then the desktop, then
    // `scheme`, `accentName` and `focusStop`.
    property bool followDesktop: true
    // True while the colors come from the desktop shell. The reader below is active only while
    // the theme follows and the app has no palette, and it holds an appearance only while active.
    readonly property bool desktopActive: _desktop !== null && _desktop.available // qmllint disable missing-property
    // True when the desktop shell answered on the open connection of the process: what
    // `desktopActive` says and the colors are then those of now. While it is false, the colors
    // can be the last ones that a shell published before. It is true also when the shell
    // publishes no appearance. An app that must not start in old colors waits for it, with a
    // limit: with no shell, no answer comes.
    readonly property bool desktopAnswered: _desktop !== null && _desktop.answered // qmllint disable missing-property

    // The rest of the look of the desktop shell, for an app that follows it. The theme and Metrics do
    // not use these values: an app gives the ones that it takes to Metrics and Motion. With no
    // desktop, with a palette of the app, or when an older shell does not tell a value, it is "", 0,
    // "", -1 and true.
    readonly property string desktopFont: desktopActive ? _desktop.uiFont : "" // qmllint disable missing-property
    // In percent: 100 is the size of the design.
    readonly property int desktopTextScale: desktopActive ? _desktop.textScale : 0 // qmllint disable missing-property
    readonly property string desktopDensity: desktopActive ? _desktop.density : "" // qmllint disable missing-property
    // As Metrics.corners.
    readonly property int desktopCornerRadius: desktopActive ? _desktop.cornerRadius : -1 // qmllint disable missing-property
    readonly property bool desktopAnimations: desktopActive ? _desktop.animations : true // qmllint disable missing-property

    // An app can bind `palette` to null: that is no palette.
    readonly property bool _ownPalette: Object.keys(palette ?? {}).length > 0
    // The roles and the focus choice in use. The roles of the desktop have the `dark` key.
    readonly property var _palette: desktopActive ? _desktop.roles : (palette ?? {}) // qmllint disable missing-property
    readonly property int _focusStop: desktopActive ? _desktop.focusStop : focusStop // qmllint disable missing-property
    // The reader of the desktop appearance, the one type of the module that is not QML. Null
    // where the module is loaded from its source files with only Qt (the storybook): the type is
    // not there, and the theme keeps its own colors.
    property QtObject _desktop: null
    Component.onCompleted: {
        const component = Qt.createComponent("Phosphor.Design", "DesktopAppearance", Component.PreferSynchronous, theme);
        if (component.status === Component.Ready)
            _desktop = component.createObject(theme, {
                "active": Qt.binding(() => theme.followDesktop && !theme._ownPalette)
            });
        component.destroy();
    }

    readonly property SystemPalette _sys: SystemPalette {
        colorGroup: SystemPalette.Active
    }
    // The desktop comes before the scheme of the app: a role that the desktop does not give takes
    // the built-in table of the mode of the desktop, not the Qt palette of the system.
    readonly property bool _system: scheme === "system" && !desktopActive

    // A palette with roles: the accent, the focus, the spectrum and the status colors follow it.
    readonly property bool _themed: _palette.primary !== undefined

    readonly property bool dark: {
        if (typeof _palette.dark === "boolean")
            return _palette.dark;
        if (_palette.background !== undefined)
            return _luminance(_palette.background) < 0.5;
        if (scheme === "light")
            return false;
        if (_system) {
            if (Qt.styleHints.colorScheme === Qt.ColorScheme.Light)
                return false;
            if (Qt.styleHints.colorScheme === Qt.ColorScheme.Dark)
                return true;
            return _luminance(_sys.window) < 0.5;
        }
        return true;
    }

    // ── The two schemes ─────────────────────────────────────────────────────
    // In the light scheme each brand color is darker. White ink on an accent fill then has a
    // contrast of 4.5 to 1 or more. The status colors are text: the light green and amber, and
    // the light danger (a darker tone of rose), keep 4.5 to 1 on the surface and the card. A
    // color with alpha has the format #AARRGGBB.
    readonly property var palettes: ({
            "dark": {
                "cyan": "#22D3EE",
                "blue": "#3B82F6",
                "purple": "#A855F7",
                "rose": "#F43F5E",
                "green": "#34D399",
                "amber": "#FBBF24",
                "desktop": "#050916",
                "sidebar": "#060C1B",
                "surface": "#070F22",
                "card": "#0B1730",
                "field": "#101A36",
                "track": "#18244A",
                "text": "#E6EDFF",
                "muted": "#94A3B8",
                "ink": "#050916",
                "line": "#2494A3B8",
                "hover": "#12E6EDFF",
                "shade": "#80000000"
            },
            "light": {
                "cyan": "#0E7490",
                "blue": "#2563EB",
                "purple": "#9333EA",
                "rose": "#E11D48",
                "danger": "#D80941",
                "green": "#027C56",
                "amber": "#B15103",
                "desktop": "#DDE4EF",
                "sidebar": "#EEF2F8",
                "surface": "#F8FAFC",
                "card": "#FFFFFF",
                "field": "#EAEFF7",
                "track": "#D3DCEA",
                "text": "#0B1730",
                "muted": "#4B5A75",
                "ink": "#FFFFFF",
                "line": "#210B1730",
                "hover": "#0F0B1730",
                "shade": "#330B1730"
            }
        })
    readonly property var _now: palettes[dark ? "dark" : "light"]

    // ── System palette mapping (active Qt QPalette through SystemPalette) ───
    readonly property color _sysSurface: _opaque(_sys.window)
    readonly property color _sysCard: _opaque(_sys.base)
    readonly property color _sysSidebar: _sys.alternateBase.a > 0 && _opaque(_sys.alternateBase) !== _sysCard ? _opaque(_sys.alternateBase) : _blend(_sysSurface, _sysCard, 0.5)
    // The button of the color scheme, when it stands apart from the surface and the card. Else a field
    // has no visible shape (the button of Breeze Light is almost its card). It is then one step nearer
    // to the text than its grounds, as far as in the built-in light table. When the text does not stay
    // readable on that step, the step goes away from the text.
    readonly property color _sysField: {
        const button = _opaque(_sys.button);
        if (_minContrast(button, [_sysSurface, _sysCard]) >= 1.1)
            return button;
        const grounds = [_sysSurface, _sysCard, _sysSidebar];
        const ink = _ensureContrast(_sys.windowText, grounds, 5.4, _now.text);
        const white = Qt.rgba(1, 1, 1, 1);
        const black = Qt.rgba(0, 0, 0, 1);
        for (const toward of [ink, contrast(white, ink) > contrast(black, ink) ? white : black]) {
            const start = grounds.reduce((a, b) => contrast(b, toward) < contrast(a, toward) ? b : a);
            let mix = start;
            for (let weight = 0.01; weight <= 0.5 && _minContrast(mix, grounds) < 1.1; weight += 0.01)
                mix = _byte(_blend(start, toward, weight));
            if (_minContrast(mix, grounds) >= 1.1 && contrast(ink, mix) >= 4.5)
                return mix;
        }
        return button;
    }
    // The light desktop is also as far behind a field as in the built-in table: a picture of a layout
    // has windows with the color of a field on it.
    readonly property color _sysDesktop: {
        const black = Qt.rgba(0, 0, 0, 1);
        if (dark)
            return _blend(_sysSurface, black, 0.25);
        let back = _blend(_sysSurface, black, 0.08);
        for (let weight = 0.09; weight <= 0.2 && contrast(back, _sysField) < 1.1; weight += 0.01)
            back = _blend(_sysSurface, black, weight);
        return back;
    }
    // The text has more than 4.5 to 1 on the grounds, so that it keeps 4.5 to 1 on the track, one
    // step nearer to it.
    readonly property color _sysText: _ensureContrast(_sys.windowText, [_sysSurface, _sysCard, _sysField], 5.4, _now.text)
    // The track is one step nearer to the text than each ground, as in the built-in tables: Mid of
    // the color scheme, or a mix of the ground nearest to the text and the text. Mid can be darker
    // than the panel in the dark mode (Breeze Dark), or too near to the text to read it there.
    readonly property color _sysTrack: {
        const grounds = [_sysSurface, _sysCard, _sysField];
        const start = grounds.reduce((a, b) => contrast(b, _sysText) < contrast(a, _sysText) ? b : a);
        const raised = c => contrast(c, _sysText) < contrast(start, _sysText) && _minContrast(c, grounds) >= 1.15;
        let mix = start;
        for (let weight = 0.06; weight <= 0.5 && !raised(mix); weight += 0.01)
            mix = _byte(_blend(start, _sysText, weight));
        const mid = _opaque(_sys.mid);
        const readable = contrast(mid, _sysText) >= Math.min(4.5, contrast(mix, _sysText));
        return _sys.mid.a > 0 && raised(mid) && readable && contrast(mid, _sysField) <= 2.2 ? mid : mix;
    }
    readonly property color _sysMuted: {
        const raw = _sys.placeholderText.a > 0 ? _over(_sys.placeholderText, _sysSurface) : _blend(_sysSurface, _sysText, 0.65);
        const onGrounds = _ensureContrast(raw, [_sysSurface, _sysCard, _sysSidebar], 4.5, _sysText);
        return _ensureContrast(onGrounds, [_sysTrack], Math.min(4.5, contrast(_sysText, _sysTrack)), _sysText);
    }
    // The accent of the system keeps its hue. It is text on the panel and the card, and a fill or
    // a frame on the track and behind the panel.
    readonly property color _sysAccent: {
        const raw = _sys.accent.a > 0 ? _sys.accent : (_sys.highlight.a > 0 ? _sys.highlight : _now.blue);
        const grounds = [_sysSurface, _sysCard];
        return _toneOf(raw.a < 0.999 ? _over(raw, _sysSurface) : raw, c => _minContrast(c, grounds) >= 4.5 && _minContrast(c, [_sysTrack, _sysDesktop]) >= 3.0, [_sysSurface, _sysCard, _sysTrack]);
    }
    readonly property color _sysInk: {
        const raw = _sys.highlightedText.a > 0 ? _over(_sys.highlightedText, _sysAccent) : _now.ink;
        if (contrast(raw, _sysAccent) >= 4.5)
            return raw;
        const white = Qt.rgba(1, 1, 1, 1);
        const black = Qt.rgba(0, 0, 0, 1);
        return contrast(white, _sysAccent) >= contrast(black, _sysAccent) ? white : black;
    }

    // ── The brand colors ────────────────────────────────────────────────────
    // A component does not read these: it reads a role. They are the values of the built-in
    // theme, and the content of a page that shows the brand. The logo of the suite reads `logo`.
    readonly property color cyan: _now.cyan
    readonly property color blue: _now.blue
    readonly property color purple: _now.purple
    readonly property color rose: _now.rose
    readonly property color green: _now.green
    readonly property color amber: _now.amber

    // The spectrum does not show a state. Use it only on the edge of the shell body and in the
    // visualizer. It also gives the swatches of a color picker. With no palette it is the brand, the
    // same in the two schemes.
    // A palette gives primary, secondary, tertiary and the key color (source_color), each with 3
    // to 1 on the surface. brand_stop_0 to brand_stop_3 in the palette replace a stop as it is.
    readonly property list<color> _brandStops: ["#22D3EE", "#3B82F6", "#A855F7", "#F43F5E"]
    readonly property list<color> spectrum: {
        const from = _themed ? [_palette.primary, _palette.secondary ?? _palette.primary, _palette.tertiary ?? _palette.primary, _palette.source_color ?? _palette.primary] : null;
        const stops = [];
        for (let i = 0; i < 4; ++i) {
            const own = _palette["brand_stop_" + i];
            stops.push(own !== undefined ? own : from ? _ensureContrast(from[i], [surface], 3.0, text) : _brandStops[i]);
        }
        return stops;
    }

    // The logo of the suite. It is the cyan of the brand. With the colors of a wallpaper or of
    // another palette, it is the first stop of the spectrum. The palette can give that stop as it is,
    // with too little contrast. The logo then moves toward the text until it has 3 to 1 on the
    // surface, the sidebar and the glass. The glass counts over the worst part of the backdrop. A
    // shell also publishes the brand as a palette, with the brand stop in the two modes. The logo is
    // then the cyan too.
    readonly property color logo: {
        const stop = spectrum[0];
        if (Qt.colorEqual(stop, _brandStops[0]))
            return cyan;
        const grounds = [surface, sidebar];
        if (material === "glass" && backdropLuminance >= 0) {
            const low = backdropLuminanceLow >= 0 ? backdropLuminanceLow : backdropLuminance;
            const worst = _gamma(_luminance(text) > _luminance(surface) ? Math.max(backdropLuminanceHigh, backdropLuminance) : Math.min(low, backdropLuminance));
            grounds.push(_over(shellSurface, Qt.rgba(worst, worst, worst, 1)));
        }
        return _ensureContrast(stop, grounds, 3.0, text);
    }

    // ── Grounds, from the back forward ──────────────────────────────────────
    // Each ground in front is lighter: desktop, sidebar, surface and card. A field and a track
    // stand apart from the ground that they are on. Matugen makes a container darker in the light
    // mode, so a palette gives each ground a role for each mode.
    // In the dark mode each ground is one step of the palette lighter than the role of its name
    // would be, so that the hue of the palette shows: the surface is surface_container_high.
    // The light mode also reads one step higher. The surface is surface_container (tone 94), the
    // sidebar surface_container_high (92), the card surface (98) and the field
    // surface_container_highest (90). The desktop stays surface_dim (87).
    readonly property color desktop: _ground(["surface_container_low", "background"], ["surface_dim", "background"], _system ? _sysDesktop : _now.desktop) // behind everything
    readonly property color sidebar: _ground(["surface_container"], ["surface_container_high", "surface_container_low"], _system ? _sysSidebar : _now.sidebar) // navigation columns
    readonly property color surface: _ground(["surface_container_high", "surface_container"], ["surface_container", "surface", "background"], _system ? _sysSurface : _now.surface) // windows
    // The opacity of the shell body in the glass material. A host with its own setting binds it.
    // Light glass is almost opaque: a dark backdrop makes it gray, and a resting button then has
    // almost the color of the panel. Glass that knows its backdrop fits its color to it, so it lets
    // the same part show through in the two modes.
    property real glassOpacity: dark || backdropLuminance >= 0 ? 0.93 : 0.99
    readonly property color shellSurface: material === "glass" ? openGlassSurface(surface, glassOpacity) : surface // the shell body, panels
    readonly property color card: _ground(["surface_container_highest", "surface_container_high"], ["surface", "surface_container_lowest"], _system ? _sysCard : _now.card) // a group of rows on a window
    readonly property color field: _ground(["surface_bright", "surface_container_highest"], ["surface_container_highest", "surface_container"], _system ? _sysField : _now.field) // fields, resting buttons
    // The light track is surface_variant. Matugen often makes surface_variant almost the color of
    // surface_container_highest, the field. When the two are less than `trackDistance` apart and
    // surface_dim is farther from the field, the track is surface_dim.
    readonly property real trackDistance: 0.025
    readonly property color track: {
        const variant = _palette.surface_variant;
        const dim = _palette.surface_dim;
        if (!dark && variant !== undefined && dim !== undefined) {
            const apart = difference(variant, field);
            if (apart < trackDistance && difference(dim, field) > apart)
                return dim;
        }
        return _ground(["surface_variant", "surface_bright"], ["surface_variant", "surface_dim"], _system ? _sysTrack : _now.track);
    } // the unlit part of a control

    // ── Roles ───────────────────────────────────────────────────────────────
    readonly property color accent: _role("primary", _system ? _sysAccent : ({
            "blue": blue,
            "cyan": cyan,
            "purple": purple,
            "rose": rose
        })[accentName] ?? blue)

    // Keyboard focus and the cursor. A palette gives its secondary role, as Material does, and
    // `focusStop` chooses a stop of the spectrum instead. The system scheme gives its accent,
    // and the brand gives cyan. In every case the focus keeps 3 to 1 on each ground that it is
    // drawn on, and a distance of `focusDistance` from the accent and from the red of danger, so
    // that focus, selection and an error look different. When the color fails, its tone moves
    // toward the text. The focus of the system scheme keeps the hue of the accent. Dark
    // windows with white pages can have no such tone: the focus is then the accent.
    readonly property real focusDistance: 0.05
    readonly property list<color> _focusGrounds: [desktop, surface, card, field]
    readonly property color focus: {
        const own = _palette.focus;
        if (own !== undefined)
            return own;
        const accentNow = accent;
        const brandRed = _now.danger ?? rose;
        const red = _palette.danger ?? (_themed ? _palette.error ?? brandRed : brandRed);
        const apart = c => _minContrast(c, _focusGrounds) >= 3.0 && difference(c, accentNow) >= focusDistance && difference(c, red) >= focusDistance;
        const chosen = _focusStop >= 0 && _focusStop < 4;
        const start = chosen ? spectrum[_focusStop] : _themed ? _palette.secondary ?? accentNow : cyan;
        if (_system && !chosen && !_themed)
            return _toneOf(_sysAccent, apart, _focusGrounds);
        return _shiftUntil(start, text, apart, _focusGrounds, 3.0);
    }

    // A second selection near the first: a drop target, the other window of a swap. A palette
    // gives its tertiary role, and the system scheme and the brand give purple. Its hue first
    // turns away from the accent, so that accent, focus and target are not three tints of one
    // hue. The target keeps 3 to 1 on the surface and the card, a distance of `focusDistance`
    // from the accent and twice that distance from the focus. When the color fails, its tone
    // moves the smallest step toward the text or toward the surface that passes.
    readonly property color target: {
        const own = _palette.target;
        if (own !== undefined)
            return own;
        const accentNow = accent;
        const focusNow = focus;
        const grounds = [surface, card];
        const start = _harmonize(_themed ? _palette.tertiary ?? purple : purple, accentNow, -1, 30);
        const apart = c => _minContrast(c, grounds) >= 3.0 && difference(c, accentNow) >= focusDistance && difference(c, focusNow) >= 2 * focusDistance;
        return _nearestTone(start, apart, grounds, 3.0);
    }

    // The status colors keep their meaning: danger is red, success green, warning amber. A status
    // color is also text, so each candidate first gets 4.5 to 1 on the surface and the card. A
    // palette turns the hue toward its primary by half the angle, 15 degrees at most, as Material
    // harmonizes a color. Danger starts from the error role of the palette. When this color is not
    // `statusDistance` from the accent and the focus, the brand hue is the next candidate. Then
    // the brand hue turns away from the accent by the same angle. When no candidate passes, the
    // tone of the candidate farthest from the accent and the focus moves the smallest step that
    // passes.
    readonly property real statusDistance: 0.08
    readonly property color danger: _status("danger", _palette.error, _now.danger ?? rose) // errors, destructive actions, unread
    readonly property color success: _status("success", undefined, green) // a result that went well, and nothing else
    readonly property color warning: _status("warning", undefined, amber) // a state that needs a look: caps lock, low battery

    readonly property color text: _role("on_surface", _system ? _sysText : _now.text) // names and values
    readonly property color muted: _role("on_surface_variant", _system ? _sysMuted : _now.muted) // secondary values, idle icons
    readonly property color ink: _role("on_primary", _system ? _sysInk : _now.ink) // text and icons on a lit fill

    // ── States ──────────────────────────────────────────────────────────────
    readonly property color line: _role("line", _system ? tint(_sysText, 0.14) : _now.line) // a 1 px edge between two grounds
    readonly property color hover: _role("hover", _system ? tint(_sysText, 0.07) : _now.hover) // laid over whatever is under the pointer
    readonly property color shade: _role("shade", _now.shade) // behind a modal surface
    readonly property real selectedAlpha: 0.2
    readonly property color selected: tint(accent, selectedAlpha) // the current row of a list
    readonly property real disabled: 0.5 // the opacity of a control that cannot be used

    // The opacity of a control as a whole. A control inside a disabled part that is dim already does
    // not become dim a second time. A part that fades when it becomes disabled has a `dimsContent`
    // that is true while it is off, because its own opacity is still 1 when the fade starts. QML cannot
    // tell a control that is disabled itself from one in a disabled part. Thus the first one is at
    // full opacity for the time of the fade.
    function disabledOpacity(control: Item): real {
        if (control.enabled)
            return 1;
        for (let part = control.parent; part && !part.enabled; part = part.parent) {
            if (part.opacity < 1 || part.dimsContent === true) // qmllint disable missing-property
                return 1;
        }
        return disabled;
    }

    // The same color with a different opacity: the plate of an icon, a measurement band.
    function tint(c: color, alpha: real): color {
        return Qt.rgba(c.r, c.g, c.b, alpha);
    }

    // `c` at `alpha` over the backdrop, with its lightness moved so that it shows the lightness of
    // the opaque color over a backdrop of `backdropLuminance`. Over a gray w, a channel shows
    // a * c + (1 - a) * w. A shift d = (1 - a) * (g - w) / a of each channel, with g the gray of
    // the color's own luminance, makes that a * c + (1 - a) * g. Where white or black stops the
    // shift, the glass becomes more opaque instead.
    function glassSurface(c: color, alpha: real): color {
        if (backdropLuminance < 0 || alpha >= 1 || alpha <= 0)
            return tint(c, alpha);
        const g = _gamma(_luminance(c));
        const w = _gamma(Math.min(1, backdropLuminance));
        const d = (1 - alpha) * (g - w) / alpha;
        const shifted = [c.r + d, c.g + d, c.b + d];
        const clamped = shifted.map(v => Math.max(0, Math.min(1, v)));
        let a = alpha;
        if (clamped.some((v, i) => v !== shifted[i])) {
            const g1 = _gamma(_luminance(Qt.rgba(clamped[0], clamped[1], clamped[2], 1)));
            if (Math.abs(g1 - w) > 1e-6)
                a = Math.max(alpha, Math.min(1, (g - w) / (g1 - w)));
        }
        return Qt.rgba(clamped[0], clamped[1], clamped[2], a);
    }

    // `c` at `alpha` that lets the backdrop show through. Over the mean backdrop gray w it shows
    // the gray g of the opaque color moved a part k toward w. k is the largest from 0 to 0.6 (0.12
    // in the light mode) with which the text and the muted text keep 4.7 to 1 over the worst
    // backdrop: the lightest part behind light text, the darkest behind dark text. When no k
    // passes, the glass keeps the lightness of `c` and becomes more opaque until the text passes.
    // Without the luminance of that part, it is glassSurface(). WallpaperScheme::openGlassSurface()
    // of phosphor-theme has the same steps and bounds: change the two together.
    function openGlassSurface(c: color, alpha: real): color {
        const worstLuminance = dark ? backdropLuminanceHigh : backdropLuminanceLow;
        if (backdropLuminance < 0 || worstLuminance < 0 || alpha >= 1 || alpha <= 0)
            return glassSurface(c, alpha);
        const share = dark ? 0.6 : 0.12;
        const g = _gamma(_luminance(c));
        const w = _gamma(Math.min(1, backdropLuminance));
        // A mean beyond the worst part (a few white pixels on black) is worse.
        const lightText = _luminance(text) > _luminance(c);
        const worst = _gamma(Math.min(1, lightText ? Math.max(worstLuminance, backdropLuminance) : Math.min(worstLuminance, backdropLuminance)));
        const readable = gray => {
            const shade = Qt.rgba(gray, gray, gray, 1);
            return contrast(text, shade) >= 4.7 && contrast(muted, shade) >= 4.7;
        };
        let best = null;
        for (let i = 0; i <= 60; ++i) {
            const k = share * i / 60;
            const d = (g + k * (w - g) - alpha * g - (1 - alpha) * w) / alpha;
            const s = [c.r + d, c.g + d, c.b + d].map(v => Math.max(0, Math.min(1, v)));
            const seen = alpha * _gamma(_luminance(Qt.rgba(s[0], s[1], s[2], 1))) + (1 - alpha) * worst;
            if (readable(Math.max(0, Math.min(1, seen))))
                best = s;
        }
        if (best)
            return Qt.rgba(best[0], best[1], best[2], alpha);
        for (let i = 0; i < 20; ++i) {
            const glass = glassSurface(c, alpha + (1 - alpha) * i / 20);
            if (readable(Math.max(0, Math.min(1, glass.a * _gamma(_luminance(_opaque(glass))) + (1 - glass.a) * worst))))
                return glass;
        }
        return _opaque(c);
    }

    // The WCAG contrast ratio of two opaque colors, from 1 to 21. Text must have 4.5. The edge of a
    // control must have 3.
    function contrast(a: color, b: color): real {
        const la = _luminance(a), lb = _luminance(b);
        return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05);
    }

    function _opaque(c: color): color {
        return Qt.rgba(c.r, c.g, c.b, 1);
    }

    function _over(fg: color, bg: color): color {
        const a = Math.max(0, Math.min(1, fg.a));
        return Qt.rgba(fg.r * a + bg.r * (1 - a), fg.g * a + bg.g * (1 - a), fg.b * a + bg.b * (1 - a), 1);
    }

    // The opaque color with 8 bits for each channel, as a reader of the theme gets it. A color that
    // must keep a bound (a contrast, a distance) is tested in this form, so that the rounding of
    // the reader cannot break the bound.
    function _byte(c: color): color {
        const q = v => Math.round(Math.max(0, Math.min(1, v)) * 255) / 255;
        return Qt.rgba(q(c.r), q(c.g), q(c.b), 1);
    }

    function _blend(a: color, b: color, weight: real): color {
        const t = Math.max(0, Math.min(1, weight));
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1);
    }

    function _luminance(c: color): real {
        const channel = v => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
        return 0.2126 * channel(c.r) + 0.7152 * channel(c.g) + 0.0722 * channel(c.b);
    }

    // Adjusts `fg` toward `preferred` (or white/black when `preferred` fails) until its WCAG
    // contrast against every color in `bgs` is at least `minRatio`. The result has 8 bits for
    // each channel.
    function _ensureContrast(fg: color, bgs: var, minRatio: real, preferred: color): color {
        const base = _byte(fg.a < 0.999 ? _over(fg, bgs[0]) : fg);
        const ok = c => {
            for (let i = 0; i < bgs.length; ++i) {
                if (contrast(c, bgs[i]) < minRatio)
                    return false;
            }
            return true;
        };
        if (ok(base))
            return base;
        const minOf = c => {
            let best = 21;
            for (let i = 0; i < bgs.length; ++i)
                best = Math.min(best, contrast(c, bgs[i]));
            return best;
        };
        const white = Qt.rgba(1, 1, 1, 1);
        const black = Qt.rgba(0, 0, 0, 1);
        let target = _byte(preferred);
        if (!ok(target))
            target = minOf(white) >= minOf(black) ? white : black;
        if (!ok(target))
            return minOf(target) >= minOf(base) ? target : base;
        let lo = 0;
        let hi = 1;
        for (let step = 0; step < 12; ++step) {
            const mid = (lo + hi) * 0.5;
            if (ok(_byte(_blend(base, target, mid))))
                hi = mid;
            else
                lo = mid;
        }
        return _byte(_blend(base, target, hi));
    }

    // The distance of two colors in OKLab: 0 for the same color, about 0.02 for the smallest
    // difference that a person sees.
    function difference(a: color, b: color): real {
        const x = _oklab(a), y = _oklab(b);
        return Math.sqrt((x[0] - y[0]) ** 2 + (x[1] - y[1]) ** 2 + (x[2] - y[2]) ** 2);
    }

    function _role(name: string, fallback: color): color {
        const value = _palette[name];
        return value !== undefined ? value : fallback;
    }

    function _ground(darkRoles: list<string>, lightRoles: list<string>, fallback: color): color {
        const names = dark ? darkRoles : lightRoles;
        for (let i = 0; i < names.length; ++i) {
            const value = _palette[names[i]];
            if (value !== undefined)
                return value;
        }
        return fallback;
    }

    function _minContrast(c: color, bgs: var): real {
        let best = 21;
        for (let i = 0; i < bgs.length; ++i)
            best = Math.min(best, contrast(c, bgs[i]));
        return best;
    }

    // Moves `fg` toward `toward` until `ok` is true. When `toward` also fails, only the contrast
    // on `bgs` is kept. The result has 8 bits for each channel.
    function _shiftUntil(fg: color, toward: color, ok: var, bgs: var, minRatio: real): color {
        const base = _byte(fg);
        if (ok(base))
            return base;
        if (!ok(_byte(toward)))
            return _ensureContrast(base, bgs, minRatio, toward);
        let lo = 0;
        let hi = 1;
        for (let step = 0; step < 12; ++step) {
            const mid = (lo + hi) * 0.5;
            if (ok(_byte(_blend(base, toward, mid))))
                hi = mid;
            else
                lo = mid;
        }
        return _byte(_blend(base, toward, hi));
    }

    // The tone of `fg` nearest to it, toward the text or toward the surface, for which `ok` is
    // true. A pastel palette of the dark mode has its text near the focus: there the tone moves
    // toward the ground. When no tone passes, only the contrast on `bgs` is kept. The result has
    // 8 bits for each channel.
    function _nearestTone(fg: color, ok: var, bgs: var, minRatio: real): color {
        const base = _byte(fg);
        if (ok(base))
            return base;
        const ends = [_opaque(text), _opaque(surface)];
        for (let step = 1; step <= 32; ++step) {
            for (let i = 0; i < ends.length; ++i) {
                const c = _byte(_blend(base, ends[i], step / 32));
                if (ok(c))
                    return c;
            }
        }
        return _ensureContrast(base, bgs, minRatio, text);
    }

    function _status(name: string, start: var, brand: color): color {
        const own = _palette[name];
        if (own !== undefined)
            return own;
        if (!_themed)
            return brand;
        const grounds = [surface, card];
        const keys = [accent, focus];
        const candidates = [_harmonize(start ?? brand, accent, 1, 0), brand, _harmonize(brand, accent, -1, 0)];
        let best = candidates[0];
        let bestDistance = -1;
        for (let i = 0; i < candidates.length; ++i) {
            const c = _ensureContrast(candidates[i], grounds, 4.5, text);
            const distance = Math.min(difference(c, keys[0]), difference(c, keys[1]));
            if (distance >= statusDistance)
                return c;
            if (distance > bestDistance) {
                best = c;
                bestDistance = distance;
            }
        }
        const apart = c => _minContrast(c, grounds) >= 4.5 && Math.min(difference(c, keys[0]), difference(c, keys[1])) >= statusDistance;
        return _nearestTone(best, apart, grounds, 4.5);
    }

    function _linear(v: real): real {
        return v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
    }

    function _gamma(v: real): real {
        const x = Math.max(0, Math.min(1, v));
        return x <= 0.0031308 ? 12.92 * x : 1.055 * Math.pow(x, 1 / 2.4) - 0.055;
    }

    function _oklab(c: color): var {
        const r = _linear(c.r), g = _linear(c.g), b = _linear(c.b);
        const l = Math.cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
        const m = Math.cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
        const s = Math.cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
        return [0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s, 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s, 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s];
    }

    // An OKLCH color in sRGB. Outside the gamut the chroma becomes smaller until it fits.
    function _fromOklch(lightness: real, chroma: real, hue: real): color {
        let c = chroma;
        for (let step = 0; step < 24; ++step) {
            const a = c * Math.cos(hue), b = c * Math.sin(hue);
            const l = Math.pow(lightness + 0.3963377774 * a + 0.2158037573 * b, 3);
            const m = Math.pow(lightness - 0.1055613458 * a - 0.0638541728 * b, 3);
            const s = Math.pow(lightness - 0.0894841775 * a - 1.2914855480 * b, 3);
            const r = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s;
            const g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s;
            const bl = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s;
            const inside = v => v >= -0.0001 && v <= 1.0001;
            if ((inside(r) && inside(g) && inside(bl)) || step === 23)
                return Qt.rgba(_gamma(r), _gamma(g), _gamma(bl), 1);
            c *= 0.85;
        }
        return Qt.rgba(0, 0, 0, 1);
    }

    // The first tone of `fg`, with its hue, for which `ok` is true: lighter in the dark mode and
    // darker in the light mode, or the other way when that has no such tone. When no tone passes,
    // the tone with the most contrast on `bgs`. A color that passes stays as it is. The result has
    // 8 bits for each channel.
    function _toneOf(fg: color, ok: var, bgs: var): color {
        const base = _byte(fg);
        if (ok(base))
            return base;
        const x = _oklab(base);
        const chroma = Math.sqrt(x[1] * x[1] + x[2] * x[2]);
        const hue = Math.atan2(x[2], x[1]);
        const step = 1 / 256;
        let best = base;
        for (const way of dark ? [step, -step] : [-step, step]) {
            for (let tone = x[0] + way; ; tone += way) {
                const end = tone <= 0 || tone >= 1;
                const c = end ? Qt.rgba(way > 0 ? 1 : 0, way > 0 ? 1 : 0, way > 0 ? 1 : 0, 1) : _byte(_fromOklch(tone, chroma, hue));
                if (ok(c))
                    return c;
                if (_minContrast(c, bgs) > _minContrast(best, bgs))
                    best = c;
                if (end)
                    break;
            }
        }
        return best;
    }

    // Turns the hue of `c` toward the hue of `key` (`direction` 1) or away from it (-1), by half
    // the angle and 15 degrees at most. A hue that turns away and is nearer than `apart` degrees
    // to the key turns `apart` degrees. The target gives 30, so that it does not stay a tint of
    // the accent, and the status colors give 0. The lightness and the chroma stay.
    function _harmonize(c: color, key: color, direction: int, apart: real): color {
        const x = _oklab(c), k = _oklab(key);
        const chroma = Math.sqrt(x[1] * x[1] + x[2] * x[2]);
        const hue = Math.atan2(x[2], x[1]);
        let delta = Math.atan2(k[2], k[1]) - hue;
        while (delta > Math.PI)
            delta -= 2 * Math.PI;
        while (delta < -Math.PI)
            delta += 2 * Math.PI;
        const near = apart * Math.PI / 180;
        if (direction < 0 && Math.abs(delta) < near)
            return _fromOklch(x[0], chroma, hue - (delta > 0 ? 1 : -1) * near);
        const turn = direction * Math.sign(delta) * Math.min(Math.abs(delta) / 2, 15 * Math.PI / 180);
        return _fromOklch(x[0], chroma, hue + turn);
    }
}

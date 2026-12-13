// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick

// Color. A surface is dark and does not move. Color shows a state.
//
// A component reads the roles below and does not contain a color value. The values are in
// `palettes`, one table for each scheme, or read from the active Qt platform palette when
// `scheme` is "system". Thus the guide can show each scheme, and a component does not know its
// scheme. The brand colors are the colors in branding/palette/phosphor.toml.
QtObject {
    id: theme

    // ── Inputs: an app or a settings page writes these ──────────────────────
    property string scheme: "dark" // "dark", "light" or "system"
    property string accentName: "blue" // "blue", "cyan", "purple" or "rose"
    property bool glow: true
    // The material of the shell: "solid", or "glass". Glass lets a small part of the desktop show
    // through the bar and its panels. The compositor adds the blur. A window of an app is solid.
    property string material: "glass"

    // A palette with the role names of matugen (background, surface, primary, on_surface) or
    // Theme state and status names (focus, danger, success, warning, line, hover, shade). A role
    // in this palette replaces the scheme value. A wallpaper palette or a platform bridge reaches
    // each component in this way. The default is empty.
    property var palette: ({})

    readonly property SystemPalette _sys: SystemPalette {
        colorGroup: SystemPalette.Active
    }
    readonly property bool _system: scheme === "system"

    readonly property bool dark: {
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
    // contrast of 4.5 to 1 or more. A color with alpha has the format #AARRGGBB.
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
                "green": "#059669",
                "amber": "#B45309",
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
    readonly property color _sysDesktop: dark ? _blend(_sysSurface, Qt.rgba(0, 0, 0, 1), 0.25) : _blend(_sysSurface, Qt.rgba(0, 0, 0, 1), 0.08)
    readonly property color _sysSidebar: _sys.alternateBase.a > 0 && _opaque(_sys.alternateBase) !== _sysCard ? _opaque(_sys.alternateBase) : _blend(_sysSurface, _sysCard, 0.5)
    readonly property color _sysField: _opaque(_sys.button)
    readonly property color _sysTextRaw: _opaque(_sys.windowText)
    readonly property color _sysTrack: {
        const mid = _opaque(_sys.mid);
        if (_sys.mid.a > 0 && mid !== _sysSurface && mid !== _sysField && contrast(mid, _sysField) <= 2.2)
            return mid;
        return _blend(_sysField, _sysTextRaw, dark ? 0.12 : 0.14);
    }
    readonly property color _sysText: _ensureContrast(_sys.windowText, [_sysSurface, _sysCard, _sysField], 4.5, _now.text)
    readonly property color _sysMuted: {
        const raw = _sys.placeholderText.a > 0 ? _over(_sys.placeholderText, _sysSurface) : _blend(_sysSurface, _sysText, 0.65);
        const onGrounds = _ensureContrast(raw, [_sysSurface, _sysCard, _sysSidebar], 4.5, _sysText);
        return _ensureContrast(onGrounds, [_sysTrack], 3.0, _sysText);
    }
    readonly property color _sysAccent: {
        const raw = _sys.accent.a > 0 ? _sys.accent : (_sys.highlight.a > 0 ? _sys.highlight : _now.blue);
        return _ensureContrast(raw, [_sysSurface, _sysTrack], 3.0, _now.blue);
    }
    readonly property color _sysFocus: _ensureContrast(_sysAccent, [_sysSurface], 3.0, _now.cyan)
    readonly property color _sysInk: {
        const raw = _sys.highlightedText.a > 0 ? _over(_sys.highlightedText, _sysAccent) : _now.ink;
        if (contrast(raw, _sysAccent) >= 4.5)
            return raw;
        const white = Qt.rgba(1, 1, 1, 1);
        const black = Qt.rgba(0, 0, 0, 1);
        return contrast(white, _sysAccent) >= contrast(black, _sysAccent) ? white : black;
    }

    // ── Light: the four brand stops, and two that only ever mean a result ───
    readonly property color cyan: _now.cyan
    readonly property color blue: _now.blue
    readonly property color purple: _now.purple
    readonly property color rose: _now.rose
    readonly property color green: _now.green
    readonly property color amber: _now.amber

    // The spectrum is the brand and does not show a state. Use it only on the edge of the shell
    // body and in the logos. It is the same in the two schemes.
    readonly property list<color> spectrum: [_role("brand_stop_0", "#22D3EE"), _role("brand_stop_1", "#3B82F6"), _role("brand_stop_2", "#A855F7"), _role("brand_stop_3", "#F43F5E")]

    // ── Grounds, from the back forward ──────────────────────────────────────
    readonly property color desktop: _role("background", _system ? _sysDesktop : _now.desktop) // behind everything
    readonly property color sidebar: _role("surface_container_low", _system ? _sysSidebar : _now.sidebar) // navigation columns
    readonly property color surface: _role("surface_container", _system ? _sysSurface : _now.surface) // windows
    readonly property real glassOpacity: 0.93
    readonly property color shellSurface: tint(surface, material === "glass" ? glassOpacity : 1) // the shell body, panels
    readonly property color card: _role("surface", _system ? _sysCard : _now.card) // a group of rows on a window
    readonly property color field: _role("surface_container_high", _system ? _sysField : _now.field) // fields, resting buttons
    readonly property color track: _role("surface_container_highest", _system ? _sysTrack : _now.track) // the unlit part of a control

    // ── Roles ───────────────────────────────────────────────────────────────
    readonly property color accent: _role("primary", _system ? _sysAccent : ({
            "blue": blue,
            "cyan": cyan,
            "purple": purple,
            "rose": rose
        })[accentName] ?? blue)
    readonly property color focus: _role("focus", _system ? _sysFocus : cyan) // keyboard focus, the focused window, the cursor
    readonly property color danger: _role("danger", rose) // errors, destructive actions, unread
    readonly property color success: _role("success", green) // a result that went well, and nothing else
    readonly property color warning: _role("warning", amber) // a state that needs a look: caps lock, low battery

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

    // The same color with a different opacity: the plate of an icon, a measurement band.
    function tint(c: color, alpha: real): color {
        return Qt.rgba(c.r, c.g, c.b, alpha);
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

    function _blend(a: color, b: color, weight: real): color {
        const t = Math.max(0, Math.min(1, weight));
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1);
    }

    function _luminance(c: color): real {
        const channel = v => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
        return 0.2126 * channel(c.r) + 0.7152 * channel(c.g) + 0.0722 * channel(c.b);
    }

    // Adjusts `fg` toward `preferred` (or white/black when `preferred` fails) until its WCAG
    // contrast against every color in `bgs` is at least `minRatio`.
    function _ensureContrast(fg: color, bgs: var, minRatio: real, preferred: color): color {
        const base = fg.a < 0.999 ? _over(fg, bgs[0]) : _opaque(fg);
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
        let target = _opaque(preferred);
        if (!ok(target))
            target = minOf(white) >= minOf(black) ? white : black;
        if (!ok(target))
            return minOf(target) >= minOf(base) ? target : base;
        let lo = 0;
        let hi = 1;
        for (let step = 0; step < 12; ++step) {
            const mid = (lo + hi) * 0.5;
            if (ok(_blend(base, target, mid)))
                hi = mid;
            else
                lo = mid;
        }
        return _blend(base, target, hi);
    }

    function _role(name: string, fallback: color): color {
        const value = palette[name];
        return value !== undefined ? value : fallback;
    }
}

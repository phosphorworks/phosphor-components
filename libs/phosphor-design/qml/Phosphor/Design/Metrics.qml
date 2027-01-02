// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick

// Space, size, shape and type. Each distance in a component is one of these values.
QtObject {
    id: metrics

    // ── Inputs ──────────────────────────────────────────────────────────────
    property real corners: 16 // the bar's radius; every other radius follows it
    property string density: "comfortable" // or "compact"
    property int spread: 10 // the space between two surfaces of the shell, not the gap of the windows
    // The families that the user selected for the interface, and for values, keys and code. Empty, or
    // a family that is not installed: the font of the design. Each text follows a change at once.
    property string uiFont: ""
    property string monoFont: ""
    // The text size that the user selected: 1 is the size of the design. Each text size and each line
    // height follows it at once. The heights of the controls stay, and they have room for text from 0.9 to 1.15.
    // The value must be more than 0.
    property real textScale: 1

    readonly property bool compact: density === "compact"

    // ── Space: the ramp ─────────────────────────────────────────────────────
    // Each gap, inset and margin is a step of this ramp. A distance that is not on the ramp is an
    // error. The exception is a dimension of one component, for example the travel of a switch.
    // Keep such a dimension in that component.
    readonly property int space2: 2
    readonly property int space4: 4
    readonly property int space6: 6
    readonly property int space8: 8
    readonly property int space10: 10
    readonly property int space12: 12
    readonly property int space16: 16
    readonly property int space20: 20
    readonly property int space24: 24
    readonly property int space32: 32
    readonly property int space48: 48
    readonly property list<int> spaceRamp: [2, 4, 6, 8, 10, 12, 16, 20, 24, 32, 48]

    // ── Space: what the steps are for ───────────────────────────────────────
    // Use these names. Use a step directly only inside one component.
    readonly property int gap: space8 // between siblings: tiles, buttons, cards in a list
    readonly property int gapLoose: space12 // between groups: cards on a page
    readonly property int gapSection: space24 // between the sections of a page
    readonly property int pad: space12 // from the edge of a surface to its content
    readonly property int padCard: space16 // from the side of a card to its rows
    readonly property int padControl: space12 // from the side of a control to its label
    readonly property int padRow: space10 // from the side of a list row to its icon
    readonly property int iconGap: space10 // between an icon and the text it belongs to
    readonly property int pageMargin: space24 // from the edge of a window to its content
    readonly property int screenInset: spread + space2 // from the edge of the screen to the bar
    readonly property int surfaceGap: spread // between two surfaces that do not touch

    // ── Size ────────────────────────────────────────────────────────────────
    readonly property int barHeight: compact ? 36 : 44
    readonly property int controlHeight: compact ? 26 : 30 // buttons, segmented controls
    readonly property int fieldHeight: compact ? 34 : 40 // text fields
    readonly property int rowHeight: compact ? 42 : 50 // a setting: label on one side, control on the other
    readonly property int listRowHeight: compact ? 38 : 44 // something you pick from a list
    readonly property int navRowHeight: compact ? 28 : 32 // a page in a sidebar
    readonly property int tileHeight: compact ? 46 : 54
    readonly property int targetMin: 28 // nothing you can press is smaller than this
    readonly property int sidebarWidth: 236
    readonly property int pageWidth: 640 // the widest a column of settings grows
    readonly property int readingWidth: 620 // the widest a paragraph grows
    readonly property int sidePanelWidth: 400 // the widest a panel beside a dialog grows
    readonly property int navIndent: space16 // one step in, for a page under a category

    readonly property int iconSmall: 16 // inside a control or a row of settings
    readonly property int iconSize: 18 // the bar, tiles, shell lists
    readonly property int iconLarge: 22 // a mark, an empty state

    // ── Shape ───────────────────────────────────────────────────────────────
    // An inner radius is the outer radius minus the padding. Thus the steps are 6 (inner), 10
    // (control), 14 (card, window) and 20 (surface).
    readonly property real scale: corners / 16
    readonly property real radiusInner: 6 * scale
    readonly property real radiusControl: 10 * scale
    readonly property real radiusCard: 14 * scale
    readonly property real radiusSurface: 20 * scale

    readonly property real lineWidth: 1 // the edge between two grounds
    readonly property real markEdge: 1.5 // the edge of a check box and of a radio button
    readonly property real focusWidth: 2 // the focus ring
    readonly property real markerWidth: 3 // the bar at the edge of a current item
    readonly property real focusOffset: 4 // the ring stands this far off the control: a 2 px gap of the ground
    readonly property real iconStroke: 1.7 // on the 24 unit icon grid
    readonly property real rimWidth: 1.2 // the spectrum edge of the shell body

    // The scale of a control while the pointer presses it.
    readonly property real pressScale: 0.94
    readonly property real pressScaleSmall: 0.9 // for a target near the minimum size

    // ── Type ────────────────────────────────────────────────────────────────
    // Six sizes and two weights. Each size has its line height.
    // The library has the two fonts of the design, Manrope and JetBrains Mono, in its resources.
    readonly property string fontUi: _fonts?.ui ?? Qt.application.font.family // qmllint disable missing-property
    readonly property string fontMono: _fonts?.mono ?? "monospace" // qmllint disable missing-property

    readonly property int textCaption: textSize("textCaption", textScale) // a category in a list, a time stamp
    readonly property int textLabel: textSize("textLabel", textScale) // inside a compact control: a segment, a tab, a key
    readonly property int textBody: textSize("textBody", textScale) // the default: settings, buttons, messages
    readonly property int textRow: textSize("textRow", textScale) // what you read to choose: list rows, fields
    readonly property int textHeading: textSize("textHeading", textScale) // the name of a thing that owns a surface
    readonly property int textTitle: textSize("textTitle", textScale) // the name of a page
    readonly property int textDisplay: textSize("textDisplay", textScale) // the clock of the lock screen, and no other text

    readonly property int lineCaption: textSize("lineCaption", textScale)
    readonly property int lineLabel: textSize("lineLabel", textScale)
    readonly property int lineBody: textSize("lineBody", textScale)
    readonly property int lineRow: textSize("lineRow", textScale)
    readonly property int lineHeading: textSize("lineHeading", textScale)
    readonly property int lineTitle: textSize("lineTitle", textScale)
    readonly property int lineDisplay: textSize("lineDisplay", textScale)

    readonly property int weightBody: Font.Medium // 500: running text and values
    // 600: names, and anything you can press. A font with no 600 gives its next heavier weight. Use
    // the weight that belongs to the font of the text, because the two fonts can differ.
    readonly property int weightStrong: _fonts?.uiStrongWeight ?? Font.DemiBold // qmllint disable missing-property
    readonly property int weightStrongMono: _fonts?.monoStrongWeight ?? Font.DemiBold // qmllint disable missing-property

    // The C++ side of the fonts (DesignFonts). Null where a program loads the module from its source
    // files and does not register the type: the text then has the font of the application.
    property QtObject _fonts: null
    Component.onCompleted: {
        const component = Qt.createComponent("Phosphor.Design", "DesignFonts", Component.PreferSynchronous, metrics);
        if (component.status === Component.Ready)
            _fonts = component.createObject(metrics, {
                "uiFont": Qt.binding(() => metrics.uiFont),
                "monoFont": Qt.binding(() => metrics.monoFont)
            });
        component.destroy();
    }

    // The sizes of the design, before the scale.
    readonly property var _textSizes: ({
            "textCaption": 11,
            "textLabel": 12,
            "textBody": 13,
            "textRow": 14,
            "textHeading": 15,
            "textTitle": 22,
            "textDisplay": 88,
            "lineCaption": 14,
            "lineLabel": 16,
            "lineBody": 18,
            "lineRow": 20,
            "lineHeading": 20,
            "lineTitle": 28,
            "lineDisplay": 96
        })

    // The size `name`, for example "textBody", at another scale than `textScale`: for a component with a
    // scale of its own.
    function textSize(name: string, scale: real): int {
        return Math.round(_textSizes[name] * scale);
    }

    // The text of a number in `locale`, a Locale. A number with four digits has no separator: "1000" and "10,000".
    function numberText(number: real, locale: var, decimals: int): string {
        const text = number.toLocaleString(locale, "f", decimals);
        return Math.abs(Number(number.toFixed(decimals))) < 10000 ? text.split(locale.groupSeparator).join("") : text;
    }

    // The common languages that write "58 %" and not "58%" in the Unicode CLDR. Each other language
    // gets "58%".
    readonly property list<string> _spacedPercent: ["be", "br", "ca", "cs", "da", "de", "dsb", "es", "fi", "fo", "fr", "gl", "hr", "hsb", "lb", "lt", "mk", "nb", "nn", "no", "ro", "ru", "se", "sk", "sl", "smn", "sv", "tk"]

    // The gap between a number and its unit. A percent sign has no gap, unless the language of the
    // locale writes one. Each other unit has a gap. `localeName` is the `name` of a Locale.
    function unitGap(unit: string, localeName: string): real {
        if (unit === "")
            return 0;
        if (unit !== "%")
            return space4;

        const parts = localeName.split("_");
        const language = parts[0];
        const territory = parts[parts.length - 1];
        // In the CLDR, Switzerland, Liechtenstein and the Spanish of the Americas write no gap. The few
        // other Spanish locales outside es_ES, such as es_PH, get no gap here, but the CLDR has one.
        if (territory === "CH" || territory === "LI" || (language === "es" && parts.length > 1 && territory !== "ES"))
            return 0;
        return _spacedPercent.includes(language) ? space4 : 0;
    }
}

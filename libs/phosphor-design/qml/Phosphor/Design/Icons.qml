// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick

// The set of symbolic icons, as SVG path data on a 24 unit grid. Icon draws them.
//
// An entry is { d, fill, box }. With `fill`, Icon fills the shape and draws no stroke. `box` is [x,
// y, size] for a drawing that is not on the 24 unit grid (the logos).
//
// The set holds the symbols and the logo of the suite. An app adds its own logo with register()
// before it shows the logo:
//
//   Icons.register("example", { "d": "M...Z", "fill": true, "box": [0, 0, 1024] })
QtObject {
    readonly property var set: Object.assign({}, _builtIn, _registered)

    readonly property var _builtIn: _build()
    property var _registered: ({})

    function has(name: string): bool {
        return set[name] !== undefined;
    }

    // Adds the entry `name`, or replaces it. `fill` is true and `box` is the 24 unit grid when the
    // entry does not set them.
    function register(name: string, entry: var) {
        const all = Object.assign({}, _registered);
        all[name] = {
            "d": entry.d,
            "fill": entry.fill ?? true,
            "box": entry.box ?? [0, 0, 24]
        };
        _registered = all;
    }

    function _circle(cx, cy, r) {
        return `M${cx - r} ${cy}a${r} ${r} 0 1 0 ${2 * r} 0a${r} ${r} 0 1 0 ${-2 * r} 0z`;
    }

    function _rect(x, y, w, h, r) {
        return `M${x + r} ${y}h${w - 2 * r}a${r} ${r} 0 0 1 ${r} ${r}v${h - 2 * r}a${r} ${r} 0 0 1 ${-r} ${r}h${-(w - 2 * r)}a${r} ${r} 0 0 1 ${-r} ${-r}v${-(h - 2 * r)}a${r} ${r} 0 0 1 ${r} ${-r}z`;
    }

    function _build() {
        const c = _circle, r = _rect;
        // The frame of a window or of an area of panes.
        const pane = r(3, 4, 18, 16, 3);
        const stroke = {
            // status
            "wifi": "M3 9a14 14 0 0 1 18 0M6.5 12.5a9 9 0 0 1 11 0M9.5 16a5 5 0 0 1 5 0" + c(12, 19.5, 0.5),
            "wifiOff": "M3 9a14 14 0 0 1 18 0M6.5 12.5a9 9 0 0 1 11 0M9.5 16a5 5 0 0 1 5 0M4 3l17 18",
            "bluetooth": "M7 7l10 10-5 4V3l5 4L7 17",
            "moon": "M20 15A9 9 0 0 1 9 4a9 9 0 1 0 11 11Z",
            "sun": c(12, 12, 4) + "M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.5 1.5M17.5 17.5L19 19M5 19l1.5-1.5M17.5 6.5L19 5",
            "bulb": "M9 18h6M10 21h4M12 3a6 6 0 0 0-4 10.5c.7.7 1 1.5 1 2.5h6c0-1 .3-1.8 1-2.5A6 6 0 0 0 12 3Z",
            "volume": "M4 9h4l5-4v14l-5-4H4zM16.5 9.5a3.5 3.5 0 0 1 0 5M19 7a7.5 7.5 0 0 1 0 10",
            "volumeLow": "M4 9h4l5-4v14l-5-4H4zM16.5 9.5a3.5 3.5 0 0 1 0 5",
            "volumeMute": "M4 9h4l5-4v14l-5-4H4zM17 9.5l4 5M21 9.5l-4 5",
            "airplane": "M12 3c1 0 1.5 1.5 1.5 3v3.5l7 4v2l-7-2V18l2 1.5V21l-3.5-1L8.5 21v-1.5l2-1.5v-4.5l-7 2v-2l7-4V6c0-1.5.5-3 1.5-3Z",
            "contrast": c(12, 12, 9) + "M12 3v18M12 8h7.5M12 12h9M12 16h7.5",
            "eye": "M2 12s4-7 10-7 10 7 10 7-4 7-10 7S2 12 2 12Z" + c(12, 12, 3),
            "eyeOff": "M2 12s4-7 10-7 10 7 10 7-4 7-10 7S2 12 2 12Z" + c(12, 12, 3) + "M4 3l17 18",
            "battery": r(2, 7, 18, 10, 3) + "M23 10.5v3M6 11v2M9.5 11v2M13 11v2",
            "batteryCharging": r(2, 7, 18, 10, 3) + "M23 10.5v3M12 9l-3 3.5h4L10 16",
            "bolt": "M13 3L5 13h6l-1 8 8-10h-6Z",
            "leaf": "M5 19c0-9 5-14 15-14 0 10-5 15-14 14M5 19c3-5 6-8 10-10",
            "bell": "M5 10a7 7 0 0 1 14 0v5l2 3H3l2-3ZM10 21h4",
            "bellOff": "M5 10a7 7 0 0 1 14 0v5l2 3H3l2-3ZM10 21h4M4 3l17 18",
            "power": "M12 2v10M6 5a9 9 0 1 0 12 0",
            "lock": r(5, 10, 14, 11, 3) + "M8 10V7a4 4 0 0 1 8 0v3",
            "unlock": r(5, 10, 14, 11, 3) + "M8 10V7a4 4 0 0 1 7.6-1.8",
            "cup": "M4 9h13v6a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5ZM17 10.5h1.5a2.25 2.25 0 0 1 0 4.5H17M8 3v3M13 3v3",
            "sleep": "M4 11h6l-6 8h6M14 4h6l-6 8h6",
            "hibernate": "M12 3v18M4.2 7.5l15.6 9M4.2 16.5l15.6-9M9.5 4.5l2.5 2 2.5-2M9.5 19.5l2.5-2 2.5 2",
            "restart": "M20 12a8 8 0 1 1-2.5-5.8M20 3v5h-5",
            "logout": "M10 4H5v16h5M15 8l4 4-4 4M9 12h10",
            // navigation and actions
            "search": c(10, 10, 7) + "M15 15l6 6",
            "chevronRight": "M9 6l6 6-6 6",
            "chevronLeft": "M15 6l-6 6 6 6",
            "chevronDown": "M6 9l6 6 6-6",
            "chevronUp": "M6 15l6-6 6 6",
            "back": "M20 12H5M11 6l-6 6 6 6",
            "send": "M5 12h14M13 6l6 6-6 6",
            "check": "M5 12l4 4L19 6",
            "close": "M6 6l12 12M18 6L6 18",
            "minimize": "M6 12h12",
            "maximize": r(6, 6, 12, 12, 2.5),
            "plus": "M12 5v14M5 12h14",
            "minus": "M5 12h14",
            "more": c(5, 12, 0.8) + c(12, 12, 0.8) + c(19, 12, 0.8),
            "copy": r(8, 8, 12, 12, 2.5) + "M16 8V6a2 2 0 0 0-2-2H6a2 2 0 0 0-2 2v8a2 2 0 0 0 2 2h2",
            "paste": r(5, 5, 14, 16, 2.5) + r(9, 3, 6, 4, 1.5),
            "cut": c(6, 6, 3) + c(6, 18, 3) + "M20 4L8.1 15.9M14.5 14.5L20 20M8.1 8.1L12 12",
            "trash": "M4 7h16M9 7V4h6v3M6 7l1 13h10l1-13M10 11v6M14 11v6",
            "undo": "M9 6L4 11l5 5M4 11h10a5 5 0 0 1 0 10h-3",
            "redo": "M15 6l5 5-5 5M20 11H10a5 5 0 0 0 0 10h3",
            "grid": r(3, 3, 18, 18, 3) + "M3 9h18M3 15h18M9 3v18M15 3v18",
            "magnet": "M6 4v8a6 6 0 0 0 12 0V4h-4v8a2 2 0 0 1-4 0V4zM6 8h4M14 8h4",
            "expand": "M12 3v6M12 15v6M3 12h6M15 12h6M9.5 5.5L12 3l2.5 2.5M9.5 18.5L12 21l2.5-2.5M5.5 9.5L3 12l2.5 2.5M18.5 9.5L21 12l-2.5 2.5",
            "reply": "M10 6L4 12l6 6M4 12h9a7 7 0 0 1 7 7",
            "pin": "M9 4h6l-1 6 3 3v2H7v-2l3-3ZM12 15v6",
            "filter": "M4 5h16l-6 8v6l-4-2v-4Z",
            "link": "M10 14a4 4 0 0 0 6 0l3-3a4 4 0 0 0-6-6l-1 1M14 10a4 4 0 0 0-6 0l-3 3a4 4 0 0 0 6 6l1-1",
            "external": "M14 4h6v6M20 4l-9 9M18 14v5a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V7a1 1 0 0 1 1-1h5",
            "upload": "M12 20V9M7 14l5-5 5 5M5 4h14",
            "home": "M4 11l8-7 8 7v9h-5v-6H9v6H4Z",
            "star": "M12 3l2.7 5.7 6.3.8-4.6 4.3 1.2 6.2L12 17l-5.6 3 1.2-6.2L3 9.5l6.3-.8Z",
            "help": c(12, 12, 9) + "M9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-.7.4-1 1-1 1.7" + c(12, 17, 0.4),
            "fullscreen": "M4 9V4h5M15 4h5v5M20 15v5h-5M9 20H4v-5",
            "grip": c(9, 6, 0.6) + c(15, 6, 0.6) + c(9, 12, 0.6) + c(15, 12, 0.6) + c(9, 18, 0.6) + c(15, 18, 0.6),
            "info": c(12, 12, 9) + "M12 11v6" + c(12, 7.5, 0.4),
            "warning": "M12 4l9.5 16h-19ZM12 10v5" + c(12, 17.5, 0.4),
            "tune": "M4 7h10M18 7h2M4 17h2M10 17h10" + c(16, 7, 2) + c(8, 17, 2),
            // placement
            "zones": r(3, 3, 8, 18, 2) + r(14, 3, 7, 8, 2) + r(14, 14, 7, 7, 2),
            "tiling": r(3, 4, 18, 16, 3) + "M12 4v16M12 12h9",
            "scrolling": r(8, 4, 8, 16, 2) + "M3 7v10M21 7v10",
            "bar": r(3, 4, 18, 5, 2.5) + r(3, 13, 18, 7, 2.5),
            "window": r(3, 4, 18, 16, 3) + "M3 9h18",
            "tabs": "M3 10V6a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2Z",
            "float": r(8, 3, 13, 11, 2.5) + "M5 9H4a1 1 0 0 0-1 1v9a1 1 0 0 0 1 1h11a1 1 0 0 0 1-1v-2",
            "splitRight": r(3, 4, 18, 16, 3) + "M12 4v16",
            "splitDown": r(3, 4, 18, 16, 3) + "M3 12h18",
            "layers": "M12 4l9 5-9 5-9-5ZM3 14l9 5 9-5",
            // panes, tabs and windows
            "panes": pane + "M12 4v16",
            "paneRight": pane + "M12 4v16M14.5 12h4M16.5 10v4",
            "paneLeft": pane + "M12 4v16M5.5 12h4M7.5 10v4",
            "paneDown": pane + "M3 12h18M10 16h4M12 14v4",
            "paneUp": pane + "M3 12h18M10 8h4M12 6v4",
            "equalize": pane + "M9 4v16M15 4v16",
            "zoomPane": pane + "M8.5 15.5l7-7M11.5 8.5h4v4M8.5 11.5v4h4",
            "tabNew": "M3 10V6a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2ZM12 11.5v5M9.5 14h5",
            "windowNew": pane + "M3 9h18M12 12v5M9.5 14.5h5",
            "detach": r(3, 10, 11, 11, 2.5) + "M15 9l5-5M15 4h5v5",
            "closeOthers": r(3, 9, 12, 12, 2.5) + "M16.5 3.5l4.5 4.5M21 3.5l-4.5 4.5",
            "closeLeft": "M19 5v14M5 8l8 8M13 8l-8 8",
            "closeRight": "M5 5v14M11 8l8 8M19 8l-8 8",
            "broadcast": "M3 12h18M10 12c3 0 3-6 6-6h5M10 12c3 0 3 6 6 6h5",
            "plug": "M9 3v5M15 3v5M6 8h12v3a6 6 0 0 1-12 0ZM12 17v4",
            "unplug": "M9 3v5M15 3v5M6 8h12v3a6 6 0 0 1-12 0ZM12 17v4M4 3l17 18",
            // the views of a list of items
            "viewDetails": c(4.5, 6, 0.6) + c(4.5, 12, 0.6) + c(4.5, 18, 0.6) + "M9 6h11M9 12h11M9 18h11",
            "viewList": "M4 6h6M4 12h6M4 18h6M14 6h6M14 12h6M14 18h6",
            "viewIcons": r(4, 4, 6.5, 6.5, 1.5) + r(13.5, 4, 6.5, 6.5, 1.5) + r(4, 13.5, 6.5, 6.5, 1.5) + r(13.5, 13.5, 6.5, 6.5, 1.5),
            "viewThumbnails": r(3, 4, 8, 10, 2) + r(13, 4, 8, 10, 2) + "M4.5 19h5M14.5 19h5",
            // text and output
            "selectAll": "M4 6V5a1 1 0 0 1 1-1h1M10 4h4M18 4h1a1 1 0 0 1 1 1v1M20 10v4M20 18v1a1 1 0 0 1-1 1h-1M14 20h-4M6 20H5a1 1 0 0 1-1-1v-1M4 14v-4" + r(8, 8, 8, 8, 1.5),
            "code": "M8 7l-5 5 5 5M16 7l5 5-5 5M13.5 5l-3 14",
            "clear": "M8 20l-4.5-4.5a2 2 0 0 1 0-2.8l8.7-8.7a2 2 0 0 1 2.8 0l5.5 5.5a2 2 0 0 1 0 2.8L13 20M21 20H8M7 10.2l7.9 7.9",
            "clearHistory": "M4 6h16M4 11h9M4 16h6M15 14l5 5M20 14l-5 5",
            "save": "M6 3h8l4 4v14H6zM14 3v4h4M12 11v6M9.5 14.5L12 17l2.5-2.5",
            "script": "M6 3h8l4 4v14H6zM14 3v4h4M10.5 12l-2 2.5 2 2.5M13.5 12l2 2.5-2 2.5",
            "fontLarger": "M3 19L8.5 5 14 19M5 14.5h7M16 8h5M18.5 5.5v5",
            "fontSmaller": "M3 19L8.5 5 14 19M5 14.5h7M16 8h5",
            "fontReset": "M3 19L8.5 5 14 19M5 14.5h7M16 6.5h5M16 9.5h5",
            "tag": "M4 4h8l8.5 8.5a1.5 1.5 0 0 1 0 2l-6 6a1.5 1.5 0 0 1-2 0L4 12Z" + c(8.5, 8.5, 0.8),
            "commands": r(3, 4, 18, 6, 2.5) + "M6 15h12M6 19h8",
            "package": "M12 3l8 4.5v9L12 21l-8-4.5v-9ZM4 7.5l8 4.5 8-4.5M12 12v9",
            // direction
            "arrowLeft": "M20 12H5M11 6l-6 6 6 6",
            "arrowRight": "M5 12h14M13 6l6 6-6 6",
            "arrowUp": "M12 20V5M6 11l6-6 6 6",
            "arrowDown": "M12 4v15M6 13l6 6 6-6",
            "swap": "M4 8h15M15 4l4 4-4 4M20 16H5M9 12l-4 4 4 4",
            "swapVertical": "M8 4v15M4 15l4 4 4-4M16 20V5M12 9l4-4 4 4",
            "resizeH": "M3 12h18M7 8l-4 4 4 4M17 8l4 4-4 4",
            "resizeV": "M12 3v18M8 7l4-4 4 4M8 17l4 4 4-4",
            "rotateCw": "M20 12a8 8 0 1 1-2.5-5.8M20 3v5h-5" + r(9.5, 9.5, 5, 5, 1.2),
            "rotateCcw": "M4 12a8 8 0 1 0 2.5-5.8M4 3v5h5" + r(9.5, 9.5, 5, 5, 1.2),
            "chevronsUp": "M6 12l6-6 6 6M6 18l6-6 6 6",
            "chevronsDown": "M6 6l6 6 6-6M6 12l6 6 6-6",
            "toTop": "M12 20V9M7 14l5-5 5 5M5 4h14",
            "toBottom": "M12 4v11M7 10l5 5 5-5M5 20h14",
            // events
            "flag": "M5 21V4M5 4h11l-2 4.5 2 4.5H5",
            "activity": "M3 12h4l2.5-7 5 14 2.5-7h4",
            "hourglass": "M6 3h12M6 21h12M7 3c0 5 5 6 5 9s-5 4-5 9M17 3c0 5-5 6-5 9s5 4 5 9",
            "error": c(12, 12, 9) + "M9 9l6 6M15 9l-6 6",
            // apps and objects
            "drop": "M12 3s6 6.2 6 10.5a6 6 0 0 1-12 0C6 9.2 12 3 12 3Z",
            "terminal": r(2, 4, 20, 16, 3) + "M6 9l3 3-3 3M12 15h4",
            "globe": c(12, 12, 9) + "M12 3a4 9 0 0 1 0 18a4 9 0 0 1 0-18M3 12h18",
            "folder": "M3 6h7l2 3h9v11H3z",
            "file": "M6 3h8l4 4v14H6zM14 3v4h4",
            "edit": "M4 20h4L19 9l-4-4L4 16Z",
            "music": "M9 18V5l11-2v13" + c(6, 18, 3) + c(17, 16, 3),
            "image": r(3, 4, 18, 16, 3) + c(8.5, 9.5, 1.5) + "M4 17l5-5 4 4 3-3 4 4",
            "clock": c(12, 12, 9) + "M12 7v5l3 2",
            "tray": "M4 13l2-8h12l2 8v6H4zM4 13h5l1 2h4l1-2h5",
            "chat": "M4 5h16v11H9l-5 4z",
            "game": "M7 8h10a4 4 0 0 1 4 4l-1 5a2 2 0 0 1-3 1l-2-3H9l-2 3a2 2 0 0 1-3-1l-1-5a4 4 0 0 1 4-4zM8 11v3M6.5 12.5h3M16 12.5h.5",
            "cloud": "M7 18a4 4 0 0 1-.5-8A6 6 0 0 1 18 9.5a4.3 4.3 0 0 1-.5 8.5Z",
            "phone": r(7, 2, 10, 20, 2.5) + "M11 18h2",
            "record": c(12, 12, 9) + c(12, 12, 3.5),
            "key": c(8, 15, 4) + "M11 12l9-9M16 7l3 3",
            "sync": "M20 12a8 8 0 0 0-14-5M4 4v4h4M4 12a8 8 0 0 0 14 5M20 20v-4h-4",
            "download": "M12 4v11M7 10l5 5 5-5M5 20h14",
            "user": c(12, 8, 4) + "M4 21a8 8 0 0 1 16 0",
            "calendar": r(3, 5, 18, 16, 3) + "M3 10h18M8 3v4M16 3v4",
            "palette": "M12 3a9 9 0 1 0 0 18c1.5 0 2-1 2-2 0-1.5 1-2 2.5-2H18a3 3 0 0 0 3-3c0-5-4-9-9-9Z" + c(7.5, 11, 0.6) + c(10.5, 7.5, 0.6) + c(15, 8, 0.6),
            "text": "M5 6h14M12 6v13M9 19h6",
            "shield": "M12 3l8 3v6c0 5-3.5 8-8 9-4.5-1-8-4-8-9V6Z",
            "agent": r(4, 8, 16, 11, 3) + "M12 4v4M9 13v2M15 13v2" + c(12, 3.5, 0.5),
            // hardware
            "chip": r(6, 6, 12, 12, 2) + "M9 2v4M15 2v4M9 18v4M15 18v4M2 9h4M2 15h4M18 9h4M18 15h4",
            "gpu": r(2, 7, 20, 10, 2) + c(8, 12, 2.2) + "M14 10h4M6 17v3M10 17v3",
            "memory": r(3, 8, 18, 8, 1.5) + "M7 16v3M12 16v3M17 16v3M7 11v2M12 11v2M17 11v2",
            "network": "M7 20V5M3 9l4-4 4 4M17 4v15M13 15l4 4 4-4",
            "disk": "M4 14l2-9h12l2 9v5H4zM4 14h16M16 17h1",
            "keyboard": r(2, 6, 20, 12, 3) + "M6 10h1M10 10h1M14 10h1M18 10h.5M7 14h10",
            "capsLock": "M12 4l7 8h-4v4H9v-4H5ZM9 20h6",
            "microphone": r(9, 3, 6, 11, 3) + "M5 11a7 7 0 0 0 14 0M12 18v3",
            "micOff": r(9, 3, 6, 11, 3) + "M5 11a7 7 0 0 0 14 0M12 18v3M4 3l17 18",
            "camera": r(3, 7, 18, 13, 3) + c(12, 13.5, 3.5) + "M8 7l1.5-3h5L16 7",
            "headphones": "M4 15v-3a8 8 0 0 1 16 0v3" + r(3, 14, 4, 6, 1.5) + r(17, 14, 4, 6, 1.5),
            "screen": r(3, 4, 18, 12, 2) + "M9 20h6M12 16v4",
            "mouse": r(7, 3, 10, 18, 5) + "M12 7v3"
        };
        const fill = {
            "play": "M8 5v14l11-7Z",
            "pause": r(7, 5, 3.5, 14, 1) + r(13.5, 5, 3.5, 14, 1),
            "previous": "M19 5v14L9 12ZM5 5h2.5v14H5z",
            "next": "M5 5v14l10-7ZM16.5 5H19v14h-2.5z"
        };
        const marks = {
            "phosphor": {
                "box": [206, 206, 612],
                "d": "M583 358L598 362L612 367L626 374L639 381L652 389L664 398L676 408L686 419L695 431L703 444L709 458L714 472L716 487L714 502L702 516L689 504L685 492L681 480L678 469L674 457L669 446L664 434L658 423L650 412L641 401L632 391L621 382L609 373L597 365L583 358ZM696 553L706 571L704 588L698 603L690 618L680 631L668 643L654 653L640 661L624 669L608 674L592 678L575 681L559 682L541 676L555 665L569 658L582 651L594 643L605 635L616 626L626 617L635 607L643 598L652 589L660 579L668 570L678 560L696 553ZM483 676L465 682L449 681L432 678L416 674L400 669L384 661L370 653L356 643L344 631L334 618L326 603L320 588L318 571L328 553L346 560L356 570L364 579L372 589L381 598L389 607L398 617L408 626L419 635L430 643L442 651L455 658L469 665L483 676ZM322 516L310 502L308 487L310 472L315 458L321 444L329 431L338 419L348 408L360 398L372 389L385 381L398 374L412 367L426 362L441 358L427 365L415 373L403 382L392 391L383 401L374 412L366 423L360 434L355 446L350 457L346 469L343 480L339 492L335 504L322 516ZM512 206C540 372 540 652 512 818C484 652 484 372 512 206Z"
            }
        };
        const out = {};
        for (const name in stroke)
            out[name] = {
                "d": stroke[name],
                "fill": false,
                "box": [0, 0, 24]
            };
        for (const name in fill)
            out[name] = {
                "d": fill[name],
                "fill": true,
                "box": [0, 0, 24]
            };
        for (const name in marks)
            out[name] = {
                "d": marks[name].d,
                "fill": true,
                "box": marks[name].box
            };
        return out;
    }
}

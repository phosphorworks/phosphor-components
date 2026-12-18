// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The apps in a row: the apps that the user pinned and the apps that run. It is a widget of the
// bar, and it is the content of the dock.
//
// `model` is a list of { name, source, iconName, running, windows, launching, progress, focused,
// attention, count }, the properties of AppButton. An entry { separator: true } is a line between
// two groups, for example between the pinned apps and the other apps that run. `open` is the app
// whose panel is open, by its position. `art` draws the icon of each app that has no icon file.
//
// When the row is narrower than its apps, it shows the apps that fit, and one button for the
// others. The row keeps its order and takes apps from its end. The app that has the focus always
// shows: it takes the last place when its own place is not in the row. `moreRequested` asks the
// owner to show the hidden apps, and `hidden` is the list of them.
//
// `vertical` puts the apps in a column, for a bar or a dock at the left or at the right edge.
//
// `magnify` is for the dock: the icons near the pointer become larger, up to this scale, and the
// row becomes longer. `edge` is the edge of the screen that the row is at. The icons stay at that
// edge when they become larger. `hoveredIndex` is the app below the pointer. Set `pointer` to show
// the pointer at a position along the row in a still picture.
//
// Each of these is a setting of the user, and the row has a property for it. `names` shows the
// name of the app below the pointer, at the side of its icon that is away from the edge.
// `indicators` shows the dot of an app that runs. `focusPill` shows the pill of the app that has
// the focus. `badges` shows the badge of an app that needs the user, and the badge of the button
// for the apps that do not fit. `counts` shows the number of new items: with no
// counts, an app with new items has the badge with no number. `lively` moves the icon of an app
// that starts to need the user. `lines` shows the lines between the groups.
//
//   AppStrip { model: apps.list; onActivated: index => apps.activate(index) }
Item {
    id: root

    property var model: []
    property real iconSize: 22
    property Component art: null
    property real spacing: Metrics.space2
    property bool vertical: false
    property string edge
    property real magnify: 1
    property real pointer: -1
    property bool names: false
    property bool indicators: true
    property bool focusPill: true
    property bool badges: true
    property bool counts: true
    property bool lively: true
    property bool lines: true
    property int open: -1
    // The panel of the hidden apps is open.
    property bool moreOpen: false

    signal activated(int index)
    signal menuRequested(int index)
    signal moreRequested

    // The size of one app along the row, and the size of the row across.
    readonly property real _cell: vertical ? iconSize + Math.round(iconSize * 0.46) : iconSize + Math.round(iconSize * 0.64)
    readonly property real _cross: vertical ? iconSize + Math.round(iconSize * 0.64) : iconSize + Math.round(iconSize * 0.46)
    readonly property real _line: Metrics.space12
    readonly property real _room: vertical ? height : width

    function _extent(entry: var): real {
        return entry.separator === true ? _line : _cell;
    }

    readonly property real _full: {
        let total = 0;
        for (const entry of model)
            total += _extent(entry) + spacing;
        return Math.max(0, total - spacing);
    }
    // The number of entries that the row shows.
    readonly property int fit: {
        if (_room >= _full - 0.5 || model.length === 0)
            return model.length;
        let used = _cell;
        let count = 0;
        for (const entry of model) {
            used += _extent(entry) + spacing;
            if (used > _room + 0.5)
                break;
            ++count;
        }
        return Math.max(1, Math.min(model.length - 1, count));
    }
    // The positions in `model` of the entries that the row shows, in their order.
    readonly property var shown: {
        const list = [];
        for (let i = 0; i < fit; ++i)
            list.push(i);
        const focus = model.findIndex(app => app.focused === true);
        if (fit < model.length && focus >= fit && fit > 0)
            list[fit - 1] = focus;
        return list;
    }
    readonly property var hidden: model.filter((app, index) => !shown.includes(index) && app.separator !== true)
    readonly property alias moreItem: more
    // The length of the row at this time. It is more than the implicit size when icons are larger.
    readonly property real extent: vertical ? row.height : row.width
    // The position of the row in this item. An owner that puts an item next to an app reads it,
    // so that its binding runs again when the row moves.
    readonly property point origin: Qt.point(row.x, row.y)

    // The middle of each shown entry along the row, when no icon is larger.
    readonly property var _centers: {
        const list = [];
        let at = 0;
        for (const index of shown) {
            const extent = _extent(model[index] ?? ({}));
            list.push(at + extent / 2);
            at += extent + spacing;
        }
        return list;
    }
    readonly property real _shownExtent: {
        let total = 0;
        for (const index of shown)
            total += _extent(model[index] ?? ({})) + spacing;
        return total + (fit < model.length ? _cell : -spacing);
    }
    // The position of the pointer along the row, from the start of the first entry. A value below
    // 0 is no pointer.
    readonly property real _at: {
        const along = hover.hovered ? (vertical ? hover.point.position.y : hover.point.position.x) : pointer;
        return along < 0 ? -1 : along - (_room - _shownExtent) / 2;
    }
    // The app below the pointer, by its position in `model`. A value below 0 is no app.
    readonly property int hoveredIndex: {
        if (_at < 0)
            return -1;
        for (let k = 0; k < shown.length; ++k) {
            const entry = model[shown[k]] ?? ({});
            if (entry.separator !== true && Math.abs(_at - _centers[k]) <= _cell / 2)
                return shown[k];
        }
        return -1;
    }

    // The scale of the shown entry at `place`. An icon is at its full scale below the pointer, and
    // the scale falls to 1 at a distance of two icons.
    function _zoom(place: int): real {
        if (magnify <= 1 || _at < 0 || place >= _centers.length)
            return 1;
        const distance = Math.abs(_at - _centers[place]) / (_cell * 2.2);
        return distance >= 1 ? 1 : 1 + (magnify - 1) * 0.5 * (1 + Math.cos(Math.PI * distance));
    }

    // The button of an app, for the owner that opens a panel from it.
    function itemAt(index: int): Item {
        // A binding that calls this function runs again when the row makes its buttons.
        if (buttons.count === 0)
            return null;
        const at = shown.indexOf(index);
        return at >= 0 ? buttons.itemAt(at) : more;
    }

    implicitWidth: vertical ? _cross : _full
    implicitHeight: vertical ? _full : _cross

    Accessible.role: Accessible.ToolBar

    HoverHandler {
        id: hover

        // An icon that is larger is outside the row.
        margin: root.iconSize * root.magnify
        enabled: root.magnify > 1 || root.names
    }

    Grid {
        id: row

        // The row is in the center along its length. Across, it stays at the edge of the screen.
        x: root.vertical ? (root.edge === "left" ? 0 : root.edge === "right" ? parent.width - width : (parent.width - width) / 2) : (parent.width - width) / 2
        y: root.vertical ? (parent.height - height) / 2 : (root.edge === "top" ? 0 : root.edge === "bottom" ? parent.height - height : (parent.height - height) / 2)
        columns: root.vertical ? 1 : root.model.length + 1
        spacing: root.spacing
        horizontalItemAlignment: root.edge === "left" ? Grid.AlignLeft : root.edge === "right" ? Grid.AlignRight : Grid.AlignHCenter
        verticalItemAlignment: root.edge === "top" ? Grid.AlignTop : root.edge === "bottom" ? Grid.AlignBottom : Grid.AlignVCenter

        Repeater {
            id: buttons

            model: root.shown

            Item {
                id: cell

                required property int modelData
                required property int index
                readonly property var entry: root.model[modelData] ?? ({})
                readonly property bool isLine: entry.separator === true

                width: isLine ? (root.vertical ? root._cross : root._line) : button.width
                height: isLine ? (root.vertical ? root._line : root._cross) : button.height

                // The line between two groups of apps.
                Rectangle {
                    anchors.centerIn: parent
                    visible: cell.isLine && root.lines
                    width: root.vertical ? root.iconSize * 0.7 : Metrics.lineWidth
                    height: root.vertical ? Metrics.lineWidth : root.iconSize * 0.7
                    color: Theme.line
                }

                AppButton {
                    id: button

                    visible: !cell.isLine
                    app: cell.entry
                    size: root.iconSize
                    zoom: root._zoom(cell.index)
                    art: root.art
                    text: cell.entry.name ?? ""
                    source: cell.entry.source ?? ""
                    iconName: cell.entry.iconName ?? ""
                    running: cell.entry.running === true
                    windows: cell.entry.windows ?? 1
                    launching: cell.entry.launching === true
                    progress: cell.entry.progress ?? -1
                    focused: cell.entry.focused === true
                    // With no counts, an app with new items keeps the badge and loses the number.
                    attention: cell.entry.attention === true || (!root.counts && (cell.entry.count ?? 0) > 0)
                    count: root.counts ? cell.entry.count ?? 0 : 0
                    dotVisible: root.indicators
                    pillVisible: root.focusPill
                    badgeVisible: root.badges
                    lively: root.lively
                    active: cell.modelData === root.open
                    onClicked: root.activated(cell.modelData)
                    onMenuRequested: root.menuRequested(cell.modelData)

                    Behavior on zoom {
                        SnapSpring {
                            epsilon: 0.002
                        }
                    }
                }
            }
        }

        // The apps that do not fit. The badge shows that one of them needs the user.
        AppButton {
            id: more

            visible: root.fit < root.model.length
            size: root.iconSize
            text: qsTr("More apps")
            iconName: "more"
            running: false
            attention: root.hidden.some(app => app.attention === true)
            badgeVisible: root.badges
            lively: root.lively
            active: root.moreOpen
            onClicked: root.moreRequested()
        }
    }

    // The name of the app below the pointer, at the side of its icon that is away from the edge.
    Rectangle {
        id: nameTag

        readonly property Item cell: root.names && root.hoveredIndex >= 0 && root.open < 0 && !root.moreOpen && buttons.count > 0 ? buttons.itemAt(root.shown.indexOf(root.hoveredIndex)) : null
        readonly property real centerX: cell ? row.x + cell.x + cell.width / 2 : 0
        readonly property real centerY: cell ? row.y + cell.y + cell.height / 2 : 0
        readonly property real reach: (cell ? (root.vertical ? cell.width : cell.height) / 2 : 0) + Metrics.space8

        visible: cell !== null
        x: root.vertical ? (root.edge === "right" ? centerX - reach - width : centerX + reach) : centerX - width / 2
        y: root.vertical ? centerY - height / 2 : (root.edge === "bottom" ? centerY - reach - height : centerY + reach)
        width: nameText.implicitWidth + 2 * Metrics.space10
        height: Metrics.controlHeight - Metrics.space4
        radius: height / 2
        color: Theme.shellSurface
        border.width: Metrics.lineWidth
        border.color: Theme.line

        Text {
            id: nameText

            anchors.centerIn: parent
            text: root.hoveredIndex >= 0 ? (root.model[root.hoveredIndex] ?? ({})).name ?? "" : ""
            textFormat: Text.PlainText
            color: Theme.text
            font.family: Metrics.fontUi
            font.pixelSize: Metrics.textLabel
            font.weight: Metrics.weightStrong
        }
    }
}

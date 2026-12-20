// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The tabs of a window in a row, with the button that adds a tab. Put it in a WindowRow below the
// title bar, one strip for the window or one for each panel.
//
// `model` is a list of { id, text, status, value, chip, chipTone, locked, closable }, the properties
// of WindowTab. The tabs share the width, and no tab is wider than 220 or narrower than 110. When
// they do not fit, the row scrolls, and the current tab stays in view. `id` is optional. With it,
// a drag follows its tab when the owner changes the list during the drag. Without it, a drag ends
// when the number of tabs changes.
//
// `active` is false for the tabs of a panel that does not have the keyboard: the tabs are dim.
//
// The user drags a tab to a different place. A line shows the place that the tab gets, and the
// tab moves when the user releases it. In the same strip, `moved` gives the old and the new
// position. The strips with the same `group` take the tabs of each other. The strip that gets a
// tab gives `received`. It has the strip that the tab comes from, the old position and the new
// position. The owner moves the entry from the one model to the other. `dropIndex` is the
// place of the line, from 0 to the number of tabs, or -1 with no line. The strip sets it during a
// drag. Set it as a value, not as a binding, because the strip removes a binding.
//
//   TabStrip { model: session.tabs; current: session.index; onPicked: index => session.index = index }
Item {
    id: root

    property var model: []
    property int current: 0
    property bool addVisible: true
    property bool active: true
    property string group: "tabs"
    property int dropIndex: -1

    signal picked(int index)
    signal closed(int index)
    signal moved(int from, int to)
    signal received(Item source, int from, int to)
    signal added

    readonly property real _gap: Metrics.space2
    readonly property real _room: width - (addVisible ? add.width + Metrics.space4 : 0)
    readonly property real _tab: Math.max(110, Math.min(220, model.length > 0 ? (_room - (model.length - 1) * _gap) / model.length : 220))
    // The position of the tab that the user drags, and its entry, while the drag lasts.
    property int _from: -1
    property var _dragged: ({})
    property int _count: 0

    function _reveal() {
        const left = current * (_tab + _gap);
        let at = view.contentX;
        if (left < at)
            at = left;
        else if (left + _tab > at + view.width)
            at = left + _tab - view.width;
        view.contentX = Math.max(0, Math.min(Math.max(0, view.contentWidth - view.width), at));
    }

    // The place between two tabs that is nearest to `x`, in the coordinates of the strip.
    function _placeAt(x: real): int {
        return Math.max(0, Math.min(model.length, Math.round((x + view.contentX) / (_tab + _gap))));
    }

    // The tab at `x` in the coordinates of the strip, or -1 in a gap or after the last tab.
    function _tabAt(x: real): int {
        const at = x + view.contentX;
        const index = Math.floor(at / (_tab + _gap));
        return index >= 0 && index < model.length && at - index * (_tab + _gap) <= _tab ? index : -1;
    }

    // `press` is in the coordinates of the strip.
    function _startDrag(press: point, scene: point): bool {
        const index = _tabAt(press.x);
        if (index < 0)
            return false;
        const entry = model[index];
        _from = index;
        ghost.text = entry.text ?? "";
        ghost.chip = entry.chip ?? "";
        ghost.chipTone = entry.chipTone ?? "neutral";
        ghost.locked = entry.locked ?? false;
        ghost.status = entry.status ?? "";
        ghost.value = entry.value ?? -1;
        ghost.width = _tab;
        ghost.hold = Qt.point(press.x + view.contentX - index * (_tab + _gap), press.y);
        // Above the rest of the window, so that the picture shows above a different strip too.
        ghost.parent = Window.window ? Window.window.contentItem : root;
        ghost.follow(scene);
        ghost.Drag.active = true;
        _dragged = entry;
        _count = model.length;
        return true;
    }

    // Finds the dragged tab in a new model: by `id` when the entries have one. Else the list must
    // have the same number of tabs, and the same position the same text. A tab that is not there
    // ends the drag.
    function _follow() {
        if (_from < 0)
            return;
        const id = _dragged.id;
        const index = id !== undefined ? model.findIndex(entry => entry.id === id) : (model.length === _count && (model[_from].text ?? "") === (_dragged.text ?? "") ? _from : -1);
        if (index < 0)
            _endDrag(false);
        else
            _from = index;
    }

    // The release commits the drag one turn later: a cancel comes after the end of the drag,
    // and it ends the drag first.
    function _commitDrag() {
        _endDrag(true);
    }

    // `commit` is false for a drag that the system canceled, or for a tab that the owner removed
    // during the drag: then no tab moves.
    function _endDrag(commit: bool) {
        if (_from < 0)
            return;
        if (commit)
            ghost.Drag.drop();
        else
            ghost.Drag.cancel();
        ghost.Drag.active = false;
        ghost.parent = root;
        _from = -1;
    }

    implicitWidth: 480
    // A tab is a target that the user presses, so it keeps the minimum press size in the compact
    // density.
    implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight)

    onCurrentChanged: _reveal()
    // The owner can give a new list during a drag, for example for the state of a task. The drag
    // continues while the list still has the dragged tab.
    onModelChanged: _follow()
    onWidthChanged: _reveal()
    Component.onCompleted: _reveal()

    Accessible.role: Accessible.PageTabList

    Flickable {
        id: view

        width: Math.min(root._room, contentWidth)
        height: parent.height
        contentWidth: row.width
        clip: true
        interactive: false
        onWidthChanged: root._reveal()
        onContentWidthChanged: root._reveal()

        Behavior on contentX {
            FlowSpring {}
        }

        Row {
            id: row

            height: parent.height
            spacing: root._gap

            Repeater {
                model: root.model

                WindowTab {
                    id: tab

                    required property int index
                    required property var modelData

                    width: root._tab
                    height: row.height
                    text: modelData.text ?? ""
                    status: modelData.status ?? ""
                    value: modelData.value ?? -1
                    chip: modelData.chip ?? ""
                    chipTone: modelData.chipTone ?? "neutral"
                    locked: modelData.locked ?? false
                    closable: modelData.closable ?? true
                    current: index === root.current
                    dim: !root.active
                    onClicked: root.picked(index)
                    onCloseRequested: root.closed(index)
                }
            }
        }

        // The wheel moves the row when the tabs do not fit.
        WheelHandler {
            onWheel: event => {
                const delta = event.angleDelta.y !== 0 ? event.angleDelta.y : event.angleDelta.x;
                view.contentX = Math.max(0, Math.min(view.contentWidth - view.width, view.contentX - delta));
            }
        }
    }

    // The drag of a tab. It is above the tabs and not in each tab, so that a new model, which
    // makes the tabs again, does not end it. A press continues to the tab below.
    Item {
        anchors.fill: view

        DragHandler {
            id: drag

            target: null
            onActiveChanged: {
                if (active) {
                    if (!root._startDrag(parent.mapToItem(root, centroid.pressPosition), centroid.scenePosition))
                        return;
                } else {
                    Qt.callLater(root._commitDrag);
                }
            }
            onCanceled: root._endDrag(false)
            onCentroidChanged: {
                if (active && root._from >= 0)
                    ghost.follow(centroid.scenePosition);
            }
        }
    }

    // The place that a dragged tab gets. It is outside the row of tabs, so that the line after the
    // last tab is not cut.
    Rectangle {
        id: dropLine

        objectName: "dropLine"
        x: Math.max(0, Math.min(root.width - width, root.dropIndex * (root._tab + root._gap) - root._gap / 2 - width / 2 - view.contentX))
        anchors.verticalCenter: parent.verticalCenter
        visible: root.dropIndex >= 0
        width: Metrics.space2
        height: Metrics.controlHeight
        radius: width / 2
        // A drop target has the color of a second selection, because the focus color shows only focus.
        color: Theme.target

        Behavior on x {
            enabled: dropLine.visible

            SnapSpring {}
        }
    }

    DropArea {
        anchors.fill: parent
        keys: [root.group]
        onEntered: drag => root.dropIndex = root._placeAt(drag.x)
        onPositionChanged: drag => root.dropIndex = root._placeAt(drag.x)
        onExited: root.dropIndex = -1
        onDropped: drop => {
            // A drag does not enter the drop areas of its own source, so the source is the picture
            // and not the strip.
            const source = drop.source ? drop.source.strip : null;
            // The tab gets the place of the line that the user saw.
            const place = root.dropIndex >= 0 ? root.dropIndex : root._placeAt(drop.x);
            root.dropIndex = -1;
            // The owner changes the model, which removes the tab whose drag ends now. Thus the
            // strip tells the owner after the drag.
            if (source === root) {
                // The place counts the tab itself, which leaves its old place.
                const to = place > source._from ? place - 1 : place;
                if (to !== source._from)
                    Qt.callLater(root.moved, source._from, to);
            } else if (source) {
                Qt.callLater(root.received, source, source._from, place);
            }
            drop.accept();
        }
    }

    // A picture of the dragged tab below the pointer.
    WindowTab {
        id: ghost

        objectName: "ghost"
        property point hold
        // The strip that the tab comes from, for the strip that gets it.
        readonly property Item strip: root

        // The picture follows the pointer at the point where the user took the tab.
        function follow(scene: point) {
            const at = parent.mapFromItem(null, scene.x, scene.y);
            x = at.x - hold.x;
            y = at.y - hold.y;
        }

        z: 1000
        height: root.height
        visible: Drag.active
        current: true
        closable: false
        enabled: false
        Drag.source: ghost
        Drag.keys: [root.group]
        Drag.hotSpot: hold

        Accessible.ignored: true
    }

    IconButton {
        id: add

        x: view.width + Metrics.space4
        anchors.verticalCenter: parent.verticalCenter
        visible: root.addVisible
        iconName: "plus"
        text: qsTr("New tab")
        onClicked: root.added()
    }
}

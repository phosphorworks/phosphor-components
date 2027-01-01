// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick

// A part of a surface that the user selects, for example the part of a graphics tablet that covers the
// screen. The control draws the surface as a card, and the part as an area with a handle at each corner.
//
// `area` is the part, from 0 to 1 of the surface. The user moves the area, or drags a corner to change
// its size. The control does not change `area`: `edited` gives the new part, and the app sets it.
//
//   AreaEditor {
//       label: "Active area"
//       area: tablet.area
//       onEdited: area => tablet.area = area
//   }
//
// The area stays on the surface, and the user cannot make a side smaller than `minimumSize`. The app can
// have a value that breaks these limits. The control then draws what fits, and `area` stays as it is
// until the user changes it.
//
// With the keyboard, the arrow keys move the area, or the lower right corner when that has the focus. One
// step is 1%, and 10% with Shift.
Item {
    id: root

    property rect area: Qt.rect(0, 0, 1, 1)
    property real minimumSize: 0.1
    // The name for a screen reader, which also gets the four values.
    property string label

    signal edited(rect area)

    readonly property rect _shown: {
        const across = _fit(area.x, area.width);
        const down = _fit(area.y, area.height);
        return Qt.rect(across[0], down[0], across[1], down[1]);
    }

    // The position and the size of one direction, on the surface. A size that is not above 0 has no area
    // to draw, so it is the smallest one.
    function _fit(at: real, size: real): var {
        const length = size > 0 ? Math.min(1, size) : minimumSize;
        return [at > 0 ? Math.min(1 - length, at) : 0, length];
    }

    // A value that the user changed, in steps of 1%. A limit that the app gave can have more digits.
    function _step(value: real): real {
        return Math.round(value * 100) / 100;
    }

    // The same value without the last digits, where a sum of fractions has its error.
    function _clean(value: real): real {
        return Math.round(value * 1e9) / 1e9;
    }

    // The position of one direction after a move. With no move it keeps all its digits.
    function _slide(at: real, size: real, by: real): real {
        return by === 0 ? at : _clean(Math.max(0, Math.min(1 - size, _step(at + by))));
    }

    // The position and the size of one direction after its near end (0) or its far end (1) moves. The
    // other end stays. A size that is already below the smallest one does not get smaller.
    function _pull(at: real, size: real, end: int, by: real): var {
        if (by === 0)
            return [at, size];
        const least = Math.min(minimumSize, size);
        if (end === 1)
            return [at, _clean(Math.min(1 - at, Math.max(least, _step(size + by))))];
        const near = _clean(Math.max(0, Math.min(at + size - least, _step(at + by))));
        return [near, _clean(at + size - near)];
    }

    function _move(from: rect, dx: real, dy: real): void {
        _edit(Qt.rect(_slide(from.x, from.width, dx), _slide(from.y, from.height, dy), from.width, from.height));
    }

    function _resize(from: rect, endX: int, endY: int, dx: real, dy: real): void {
        const across = _pull(from.x, from.width, endX, dx);
        const down = _pull(from.y, from.height, endY, dy);
        _edit(Qt.rect(across[0], down[0], across[1], down[1]));
    }

    // The last digits of a sum of fractions are not a change.
    function _differs(a: real, b: real): bool {
        return Math.abs(a - b) > 1e-8;
    }

    function _edit(next: rect): void {
        if (_differs(next.x, _shown.x) || _differs(next.y, _shown.y) || _differs(next.width, _shown.width) || _differs(next.height, _shown.height))
            edited(next);
    }

    // The way of the pointer since the press, in parts of the surface. It starts at the press and not at
    // the last signal, so the area does not lose the pointer at a limit.
    function _way(centroid: var): point {
        const from = mapFromItem(null, centroid.scenePressPosition);
        const to = mapFromItem(null, centroid.scenePosition);
        return Qt.point((to.x - from.x) / width, (to.y - from.y) / height);
    }

    function _percent(value: real): string {
        return Math.round(value * 100) + "%";
    }

    // What the area and the corner have in common: the focus, the keys and the actions of a screen reader.
    component Grip: Item {
        id: grip

        readonly property bool visualFocus: activeFocus && _keyboard
        property bool _keyboard: false
        property bool _pointer: false
        // The area at the start of a drag.
        property rect _start

        // The value for a screen reader, in percent. It is the one that its actions change. Such a program can
        // also write `value`. That moves the grip, and `value` then shows where the grip stopped.
        property int percent
        property int value: percent
        readonly property int minimumValue: 0
        readonly property int maximumValue: 100
        // The way that makes the value higher: 1 to the right, and -1 to the left.
        property int higher: 1

        signal stepped(dx: real, dy: real)

        function press(from: rect): void {
            _start = from;
            _pointer = true;
            _keyboard = false;
            forceActiveFocus();
            _pointer = false;
        }

        // Its actions do what the keys Right and Left do, or the reverse at a left corner.
        function accessibleIncreaseAction(): void {
            if (enabled)
                stepped(0.01 * higher, 0);
        }

        function accessibleDecreaseAction(): void {
            if (enabled)
                stepped(-0.01 * higher, 0);
        }

        Accessible.role: Accessible.Slider

        onValueChanged: {
            if (value === percent)
                return;
            if (enabled)
                stepped((value - percent) / 100 * higher, 0);
            value = Qt.binding(() => percent);
        }

        Keys.onPressed: event => {
            if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
                return;
            const step = (event.modifiers & Qt.ShiftModifier) ? 0.1 : 0.01;
            let dx = 0;
            let dy = 0;
            if (event.key === Qt.Key_Left)
                dx = -step;
            else if (event.key === Qt.Key_Right)
                dx = step;
            else if (event.key === Qt.Key_Up)
                dy = -step;
            else if (event.key === Qt.Key_Down)
                dy = step;
            else
                return;
            grip._keyboard = true;
            grip.stepped(dx, dy);
            event.accepted = true;
        }
        // An item does not know why it has the focus. A press sets `_pointer` first, so the focus with no
        // press is the focus of the keyboard.
        onActiveFocusChanged: _keyboard = activeFocus && !_pointer
    }

    implicitWidth: 152
    implicitHeight: 98
    opacity: Theme.disabledOpacity(root)
    Accessible.role: Accessible.Grouping
    Accessible.name: [label, _percent(_shown.x), _percent(_shown.y), _percent(_shown.width), _percent(_shown.height)].filter(text => text !== "").join(", ")

    Rectangle {
        anchors.fill: parent
        radius: Metrics.radiusControl
        color: Theme.field
    }

    Grip {
        id: part

        x: root._shown.x * root.width
        y: root._shown.y * root.height
        width: root._shown.width * root.width
        height: root._shown.height * root.height
        activeFocusOnTab: true
        percent: Math.round(root._shown.x * 100)
        onStepped: (dx, dy) => root._move(root._shown, dx, dy)

        Accessible.name: qsTr("Position")
        Accessible.description: qsTr("Left edge %1, top edge %2").arg(root._percent(root._shown.x)).arg(root._percent(root._shown.y))

        Rectangle {
            anchors.fill: parent
            radius: Metrics.radiusInner
            color: Theme.selected
            border.width: Metrics.focusWidth
            border.color: Theme.accent

            FocusRing {
                target: part
                around: parent.radius
            }
        }

        HoverHandler {
            cursorShape: partDrag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
        }

        DragHandler {
            id: partDrag

            function follow(): void {
                const way = root._way(centroid);
                root._move(part._start, way.x, way.y);
            }

            target: null
            dragThreshold: 1
            // The area and a corner on it both get the press. The one that starts keeps it, also from a page that
            // scrolls.
            grabPermissions: PointerHandler.CanTakeOverFromItems | PointerHandler.ApprovesCancellation
            // The centroid of the first move comes before `active`.
            onActiveChanged: {
                if (active) {
                    part.press(root._shown);
                    follow();
                }
            }
            onCentroidChanged: {
                if (active)
                    follow();
            }
        }
    }

    Repeater {
        model: [[0, 0], [1, 0], [0, 1], [1, 1]]

        Grip {
            id: corner

            required property var modelData
            readonly property int endX: modelData[0]
            readonly property int endY: modelData[1]
            // The pointer also takes the corner beside its dot. A small area keeps room between its corners
            // for the pointer that moves it.
            readonly property real insideX: Math.min(12, part.width / 4)
            readonly property real insideY: Math.min(12, part.height / 4)

            x: part.x + (endX === 1 ? part.width - insideX : -12)
            y: part.y + (endY === 1 ? part.height - insideY : -12)
            width: 12 + insideX
            height: 12 + insideY
            // One corner and the position are sufficient for each area, so the other corners are not a stop
            // of the Tab key.
            activeFocusOnTab: endX === 1 && endY === 1
            percent: Math.round(root._shown.width * 100)
            higher: endX === 1 ? 1 : -1
            onStepped: (dx, dy) => root._resize(root._shown, endX, endY, dx, dy)

            Accessible.ignored: !activeFocusOnTab && !activeFocus
            Accessible.name: qsTr("Size")
            Accessible.description: qsTr("Width %1, height %2").arg(root._percent(root._shown.width)).arg(root._percent(root._shown.height))

            Rectangle {
                x: (corner.endX === 1 ? corner.insideX : 12) - width / 2
                y: (corner.endY === 1 ? corner.insideY : 12) - height / 2
                width: cornerDrag.active || hover.hovered ? 14 : 10
                height: width
                radius: width / 2
                color: Theme.accent

                Behavior on width {
                    SnapSpring {}
                }

                FocusRing {
                    target: corner
                    around: parent.radius
                }
            }

            HoverHandler {
                id: hover

                cursorShape: corner.endX === corner.endY ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
            }

            DragHandler {
                id: cornerDrag

                function follow(): void {
                    const way = root._way(centroid);
                    root._resize(corner._start, corner.endX, corner.endY, way.x, way.y);
                }

                target: null
                dragThreshold: 1
                grabPermissions: PointerHandler.CanTakeOverFromItems | PointerHandler.ApprovesCancellation
                onActiveChanged: {
                    if (active) {
                        corner.press(root._shown);
                        follow();
                    }
                }
                onCentroidChanged: {
                    if (active)
                        follow();
                }
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Shapes

// The curve of an animation, as a graph. Time goes from left to right and the value goes up.
//
// A bezier curve has the points (x1, y1) and (x2, y2). The user moves the two handles with the
// pointer or with the arrow keys, and `edited` tells the app. For a curve that has no handles, such
// as a spring, set `samples` to a function that gets the time from 0 to 1 and returns the value.
//
// `low` and `high` are the values at the bottom and at the top of the graph. The graph shows values
// below 0 and above 1, because a curve can go past its end. Set `plain` for a small picture of a
// curve: it has no grid and no handles.
//
// A handle stays between `low` and `high`. Set `least` and `most` to let it go further than the graph shows. The app
// can then change `low` and `high` at `editFinished`, and not below the pointer.
Item {
    id: root

    property real x1: 0.33
    property real y1: 1
    property real x2: 0.68
    property real y2: 1
    property var samples: null
    property real low: -0.25
    property real high: 1.25
    property real least: low
    property real most: high
    property bool editable: true
    property bool plain: false
    property color color: Theme.accent

    signal edited
    // After a drag, and after each step of a key.
    signal editFinished

    readonly property real _pad: plain ? Metrics.space4 : Metrics.space16
    readonly property real _plotWidth: Math.max(1, width - 2 * _pad)
    readonly property real _plotHeight: Math.max(1, height - 2 * _pad)
    readonly property bool _handles: editable && !plain && samples === null
    readonly property var _points: {
        const steps = plain ? 32 : 96;
        const points = [];
        for (let i = 0; i <= steps; ++i) {
            const t = i / steps;
            if (samples !== null) {
                points.push(Qt.point(_px(t), _py(samples(t))));
            } else {
                const u = 1 - t;
                const x = 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t;
                const y = 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t;
                points.push(Qt.point(_px(x), _py(y)));
            }
        }
        return points;
    }

    function _px(time) {
        return _pad + time * _plotWidth;
    }

    function _py(value) {
        const clamped = Math.min(high, Math.max(low, value));
        return _pad + (high - clamped) / (high - low) * _plotHeight;
    }

    function _move(index, time, value) {
        const x = Math.round(Math.min(1, Math.max(0, time)) * 100) / 100;
        const y = Math.round(Math.min(most, Math.max(least, value)) * 100) / 100;
        if (index === 0) {
            x1 = x;
            y1 = y;
        } else {
            x2 = x;
            y2 = y;
        }
        edited();
    }

    implicitWidth: plain ? 72 : 360
    implicitHeight: plain ? 44 : 220

    Rectangle {
        anchors.fill: parent
        radius: root.plain ? Metrics.radiusInner : Metrics.radiusControl
        color: Theme.field
    }

    // The lines of the grid. The lines of the values 0 and 1 are brighter.
    Repeater {
        model: root.plain ? [] : [0.25, 0.5, 0.75]

        Rectangle {
            required property real modelData

            x: root._px(modelData)
            y: root._pad
            width: Metrics.lineWidth
            height: root._plotHeight
            color: Theme.line
            opacity: 0.5
        }
    }

    Repeater {
        model: root.plain ? [] : [0, 1]

        Rectangle {
            required property real modelData

            x: root._pad
            y: root._py(modelData)
            width: root._plotWidth
            height: Metrics.lineWidth
            color: Theme.line
        }
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        // The arms from the two ends of the curve to the handles.
        ShapePath {
            strokeColor: root._handles ? Theme.muted : "transparent"
            strokeWidth: 1
            fillColor: "transparent"
            startX: root._px(0)
            startY: root._py(0)

            PathLine {
                x: root._px(root.x1)
                y: root._py(root.y1)
            }
        }

        ShapePath {
            strokeColor: root._handles ? Theme.muted : "transparent"
            strokeWidth: 1
            fillColor: "transparent"
            startX: root._px(1)
            startY: root._py(1)

            PathLine {
                x: root._px(root.x2)
                y: root._py(root.y2)
            }
        }

        ShapePath {
            strokeColor: root.color
            strokeWidth: root.plain ? 1.6 : 2
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathPolyline {
                path: root._points
            }
        }
    }

    Repeater {
        model: root._handles ? 2 : 0

        Item {
            id: handle

            required property int index
            readonly property real time: index === 0 ? root.x1 : root.x2
            readonly property real value: index === 0 ? root.y1 : root.y2
            readonly property bool visualFocus: activeFocus && _keyboard
            property bool _keyboard: false
            property bool _pointer: false

            x: root._px(time) - width / 2
            y: root._py(value) - height / 2
            width: 28
            height: 28
            activeFocusOnTab: true

            Accessible.role: Accessible.Slider
            Accessible.name: index === 0 ? qsTr("First handle of the curve") : qsTr("Second handle of the curve")
            Accessible.description: qsTr("%1, %2").arg(time.toFixed(2)).arg(value.toFixed(2))

            // The value of the handle for a screen reader is its height. Its actions move it as the keys Up
            // and Down do.
            function accessibleIncreaseAction(): void {
                if (enabled)
                    _step(0, 0.01);
            }

            function accessibleDecreaseAction(): void {
                if (enabled)
                    _step(0, -0.01);
            }

            function _step(dx: real, dy: real): void {
                root._move(index, time + dx, value + dy);
                root.editFinished();
            }

            Keys.onPressed: event => {
                const step = (event.modifiers & Qt.ShiftModifier) ? 0.1 : 0.01;
                let dx = 0;
                let dy = 0;
                if (event.key === Qt.Key_Left)
                    dx = -step;
                else if (event.key === Qt.Key_Right)
                    dx = step;
                else if (event.key === Qt.Key_Up)
                    dy = step;
                else if (event.key === Qt.Key_Down)
                    dy = -step;
                else
                    return;
                handle._keyboard = true;
                handle._step(dx, dy);
                event.accepted = true;
            }
            // An item does not know why it has the focus. A press sets `_pointer` first, so the
            // focus with no press is the focus of the keyboard.
            onActiveFocusChanged: _keyboard = activeFocus && !_pointer

            Rectangle {
                anchors.centerIn: parent
                width: drag.active || hover.hovered ? 16 : 12
                height: width
                radius: width / 2
                color: root.color
                border.width: 2
                border.color: Theme.field

                Behavior on width {
                    SnapSpring {}
                }

                FocusRing {
                    target: handle
                    around: parent.radius
                }
            }

            HoverHandler {
                id: hover

                cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
            }

            DragHandler {
                id: drag

                target: null
                onCentroidChanged: {
                    if (!active)
                        return;
                    const at = root.mapFromItem(handle, centroid.position.x, centroid.position.y);
                    const time = (at.x - root._pad) / root._plotWidth;
                    const value = root.high - (at.y - root._pad) / root._plotHeight * (root.high - root.low);
                    root._move(handle.index, time, value);
                }
                onActiveChanged: {
                    if (active) {
                        handle._pointer = true;
                        handle._keyboard = false;
                        handle.forceActiveFocus();
                        handle._pointer = false;
                    } else {
                        root.editFinished();
                    }
                }
            }
        }
    }
}

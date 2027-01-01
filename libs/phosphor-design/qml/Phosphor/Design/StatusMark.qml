// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Shapes

// The state of a task, as a small mark: in a tab, in a row of a list, at the name of a pane.
//
// `status` is "working", "blocked", "done" or "failed". No text shows no mark. For "working",
// `value` from 0 to 1 shows the part that is complete, and a value below 0 shows a spinner.
// "blocked" is a task that waits for the user: the dot has the warning color and it pulses, but
// not with Motion.reduced.
//
//   StatusMark { status: "working"; value: 0.4 }
Item {
    id: root

    property string status
    property real value: -1
    property real size: 12

    readonly property string _name: status === "working" ? (value >= 0 ? qsTr("Working, %n percent", "", Math.round(value * 100)) : qsTr("Working")) : status === "blocked" ? qsTr("Waiting for you") : status === "done" ? qsTr("Done") : status === "failed" ? qsTr("Failed") : ""

    implicitWidth: status === "" ? 0 : size
    implicitHeight: size

    Accessible.role: Accessible.Indicator
    Accessible.name: _name

    Spinner {
        anchors.centerIn: parent
        visible: root.status === "working" && root.value < 0
        size: root.size
    }

    // The part that is complete, from the top, on a ring.
    Shape {
        anchors.fill: parent
        visible: root.status === "working" && root.value >= 0
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: Theme.track
            strokeWidth: 2
            fillColor: "transparent"

            PathAngleArc {
                centerX: root.size / 2
                centerY: root.size / 2
                radiusX: root.size / 2 - 1
                radiusY: root.size / 2 - 1
                startAngle: 0
                sweepAngle: 360
            }
        }

        ShapePath {
            strokeColor: Theme.accent
            strokeWidth: 2
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap

            PathAngleArc {
                centerX: root.size / 2
                centerY: root.size / 2
                radiusX: root.size / 2 - 1
                radiusY: root.size / 2 - 1
                startAngle: -90
                sweepAngle: 360 * Math.min(1, Math.max(0, root.value))
            }
        }
    }

    Rectangle {
        id: dot
        objectName: "dot"

        anchors.centerIn: parent
        visible: root.status === "blocked"
        width: Math.round(root.size * 0.66)
        height: width
        radius: width / 2
        color: Theme.warning

        SequentialAnimation on opacity {
            running: dot.visible && !Motion.reduced
            loops: Animation.Infinite
            onStopped: dot.opacity = 1

            Fade {
                to: 0.35
                duration: 700
            }
            Fade {
                to: 1
                duration: 700
            }
        }
    }

    Icon {
        anchors.centerIn: parent
        visible: root.status === "done" || root.status === "failed"
        name: root.status === "done" ? "check" : "close"
        size: root.size
        color: root.status === "done" ? Theme.success : Theme.danger
    }
}

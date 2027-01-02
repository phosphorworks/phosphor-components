// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A row of a SettingGroup that opens to show more settings of the same item. The header has the
// name at the left. `trailing` holds a control at the right, for example the switch of the item.
// A press on the header opens and closes the row, and the chevron shows the state.
//
//   SettingGroup {
//       ExpandRow {
//           text: "Window opens"
//           trailing: Switch { checked: true }
//           SettingRow { text: "Duration"; SpinBox { value: 200; suffix: "ms" } }
//       }
//   }
Item {
    id: root

    property string text
    property bool expanded: false
    // A row that the user can move in its list shows a handle. `moved` gives -1 for one row up
    // and 1 for one row down. Alt and an arrow key do the same.
    property bool movable: false
    // The line above the row. The first row of a group has none. A row that is the first item of a wrapper cannot see
    // its place in the group, so the wrapper gives it: `lineAbove: wrapper.y > 0`.
    property bool lineAbove: y > 0
    property alias trailing: trailingSlot.data
    default property alias content: body.data

    signal moved(int delta)

    width: parent ? parent.width : implicitWidth
    implicitWidth: Metrics.pageWidth
    implicitHeight: Metrics.rowHeight + reveal.height

    Rectangle {
        width: parent.width
        height: Metrics.lineWidth
        color: Theme.line
        visible: root.lineAbove
    }

    T.AbstractButton {
        id: header

        Keys.forwardTo: HeldKeys

        width: parent.width
        height: Metrics.rowHeight
        onClicked: root.expanded = !root.expanded
        Keys.onPressed: event => {
            if (!root.movable || !(event.modifiers & Qt.AltModifier) || (event.key !== Qt.Key_Up && event.key !== Qt.Key_Down))
                return;
            root.moved(event.key === Qt.Key_Up ? -1 : 1);
            event.accepted = true;
        }

        Accessible.role: Accessible.Button
        Accessible.name: root.text
        Accessible.description: root.expanded ? qsTr("Open") : qsTr("Closed")

        contentItem: Item {
            Icon {
                id: chevron

                anchors.verticalCenter: parent.verticalCenter
                name: "chevronRight"
                size: Metrics.iconSmall
                color: header.enabled && header.hovered ? Theme.text : Theme.muted
                rotation: root.expanded ? 90 : 0

                Behavior on rotation {
                    SnapSpring {}
                }
            }

            Text {
                anchors.left: chevron.right
                anchors.leftMargin: Metrics.space8
                anchors.right: parent.right
                anchors.rightMargin: trailingSlot.width + grip.width + Metrics.space16
                anchors.verticalCenter: parent.verticalCenter
                text: root.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Theme.text
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightBody
            }
        }

        background: Item {
            FocusRing {
                target: header
                around: Metrics.radiusInner
                anchors.margins: 0
            }
        }
    }

    Item {
        id: trailingSlot

        anchors.right: grip.left
        y: (Metrics.rowHeight - height) / 2
        width: childrenRect.width
        height: childrenRect.height
    }

    Item {
        id: grip

        property real _used: 0

        anchors.right: parent.right
        width: root.movable ? Metrics.iconSmall + Metrics.space8 : 0
        height: Metrics.rowHeight
        visible: root.movable

        Icon {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            name: "grip"
            size: Metrics.iconSmall
            color: gripDrag.active || gripHover.hovered ? Theme.text : Theme.muted
        }

        HoverHandler {
            id: gripHover

            cursorShape: gripDrag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
        }

        // Each row of distance moves the row one position.
        DragHandler {
            id: gripDrag

            target: null
            xAxis.enabled: false
            onActiveChanged: grip._used = 0
            onTranslationChanged: {
                if (!active)
                    return;
                const steps = Math.trunc((translation.y - grip._used) / Metrics.rowHeight);
                if (steps === 0)
                    return;
                grip._used += steps * Metrics.rowHeight;
                root.moved(steps);
            }
        }
    }

    Item {
        id: reveal

        y: Metrics.rowHeight
        width: parent.width
        height: root.expanded ? body.implicitHeight : 0
        // Only while the row moves: the focus ring of a control is outside the control.
        clip: !root.expanded || spring.running
        // An open row shows its rows from the start, so a page can find them before the height moves.
        visible: root.expanded || height > 0.5

        Behavior on height {
            FlowSpring {
                id: spring
            }
        }

        Column {
            id: body

            anchors.left: parent.left
            anchors.leftMargin: Metrics.iconSmall + Metrics.space8
            anchors.right: parent.right
            opacity: root.expanded ? 1 : 0

            Behavior on opacity {
                Fade {}
            }
        }
    }
}

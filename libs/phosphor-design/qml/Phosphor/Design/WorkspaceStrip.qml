// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The workspaces in the bar. Each workspace is a dot. The current workspace has the accent pill
// behind it, and the pill stretches to the workspace that the user selects. A workspace that
// contains a window has a bright dot. An empty workspace has a dim dot. A workspace with a window
// that needs attention has a dot in the color of an unread item.
//
// The strip shows no numbers. The position of a dot is its number. A screen reader says the number,
// or the text in `labels`. A bar with little room shows a part of the workspaces: `first` is then the
// index of the first dot, and all the other indexes still count from the first workspace.
Item {
    id: root

    property int count: 4
    property int current: 0
    property int first: 0
    property var occupied: [] // the indexes of the workspaces that contain a window
    property var urgent: [] // the indexes of the workspaces with a window that needs attention
    property var labels: [] // the accessible name of each workspace, such as "Workspace 2, Mail"
    // The index of the dot below the pointer, or -1, and its item, for a tooltip.
    property int hovered: -1
    readonly property Item hoveredItem: hovered >= 0 ? itemAt(hovered) : null

    property int _dotsRevision: 0

    signal picked(int index)

    function itemAt(index: int): Item {
        return index >= first && index < first + dots.count ? dots.itemAt(index - first) : null;
    }

    implicitWidth: row.width
    implicitHeight: Metrics.barHeight - Metrics.space12

    Accessible.role: Accessible.PageTabList
    Accessible.name: qsTr("Workspaces")

    StretchIndicator {
        anchors.fill: parent
        inset: (root.height - 20) / 2
        radius: 10
        // An asynchronous loader makes the dots after it sets their count, so the count does not
        // tell that a dot exists. Each new dot makes the binding read the dots again.
        target: root._dotsRevision >= 0 && dots.count > 0 ? root.itemAt(root.current) : null
    }

    Row {
        id: row

        height: parent.height

        Repeater {
            id: dots

            model: root.count
            onItemAdded: root._dotsRevision += 1

            T.AbstractButton {
                id: dot

                Keys.forwardTo: HeldKeys

                required property int index
                readonly property int number: root.first + index
                readonly property bool isCurrent: number === root.current
                readonly property bool isUrgent: !isCurrent && root.urgent.includes(number)

                width: Metrics.targetMin
                height: row.height

                // Not `text`: a name with an ampersand would become a shortcut.
                readonly property string label: root.labels[number] || qsTr("Workspace %1").arg(number + 1)

                hoverEnabled: true

                Accessible.name: isUrgent ? qsTr("%1, needs attention").arg(label) : label
                Accessible.role: Accessible.PageTab
                Accessible.selected: isCurrent

                onClicked: root.picked(number)
                // The dots stay when `first` changes, and each one shows another workspace.
                onNumberChanged: {
                    if (hovered)
                        root.hovered = number;
                }
                onHoveredChanged: {
                    if (hovered)
                        root.hovered = number;
                    else if (root.hovered === number)
                        root.hovered = -1;
                }
                Component.onDestruction: {
                    if (root.hovered === number)
                        root.hovered = -1;
                }

                contentItem: Item {
                    Rectangle {
                        objectName: "mark"
                        anchors.centerIn: parent
                        width: dot.isCurrent ? 12 : 6
                        height: 6
                        radius: 3
                        color: dot.isCurrent ? Theme.ink : dot.isUrgent ? Theme.danger : Theme.text
                        opacity: dot.isCurrent || dot.isUrgent || root.occupied.includes(dot.number) ? 1 : 0.3
                        scale: dot.down ? Metrics.pressScaleSmall : (dot.enabled && dot.hovered) && !dot.isCurrent ? 1.3 : 1

                        Behavior on width {
                            FlowSpring {}
                        }
                        Behavior on scale {
                            SnapSpring {
                                epsilon: 0.002
                            }
                        }
                        Behavior on color {
                            Tint {}
                        }
                        Behavior on opacity {
                            Fade {}
                        }
                    }
                }

                background: Item {
                    FocusRing {
                        target: dot
                        around: Metrics.radiusControl
                    }
                }
            }
        }
    }
}

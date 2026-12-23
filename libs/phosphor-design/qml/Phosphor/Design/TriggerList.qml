// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The triggers of an action. A trigger is a set of keys and mouse buttons that the user holds,
// for example Meta and Shift, or Alt and the middle button.
//
//   TriggerList { triggers: [["Meta", "Shift"], ["Alt", "Middle"]] }
//
// The list does not read the keyboard. A click on a trigger sends `changeRequested`, and the add
// button sends `addRequested`. The app then reads the keys and sets `capturing` to the index of
// the trigger that takes them. The last trigger has no remove button, because an action needs one.
Column {
    id: root

    property var triggers: []
    property int maximum: 4
    property int capturing: -1
    property string label

    signal changeRequested(int index)
    signal removed(int index)
    signal addRequested

    spacing: Metrics.space6

    Accessible.role: Accessible.List
    Accessible.name: label

    Repeater {
        model: root.triggers

        Row {
            id: entry

            required property int index
            required property var modelData
            readonly property bool busy: root.capturing === index

            anchors.right: parent.right
            spacing: Metrics.space4

            T.AbstractButton {
                id: chip

                implicitWidth: keys.implicitWidth + 2 * Metrics.space8
                implicitHeight: Metrics.controlHeight
                onClicked: root.changeRequested(entry.index)

                Accessible.name: entry.busy ? qsTr("Press the keys") : entry.modelData.join(" + ")

                contentItem: Item {
                    Row {
                        id: keys

                        anchors.centerIn: parent
                        spacing: Metrics.space4

                        Repeater {
                            model: entry.busy ? [] : entry.modelData

                            Keycap {
                                required property string modelData

                                text: modelData
                            }
                        }

                        Text {
                            visible: entry.busy
                            text: qsTr("Press the keys")
                            color: Theme.accent
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textLabel
                            font.weight: Metrics.weightBody
                        }
                    }
                }

                background: Rectangle {
                    radius: Metrics.radiusControl - 1
                    color: chip.hovered ? Theme.track : Theme.field
                    border.width: entry.busy ? Metrics.focusWidth : 0
                    border.color: Theme.accent

                    Behavior on color {
                        Tint {}
                    }

                    FocusRing {
                        target: chip
                        around: parent.radius
                    }
                }
            }

            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                visible: root.triggers.length > 1
                iconName: "close"
                text: qsTr("Remove the trigger %1").arg(entry.modelData.join(" + "))
                onClicked: root.removed(entry.index)
            }
        }
    }

    IconButton {
        anchors.right: parent.right
        visible: root.triggers.length < root.maximum
        iconName: "plus"
        text: qsTr("Add a trigger")
        onClicked: root.addRequested()
    }
}

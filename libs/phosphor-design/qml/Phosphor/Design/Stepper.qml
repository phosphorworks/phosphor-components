// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The steps of a task that has a fixed order, for example a wizard. A step that is done shows a
// check. The current step has the accent color.
//
//   Stepper { steps: ["Window", "Conditions", "Actions"]; current: 1 }
Row {
    id: root

    property var steps: []
    property int current: 0

    spacing: Metrics.space8

    Accessible.role: Accessible.ProgressBar
    Accessible.name: steps[current] ?? ""
    Accessible.description: qsTr("Step %1 of %2").arg(current + 1).arg(steps.length)

    Repeater {
        model: root.steps

        Row {
            id: step

            required property int index
            required property string modelData
            readonly property bool done: index < root.current
            readonly property bool now: index === root.current

            spacing: Metrics.space8

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                visible: step.index > 0
                width: Metrics.space24
                height: Metrics.lineWidth
                color: step.done || step.now ? Theme.accent : Theme.line
            }

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 22
                height: 22
                radius: 11
                color: step.now ? Theme.accent : step.done ? Theme.tint(Theme.accent, 0.2) : Theme.field

                Behavior on color {
                    Tint {}
                }

                Icon {
                    anchors.centerIn: parent
                    visible: step.done
                    name: "check"
                    size: 12
                    color: Theme.accent
                }

                Text {
                    anchors.centerIn: parent
                    visible: !step.done
                    text: step.index + 1
                    color: step.now ? Theme.ink : Theme.muted
                    font.family: Metrics.fontMono
                    font.pixelSize: Metrics.textCaption
                    font.weight: Metrics.weightStrongMono
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: step.modelData
                textFormat: Text.PlainText
                color: step.now ? Theme.text : Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: step.now ? Metrics.weightStrong : Metrics.weightBody
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// Selects one of the four brand colors as the accent (Theme.accentName). The brand colors are the
// content here, so the swatches read them by name. A palette gives the accent itself, so show this
// picker only for the built-in theme. The chosen swatch changes from a circle to a rounded square.
Row {
    id: root

    property string value: "blue"
    readonly property var _stops: [["blue", Theme.blue], ["cyan", Theme.cyan], ["purple", Theme.purple], ["rose", Theme.rose]]

    signal picked(string value)

    // The focus ring stands two focus offsets outside a swatch, and the ring of the selection one.
    // This gap keeps the two rings of neighbor swatches apart.
    spacing: Metrics.space16

    Repeater {
        model: root._stops

        delegate: T.AbstractButton {
            id: swatch

            Keys.forwardTo: HeldKeys

            required property var modelData
            readonly property bool on: modelData[0] === root.value

            width: 26
            height: 26
            scale: down ? Metrics.pressScaleSmall : 1

            Accessible.name: modelData[0]

            onClicked: {
                root.value = modelData[0];
                root.picked(modelData[0]);
            }

            Behavior on scale {
                SnapSpring {
                    epsilon: 0.002
                }
            }

            background: Rectangle {
                id: face

                radius: swatch.on ? 8 : 13
                color: swatch.modelData[1]

                Behavior on radius {
                    SnapSpring {}
                }

                Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    color: swatch.enabled && swatch.hovered ? Theme.hover : "transparent"

                    Behavior on color {
                        Tint {}
                    }
                }

                // The ring of the selection, in the text color, with a gap of the ground. The focus
                // ring stands outside the place of this ring, also on a swatch that is not chosen. So
                // selection and keyboard focus show apart, and the focus ring does not move when the
                // selection changes.
                Item {
                    anchors.fill: parent
                    anchors.margins: -Metrics.focusOffset

                    Rectangle {
                        id: chosen

                        anchors.fill: parent
                        radius: face.radius + Metrics.focusOffset
                        color: "transparent"
                        border.width: Metrics.focusWidth
                        border.color: Theme.text
                        visible: swatch.on
                    }

                    FocusRing {
                        target: swatch
                        around: chosen.radius
                    }
                }
            }
        }
    }
}

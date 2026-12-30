// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A row of small pictures, and the user selects one. Use it when a picture tells more than a
// name: the curve of an animation, the split of a screen.
//
// `delegate` draws one picture. It reads `parent.modelData`, `parent.index` and
// `parent.selected`. If an item of the model has `text`, the text is below the picture.
//
//   PickerStrip {
//       model: [{ text: "Linear" }, { text: "Standard" }]
//       delegate: CurveEditor { plain: true }
//   }
Row {
    id: root

    property var model: []
    property int current: -1
    property Component delegate
    property string label

    signal picked(int index)

    spacing: Metrics.space8

    Accessible.role: Accessible.List
    Accessible.name: label

    Repeater {
        model: root.model

        T.AbstractButton {
            id: cell

            Keys.forwardTo: HeldKeys

            required property int index
            required property var modelData
            readonly property bool selected: index === root.current
            readonly property string caption: modelData !== null && typeof modelData === "object" && modelData.text !== undefined ? modelData.text : ""

            implicitWidth: column.implicitWidth
            implicitHeight: column.implicitHeight
            onClicked: {
                root.current = index;
                root.picked(index);
            }

            Accessible.name: caption
            Accessible.description: selected ? qsTr("Selected") : ""

            contentItem: Column {
                id: column

                spacing: Metrics.space4

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: picture.width + 2 * Metrics.space2 + 2 * Metrics.focusWidth
                    height: picture.height + 2 * Metrics.space2 + 2 * Metrics.focusWidth
                    radius: Metrics.radiusInner + Metrics.space4
                    color: "transparent"
                    border.width: Metrics.focusWidth
                    border.color: cell.selected ? Theme.accent : cell.enabled && cell.hovered ? Theme.line : "transparent"

                    Loader {
                        id: picture

                        readonly property var modelData: cell.modelData
                        readonly property int index: cell.index
                        readonly property bool selected: cell.selected

                        anchors.centerIn: parent
                        sourceComponent: root.delegate
                    }

                    FocusRing {
                        target: cell
                        around: parent.radius
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: cell.caption !== ""
                    text: cell.caption
                    textFormat: Text.PlainText
                    color: cell.selected ? Theme.text : Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textCaption
                    font.weight: Metrics.weightBody
                }
            }

            background: Item {}
        }
    }
}

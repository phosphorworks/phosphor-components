// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A row of small pictures, and the user selects one. Use it when a picture tells more than a
// name: the curve of an animation, the split of a screen.
//
// `delegate` draws one picture. It reads `parent.modelData`, `parent.index` and
// `parent.selected`. If an item of the model has `text`, the text is below the picture. Set
// `captionWidth` for texts that the user wrote: a longer one ends with "…". The delegate can then
// show all of it, for example in a tooltip, while `parent.captionCut` and `parent.pointed` are true.
//
// With a `width`, the pictures that do not fit go to the next row.
//
//   PickerStrip {
//       model: [{ text: "Linear" }, { text: "Standard" }]
//       delegate: CurveEditor { plain: true }
//   }
Flow {
    id: root

    property var model: []
    property int current: -1
    property Component delegate
    property string label
    property real captionWidth: Infinity
    // The picture below the pointer. It comes before the one with the keyboard, so that one tooltip shows and not two.
    property Item _hovered: null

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
            hoverEnabled: true
            onHoveredChanged: {
                if (hovered)
                    root._hovered = cell;
                else if (root._hovered === cell)
                    root._hovered = null;
            }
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
                        readonly property bool captionCut: captionText.truncated
                        readonly property bool pointed: cell.hovered || (cell.visualFocus && root._hovered === null)

                        anchors.centerIn: parent
                        sourceComponent: root.delegate
                    }

                    FocusRing {
                        target: cell
                        around: parent.radius
                    }
                }

                Text {
                    id: captionText

                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(implicitWidth, root.captionWidth)
                    elide: Text.ElideRight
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

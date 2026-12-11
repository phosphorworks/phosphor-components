// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// The row of a window below the title bar, with the tabs and the controls of the app. The desktop
// draws the title bar and its window buttons. Thus an app puts its tabs and its controls in this
// row, not in the title bar. The row has no window buttons.
//
// Put one TabStrip in the row, or two for a window with two panels. With two strips, `split` is
// the x of the second panel in the coordinates of the row. The first strip ends one gap before
// it. The second strip starts there, above its panel. With `split` below 0, the one strip
// takes the width of the row. The row sets the x, the y and the width of each strip, so do not
// set them on a strip.
//
// `addVisible` puts the button for a new tab at the right end (`added`). A strip with its own
// button for a new tab, one for each panel, needs no button here. Put the controls of the app in
// `tools`, after that button.
//
//   WindowRow {
//       addVisible: true
//       TabStrip { model: tabs; addVisible: false }
//       tools: IconButton { iconName: "commands"; text: qsTr("Commands") }
//       onAdded: session.newTab()
//   }
Rectangle {
    id: root

    property real split: -1
    property bool addVisible: false
    property alias tools: toolSlot.data
    default property alias content: slot.data
    readonly property real room: slot.width

    signal added

    // Gives each strip its part of the row.
    function _layout() {
        // A Repeater in the row is an item too, but the strips that it makes are the parts.
        const parts = Array.from(slot.children).filter(child => !(child instanceof Repeater));
        for (let i = 0; i < parts.length; ++i) {
            const part = parts[i];
            part.y = Qt.binding(() => (slot.height - part.height) / 2);
            if (i === 0) {
                part.x = 0;
                part.width = Qt.binding(() => root.split >= 0 ? Math.max(0, root.split - slot.x - Metrics.gap) : slot.width);
            } else {
                part.x = Qt.binding(() => root.split >= 0 ? root.split - slot.x : 0);
                part.width = Qt.binding(() => Math.max(0, slot.width - part.x));
            }
        }
    }

    implicitWidth: 480
    implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight) + Metrics.space8
    color: Theme.sidebar

    Accessible.role: Accessible.ToolBar
    Accessible.name: qsTr("Tabs")

    Item {
        id: slot

        x: Metrics.space8
        width: trailing.x - Metrics.space4 - x
        height: parent.height
        // After the strips exist: a layout during their creation reads the bindings of the
        // owner while they are evaluated, which is a binding loop.
        onChildrenChanged: Qt.callLater(root._layout)
    }

    Row {
        id: trailing

        anchors.right: parent.right
        anchors.rightMargin: Metrics.space8
        anchors.verticalCenter: parent.verticalCenter
        spacing: Metrics.space2

        IconButton {
            objectName: "add"
            anchors.verticalCenter: parent.verticalCenter
            visible: root.addVisible
            iconName: "plus"
            text: qsTr("New tab")
            onClicked: root.added()
        }

        Row {
            id: toolSlot

            anchors.verticalCenter: parent.verticalCenter
            spacing: Metrics.space2
        }
    }
}

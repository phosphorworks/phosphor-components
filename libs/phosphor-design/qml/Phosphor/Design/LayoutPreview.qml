// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A small picture of the windows on one workspace, each in its real position. The focused window
// has an edge in the accent color, the same as the frame of the real window. Use it in the bar, in
// the overview and in a list of layouts.
//
// Each window is an object with `x`, `y`, `w` and `h` from 0 to 1. `focused` and `icon` are
// optional. Below 60 units of width, the picture shows no icons, and a window with `floating` has
// an edge in the color of the surface around it, so that it stands out from the window below it.
// Its corners are almost square there, because rounder corners make a window of that size a circle.
//
// `icon` is a line icon of the set. `art` is for the icons of the apps: the component fills the
// place of the icon in each window, and it reads the window from `parent.window`. An entry with a
// `label` is a zone, and shows its number and no `art`.
//
// The picture also shows the zones of a layout. A zone has a `label`, which is its number, and
// `selected` gives it the accent color: the zone that gets the window. `axis` is "horizontal" or
// "vertical" for a strip that continues past the screen. An arrow at each end then shows the
// direction.
//
//   LayoutPreview { windows: [{ x: 0, y: 0, w: 0.6, h: 1, focused: true }, { x: 0.6, y: 0, w: 0.4, h: 1 }] }
Item {
    id: root

    property var windows: []
    // The space between two windows, and the radius of a window.
    property real gap: width < 60 ? 1 : Metrics.space2
    property real radius: width < 60 ? 2 : Metrics.radiusInner
    property color windowColor: Theme.surface
    property string axis
    property Component art: null

    implicitWidth: 160
    implicitHeight: 100

    Accessible.role: Accessible.Graphic

    Repeater {
        model: root.windows

        Rectangle {
            id: pane

            required property var modelData
            readonly property bool focused: modelData.focused === true
            readonly property bool selected: modelData.selected === true
            // A window that is smaller than the icon shows no icon.
            readonly property bool _iconFits: root.width >= 60 && width >= Metrics.iconSmall + Metrics.space6 && height >= Metrics.iconSmall + Metrics.space6

            x: Math.round(modelData.x * root.width) + root.gap
            y: Math.round(modelData.y * root.height) + root.gap
            width: Math.round(modelData.w * root.width) - 2 * root.gap
            height: Math.round(modelData.h * root.height) - 2 * root.gap
            radius: root.width < 60 && modelData.floating === true ? Math.min(1, root.radius) : root.radius
            color: selected ? Theme.tint(Theme.accent, root.width < 60 ? 1 : 0.32) : root.width < 60 && focused ? Theme.text : root.windowColor
            border.width: root.width < 60 ? 0 : focused ? Metrics.focusWidth : Metrics.lineWidth
            border.color: focused || selected ? Theme.accent : Theme.line

            Rectangle {
                objectName: "floatingEdge"
                anchors.fill: parent
                anchors.margins: -Metrics.lineWidth
                z: -1
                visible: root.width < 60 && parent.modelData.floating === true
                radius: parent.radius + Metrics.lineWidth
                color: Theme.surface
            }

            Behavior on color {
                Tint {}
            }

            Behavior on x {
                FlowSpring {}
            }
            Behavior on y {
                FlowSpring {}
            }
            Behavior on width {
                FlowSpring {}
            }
            Behavior on height {
                FlowSpring {}
            }

            Loader {
                readonly property var window: parent.modelData

                anchors.centerIn: parent
                width: Metrics.iconSmall
                height: Metrics.iconSmall
                active: root.art !== null && parent._iconFits && (parent.modelData.label ?? "") === ""
                sourceComponent: root.art
            }

            // An Icon is a shape with a path, and a list of previews can have a hundred windows. So only a window that
            // shows one makes it.
            Loader {
                anchors.centerIn: parent
                active: root.art === null && pane._iconFits && pane.modelData.icon !== undefined

                sourceComponent: Icon {
                    name: pane.modelData.icon ?? ""
                    size: Metrics.iconSmall
                    color: pane.focused ? Theme.text : Theme.muted
                }
            }

            // The number of a zone. A zone that is too small shows no number, and only a zone with one makes the text.
            Loader {
                anchors.centerIn: parent
                active: root.width >= 60 && (pane.modelData.label ?? "") !== "" && (root.art !== null || pane.modelData.icon === undefined) && pane.width >= 16 && pane.height >= 16

                sourceComponent: Text {
                    text: pane.modelData.label ?? ""
                    textFormat: Text.PlainText
                    color: pane.selected ? Theme.text : Theme.muted
                    font.family: Metrics.fontMono
                    font.pixelSize: Math.max(Metrics.textCaption, Math.min(Metrics.textTitle, Math.min(pane.width, pane.height) * 0.36))
                    font.weight: Metrics.weightStrongMono
                }
            }
        }
    }

    // The arrows of a strip.
    Repeater {
        model: root.axis !== "" && root.width >= 60 ? 2 : 0

        Icon {
            required property int index
            readonly property bool vertical: root.axis === "vertical"

            x: vertical ? (root.width - size) / 2 : index === 0 ? -size / 2 : root.width - size / 2
            y: vertical ? (index === 0 ? -size / 2 : root.height - size / 2) : (root.height - size) / 2
            name: index === 0 ? "chevronLeft" : "chevronRight"
            rotation: vertical ? 90 : 0
            size: Metrics.iconSmall
            color: Theme.muted
        }
    }
}

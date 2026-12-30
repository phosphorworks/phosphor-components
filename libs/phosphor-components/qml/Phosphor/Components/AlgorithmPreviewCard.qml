// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Phosphor.Design as Design

/**
 * Selectable tiling algorithm card built on Phosphor.Design, AlgorithmPreview,
 * and CapabilityBadgeRow.
 *
 * Displays a framed zone preview, optional caption, title, capability badges,
 * and description. Emits activated() on pointer click or keyboard activation.
 */
T.AbstractButton {
    id: root

    Keys.forwardTo: Design.HeldKeys

    property string title: ""
    property string description: ""
    property bool selected: false
    property var zones: []
    property var capabilities: ({})
    property string captionText: ""
    property int windowCount: 4
    property real splitRatio: 0.6
    property int masterCount: 1
    property string zoneNumberDisplay: "all"
    property real previewWidth: 240
    property real previewHeight: 135

    signal activated

    implicitWidth: Math.max(previewWidth + Design.Metrics.padCard * 2, contentColumn.implicitWidth + Design.Metrics.padCard * 2)
    implicitHeight: contentColumn.implicitHeight + Design.Metrics.padCard * 2
    padding: Design.Metrics.padCard
    hoverEnabled: true
    activeFocusOnTab: true
    scale: down ? Design.Metrics.pressScale : 1
    onClicked: root.activated()

    Accessible.role: Accessible.Button
    Accessible.name: root.title
    Accessible.description: root.description
    Accessible.checkable: true
    Accessible.checked: root.selected

    Behavior on scale {
        Design.SnapSpring {
            epsilon: 0.002
        }
    }

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }

    background: Rectangle {
        radius: Design.Metrics.radiusCard
        color: Design.Theme.card
        border.width: root.selected ? Design.Metrics.focusWidth : Design.Metrics.lineWidth
        border.color: root.selected ? Design.Theme.accent : Design.Theme.line

        Behavior on border.color {
            Design.Tint {}
        }

        // Translucent selection/hover tint over the opaque card ground.
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: root.selected ? Design.Theme.selected : root.enabled && root.hovered ? Design.Theme.hover : Design.Theme.tint(Design.Theme.hover, 0)

            Behavior on color {
                Design.Tint {}
            }
        }

        Design.FocusRing {
            target: root
            around: parent.radius
        }
    }

    contentItem: ColumnLayout {
        id: contentColumn

        spacing: Design.Metrics.space8

        // Framed zone preview well
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredWidth: root.previewWidth
            Layout.preferredHeight: root.previewHeight
            radius: Design.Metrics.radiusInner
            color: Design.Theme.desktop
            border.width: Design.Metrics.lineWidth
            border.color: Design.Theme.line
            clip: true

            AlgorithmPreview {
                anchors.fill: parent
                anchors.margins: Design.Metrics.space4
                zones: root.zones
                zoneNumberDisplay: root.zoneNumberDisplay
                windowCount: root.windowCount
                splitRatio: root.splitRatio
                masterCount: root.masterCount
                capabilities: root.capabilities
                isActive: root.selected
                isHovered: true
            }

            Rectangle {
                visible: root.selected
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: Design.Metrics.space6
                width: Design.Metrics.space20
                height: Design.Metrics.space20
                radius: width / 2
                color: Design.Theme.accent

                Design.Icon {
                    anchors.centerIn: parent
                    name: "check"
                    size: 12
                    color: Design.Theme.ink
                }
            }
        }

        // Optional monospace caption under the preview
        Text {
            visible: root.captionText !== ""
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: root.captionText
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Design.Theme.muted
            font.family: Design.Metrics.fontMono
            font.pixelSize: Design.Metrics.textCaption
            font.weight: Design.Metrics.weightBody
        }

        // Title and capability badges
        RowLayout {
            visible: root.title !== "" || badges.hasBadges
            Layout.fillWidth: true
            spacing: Design.Metrics.space6

            Text {
                Layout.fillWidth: true
                text: root.title
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Design.Theme.text
                font.family: Design.Metrics.fontUi
                font.pixelSize: Design.Metrics.textBody
                font.weight: Design.Metrics.weightStrong
            }

            CapabilityBadgeRow {
                id: badges

                layoutData: root.capabilities || ({})
            }
        }

        // Optional description
        Text {
            visible: root.description !== ""
            Layout.fillWidth: true
            text: root.description
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
            color: Design.Theme.muted
            font.family: Design.Metrics.fontUi
            font.pixelSize: Design.Metrics.textLabel
            font.weight: Design.Metrics.weightBody
        }
    }
}

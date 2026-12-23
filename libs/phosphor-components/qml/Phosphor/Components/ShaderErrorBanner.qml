// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Phosphor.Design as Design

/**
 * Error card for a live shader preview.
 *
 * Shown overlaid on the preview surface when a shader fails to come up: an
 * error icon, a "Shader failed to load" heading, and the raw (scrollable,
 * monospaced) error log. The log is a glslang compile log on a bake failure,
 * but most of the reachable messages are LOAD failures (an unusable URL, a
 * missing zone.vert, a fragment file that will not open), so the heading
 * deliberately says load rather than compile. Its one production consumer is
 * the settings shader browser. The live daemon overlay shows the same errorLog
 * text through its own inline card in RenderNodeOverlayContent.qml rather than
 * through this component.
 *
 * The host sets `errorLog` (typically `ZoneShaderItem.errorLog`) and positions
 * this with anchors; it self-hides when the log is empty.
 */
Control {
    id: root

    /// The load or compile error text. Empty hides the banner.
    property string errorLog: ""

    visible: errorLog.length > 0
    padding: Design.Metrics.space8

    background: Rectangle {
        color: Design.Theme.surface
        opacity: 0.96
        radius: Design.Metrics.space4
        border.color: Design.Theme.danger
        border.width: Design.Metrics.lineWidth
    }

    contentItem: ColumnLayout {
        spacing: Design.Metrics.space4

        RowLayout {
            Layout.fillWidth: true
            spacing: Design.Metrics.space4

            Design.Icon {
                name: "error"
                color: Design.Theme.danger
                size: Design.Metrics.iconSmall
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Shader failed to load", "@info:status shader preview")
                textFormat: Text.PlainText
                font.family: Design.Metrics.fontUi
                font.pixelSize: Design.Metrics.textHeading
                font.weight: Design.Metrics.weightStrong
                color: Design.Theme.danger
                elide: Text.ElideRight
            }
        }

        // GLSL errors can span several lines — keep them scrollable rather than
        // letting the card grow unbounded over the preview.
        ScrollView {
            id: errorScroll

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            // The label wraps to availableWidth, but the ScrollView would
            // otherwise derive contentWidth from the label's unwrapped
            // implicitWidth, leaving a dead horizontal scroll range on long
            // single-line GLSL errors.
            contentWidth: availableWidth

            Label {
                // The ScrollView's own availableWidth, not the Control's —
                // a non-overlay vertical scrollbar narrows the viewport and
                // the full Control width would overflow past it.
                width: errorScroll.availableWidth
                text: root.errorLog
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                font.family: Design.Metrics.fontMono
                font.pixelSize: Design.Metrics.textLabel
                font.weight: Design.Metrics.weightBody
                color: Design.Theme.text
                // No Accessible.name override — the Label's own text (the
                // error log) is the default accessible name, and replacing it
                // would hide the actual error from assistive technology.
                Accessible.description: qsTr("Shader error details", "@info:whatsthis")
            }
        }
    }
}

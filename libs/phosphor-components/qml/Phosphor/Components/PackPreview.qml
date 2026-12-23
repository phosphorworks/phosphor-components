// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes
import Phosphor.Design as Design

/**
 * Framed shader and effect pack preview built on Phosphor.Design.PreviewFrame,
 * ShaderPreviewPlaceholder, and ShaderErrorBanner.
 *
 * Hosts can inject a live GPU shader canvas as default child content
 * (previewContent). When no custom content is provided, renders a built-in
 * sample frame for "zone", "decoration", "animation", or "pointer" with zero
 * C++ shader dependency.
 */
Item {
    id: root

    /// Preview family: "zone", "decoration", "animation", or "pointer".
    property string previewKind: "zone"
    /// Master activation flag. False shows ShaderPreviewPlaceholder.
    property bool active: true
    /// True while the live preview is compiling or loading.
    property bool loading: false
    /// Non-empty displays ShaderErrorBanner with the scrollable plain-text log.
    property string errorText: ""
    /// Custom placeholder text when inactive or loading.
    property string placeholderText: ""
    /// Caption shown on the built-in decoration sample card.
    property string cardTitle: qsTr("Sample Window", "@title sample window in a shader preview")
    /// Width-to-height ratio for implicitHeight derivation.
    property real aspectRatio: 16 / 9
    /// Optional injectable live preview content (e.g. a GPU shader canvas).
    default property alias previewContent: customSlot.data

    readonly property bool hasCustomPreview: customSlot.children.length > 0
    readonly property string effectiveStatus: {
        if (root.errorText.length > 0)
            return "error";
        if (!root.active)
            return "unavailable";
        if (root.loading)
            return "loading";
        return "ready";
    }

    implicitWidth: 320
    implicitHeight: Math.round(implicitWidth / Math.max(0.25, isFinite(aspectRatio) ? aspectRatio : (16 / 9)))

    Accessible.role: Accessible.Graphic
    Accessible.name: root.cardTitle

    Design.PreviewFrame {
        id: frame

        objectName: "packPreviewFrame"
        anchors.fill: parent
        // Keep PreviewFrame in "ready" when a custom live preview is loading so
        // its slot stays visible and does not starve ShaderEffectSource chains.
        status: (!root.hasCustomPreview && root.effectiveStatus === "loading") ? "loading" : "ready"
        text: root.placeholderText !== "" ? root.placeholderText : qsTr("Loading preview…", "@info:placeholder shader preview")

        // Injected host GPU preview slot
        Item {
            id: customSlot

            objectName: "packPreviewCustomSlot"
            anchors.fill: parent
            visible: root.active && root.errorText === "" && root.hasCustomPreview
        }

        // Built-in sample stage when no custom GPU content is injected
        Item {
            id: builtInStage

            objectName: "packPreviewBuiltInStage"
            anchors.fill: parent
            visible: root.effectiveStatus === "ready" && !root.hasCustomPreview

            Rectangle {
                anchors.fill: parent
                color: Design.Theme.desktop
            }

            // "zone" sample: 3-zone placement preview
            ZonePreview {
                objectName: "packPreviewZoneSample"
                anchors.fill: parent
                anchors.margins: Design.Metrics.space12
                visible: root.previewKind === "zone"
                isHovered: true
                showZoneNumbers: true
                zonePadding: Design.Metrics.space6
                edgeGap: Design.Metrics.space4
                zones: [
                    {
                        "x": 0,
                        "y": 0,
                        "width": 0.56,
                        "height": 1,
                        "zoneNumber": 1
                    },
                    {
                        "x": 0.56,
                        "y": 0,
                        "width": 0.44,
                        "height": 0.5,
                        "zoneNumber": 2
                    },
                    {
                        "x": 0.56,
                        "y": 0.5,
                        "width": 0.44,
                        "height": 0.5,
                        "zoneNumber": 3
                    }
                ]
            }

            // "decoration" sample: shared DecorationPreviewCard
            DecorationPreviewCard {
                objectName: "packPreviewDecorationSample"
                anchors.centerIn: parent
                width: Math.round(parent.width * 0.72)
                height: Math.round(parent.height * 0.72)
                visible: root.previewKind === "decoration"
                title: root.cardTitle
            }

            // "animation" sample: motion trail ghost frames and foreground window
            Item {
                objectName: "packPreviewAnimationSample"
                anchors.fill: parent
                visible: root.previewKind === "animation"

                Rectangle {
                    x: Math.round(parent.width * 0.1)
                    y: Math.round(parent.height * 0.34)
                    width: Math.round(parent.width * 0.36)
                    height: Math.round(parent.height * 0.44)
                    radius: Design.Metrics.radiusInner
                    color: Design.Theme.tint(Design.Theme.accent, 0.12)
                    border.width: Design.Metrics.lineWidth
                    border.color: Design.Theme.tint(Design.Theme.accent, 0.35)
                }

                Rectangle {
                    x: Math.round(parent.width * 0.28)
                    y: Math.round(parent.height * 0.25)
                    width: Math.round(parent.width * 0.42)
                    height: Math.round(parent.height * 0.5)
                    radius: Design.Metrics.radiusInner
                    color: Design.Theme.tint(Design.Theme.accent, 0.22)
                    border.width: Design.Metrics.lineWidth
                    border.color: Design.Theme.tint(Design.Theme.accent, 0.55)
                }

                DecorationPreviewCard {
                    x: Math.round(parent.width * 0.46)
                    y: Math.round(parent.height * 0.16)
                    width: Math.round(parent.width * 0.44)
                    height: Math.round(parent.height * 0.56)
                    title: root.cardTitle
                }
            }

            // "pointer" sample: concentric reach rings and crisp cursor arrow
            Item {
                objectName: "packPreviewPointerSample"
                anchors.fill: parent
                visible: root.previewKind === "pointer"

                Repeater {
                    model: [0.56, 0.38, 0.22]

                    Rectangle {
                        required property real modelData
                        required property int index

                        anchors.centerIn: parent
                        width: Math.round(Math.min(parent.width, parent.height) * modelData)
                        height: width
                        radius: width / 2
                        color: Design.Theme.tint(Design.Theme.accent, 0.08 + index * 0.06)
                        border.width: Design.Metrics.lineWidth
                        border.color: Design.Theme.tint(Design.Theme.accent, 0.3 + index * 0.18)
                    }
                }

                Shape {
                    anchors.centerIn: parent
                    width: 24
                    height: 24
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        fillColor: Design.Theme.text
                        strokeColor: Design.Theme.desktop
                        strokeWidth: 1.5
                        joinStyle: ShapePath.RoundJoin

                        PathSvg {
                            path: "M 5 3 L 5 19 L 9.5 15 L 13 21 L 15.5 19.8 L 12 14 L 18 14 Z"
                        }
                    }
                }
            }
        }

        // Opaque loading cover over customSlot so ShaderEffectSource keeps rendering underneath
        Rectangle {
            objectName: "packPreviewCustomLoadingCover"
            anchors.fill: parent
            visible: root.hasCustomPreview && root.effectiveStatus === "loading"
            radius: Design.Metrics.radiusCard
            color: Design.Theme.field

            Column {
                anchors.centerIn: parent
                spacing: Design.Metrics.space8

                Design.Spinner {
                    anchors.horizontalCenter: parent.horizontalCenter
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(implicitWidth, root.width - 2 * Design.Metrics.space16)
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.placeholderText !== "" ? root.placeholderText : qsTr("Loading preview…", "@info:placeholder shader preview")
                    textFormat: Text.PlainText
                    color: Design.Theme.muted
                    font.family: Design.Metrics.fontUi
                    font.pixelSize: Design.Metrics.textLabel
                    font.weight: Design.Metrics.weightBody
                }
            }
        }

        // Inactive placeholder cover
        ShaderPreviewPlaceholder {
            id: placeholder

            objectName: "packPreviewPlaceholder"
            anchors.fill: parent
            visible: root.effectiveStatus === "unavailable"
            backgroundColor: Design.Theme.field
            radius: Design.Metrics.radiusCard
            text: root.placeholderText !== "" ? root.placeholderText : qsTr("Preview unavailable", "@info:placeholder shader preview")
        }

        // Error banner overlay
        ShaderErrorBanner {
            id: errorBanner

            objectName: "packPreviewErrorBanner"
            anchors.fill: parent
            anchors.margins: Design.Metrics.space8
            errorLog: root.errorText
        }
    }
}

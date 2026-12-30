// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Layouts
import Phosphor.Design
import org.phosphor.control as PhosphorControl

// Slide-in action bar shown when ApplicationController.dirty is true. Uses a
// Theme.card surface with FlowSpring height reveal, an optional context
// message, and flat Discard / highlighted Apply buttons.
ColumnLayout {
    id: root

    required property PhosphorControl.ApplicationController controller
    property string message: ""
    property bool confirmDiscard: true
    readonly property bool actionsBusy: root.controller ? (root.controller.applying || root.controller.discarding) : false
    readonly property string effectiveMessage: {
        if (root.message.length > 0)
            return root.message;
        if (root.controller && root.controller.unsavedChangesMessage.length > 0)
            return root.controller.unsavedChangesMessage;
        return "";
    }

    signal discardRequested
    signal saveRequested

    spacing: 0

    Rectangle {
        id: accentLine

        property bool _ready: false

        Component.onCompleted: _ready = true
        Layout.fillWidth: true
        implicitHeight: Metrics.lineWidth
        color: root.controller && root.controller.dirty ? Theme.accent : Theme.line

        Behavior on color {
            enabled: accentLine._ready

            Tint {}
        }
    }

    Item {
        id: barClip

        property bool _ready: false
        property real _targetHeight: root.controller && root.controller.dirty ? Math.max(Metrics.barHeight + Metrics.space12, barRow.implicitHeight + Metrics.space16) : 0

        Component.onCompleted: _ready = true
        Layout.fillWidth: true
        Layout.preferredHeight: Math.max(0, _targetHeight)
        clip: true

        Behavior on _targetHeight {
            enabled: barClip._ready

            FlowSpring {
                epsilon: 0.05
            }
        }

        Rectangle {
            id: barSurface

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: Math.max(Metrics.barHeight + Metrics.space12, barRow.implicitHeight + Metrics.space16, barClip.height)
            visible: barClip.Layout.preferredHeight > 0.5
            color: Theme.card

            RowLayout {
                id: barRow

                anchors.fill: parent
                anchors.leftMargin: Metrics.pageMargin
                anchors.rightMargin: Metrics.pageMargin
                spacing: Metrics.gap

                Text {
                    objectName: "unsavedChangesLabel"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    Layout.alignment: Qt.AlignVCenter
                    visible: root.effectiveMessage.length > 0
                    text: root.effectiveMessage
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.muted
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textBody
                    font.weight: Metrics.weightBody
                }

                Item {
                    Layout.fillWidth: true
                    visible: root.effectiveMessage.length === 0
                }

                PushButton {
                    objectName: "discardChangesButton"
                    Layout.alignment: Qt.AlignVCenter
                    flat: true
                    text: root.controller && root.controller.discarding ? qsTr("Discarding…") : qsTr("Discard")
                    enabled: !root.actionsBusy
                    Accessible.name: qsTr("Discard changes")
                    onClicked: {
                        if (root.confirmDiscard) {
                            confirmDiscardDialog.open();
                        } else if (root.controller) {
                            root.controller.discardAllAsync();
                            root.discardRequested();
                        }
                    }
                }

                PushButton {
                    objectName: "applyChangesButton"
                    Layout.alignment: Qt.AlignVCenter
                    highlighted: true
                    text: root.controller && root.controller.applying ? qsTr("Applying…") : qsTr("Apply")
                    enabled: !root.actionsBusy
                    Accessible.name: qsTr("Apply settings")
                    onClicked: {
                        if (!root.controller)
                            return;
                        root.controller.applyAllAsync();
                        root.saveRequested();
                    }
                }
            }
        }
    }

    DiscardChangesDialog {
        id: confirmDiscardDialog

        objectName: "footerDiscardDialog"
        title: qsTr("Discard changes?")
        subtitle: qsTr("Discard all unsaved changes?")
        applyAvailable: false
        onDiscardConfirmed: {
            if (!root.controller)
                return;
            root.controller.discardAllAsync();
            root.discardRequested();
        }
    }
}

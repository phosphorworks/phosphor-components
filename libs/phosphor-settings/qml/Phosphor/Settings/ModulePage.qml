// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Layouts
import Phosphor.Design
import org.phosphor.control as PhosphorControl

// Placeholder page shown while a control module is loading, crashed/stopped,
// failed to load, or refused for version mismatch. Uses Spinner and EmptyState
// from Phosphor.Design with a selectable diagnostic reason field.
Item {
    id: root

    required property PhosphorControl.ModulePlaceholderPage controller
    required property PhosphorControl.ApplicationController settingsApp
    property bool loading: false
    property PhosphorControl.ModuleHost moduleHost: null
    property string moduleId: ""

    readonly property string _name: root.controller ? root.controller.moduleName : ""
    readonly property bool _failed: root.controller ? root.controller.failed : false
    readonly property bool _disabled: root.controller ? root.controller.disabledAfterCrash : false
    readonly property bool _incompatible: root.controller ? root.controller.incompatible : false
    readonly property bool _canRetry: root.controller ? root.controller.canRetry : (root.moduleHost !== null && root.moduleId.length > 0)
    readonly property string _reason: root.controller ? root.controller.reason : ""
    readonly property string _hostName: {
        const explicitName = root.controller ? root.controller.hostDisplayName : "";
        if (explicitName.length > 0)
            return explicitName;
        return Qt.application.displayName;
    }

    function _retry(): void {
        if (root.controller)
            root.controller.retry();
        else if (root.moduleHost && root.moduleId.length > 0)
            root.moduleHost.retryModule(root.moduleId);
    }

    SettingsFlickable {
        id: scroller

        anchors.fill: parent
        contentWidth: width
        naturalContentHeight: Math.max(height, contentColumn.implicitHeight + 2 * Metrics.pageMargin)

        ColumnLayout {
            id: contentColumn

            x: Math.max(Metrics.pageMargin, Math.round((scroller.width - width) / 2))
            y: Math.max(Metrics.pageMargin, Math.round((scroller.height - implicitHeight) / 2))
            width: Math.min(Math.max(0, scroller.width - 2 * Metrics.pageMargin), Metrics.readingWidth)
            spacing: Metrics.gapLoose

            Spinner {
                objectName: "modulePageSpinner"
                Layout.alignment: Qt.AlignHCenter
                visible: root.loading
                size: 24
                Accessible.role: Accessible.Indicator
                Accessible.name: qsTr("Loading")
            }

            EmptyState {
                objectName: "modulePageState"
                Layout.fillWidth: true
                visible: !root.loading
                iconName: root._disabled || root._failed || root._incompatible ? "warning" : "package"
                text: {
                    if (root._incompatible) {
                        if (root._hostName.length > 0)
                            return qsTr("The %1 settings do not fit this version of %2.").arg(root._name).arg(root._hostName);
                        return qsTr("The %1 settings do not fit this version of the settings host.").arg(root._name);
                    }
                    if (root._disabled)
                        return qsTr("The %1 settings stopped at the last start.").arg(root._name);
                    if (root._failed)
                        return qsTr("%1 could not be loaded").arg(root._name);
                    return qsTr("%1 is not loaded yet").arg(root._name);
                }

                PushButton {
                    objectName: "moduleRetryButton"
                    visible: !root._incompatible && root._canRetry
                    text: root._failed || root._disabled ? qsTr("Try again") : qsTr("Load")
                    onClicked: root._retry()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: Metrics.lineWidth
                color: Theme.line
                visible: reasonField.visible
            }

            TextEdit {
                id: reasonField

                objectName: "moduleFailureReason"
                Layout.fillWidth: true
                Layout.preferredWidth: 0
                visible: !root.loading && (root._failed || root._incompatible) && root._reason.length > 0
                readOnly: true
                selectByMouse: true
                text: root._reason
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                horizontalAlignment: TextEdit.AlignHCenter
                color: Theme.muted
                selectionColor: Theme.tint(Theme.accent, 0.45)
                selectedTextColor: Theme.text
                font.family: Metrics.fontMono
                font.pixelSize: Metrics.textLabel
                font.weight: Metrics.weightBody
                activeFocusOnTab: true
                Accessible.name: qsTr("Technical details")
            }
        }
    }
}

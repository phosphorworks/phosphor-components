// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A list of configuration files grouped by owner. Each entry in `files` is
// { ownerId, ownerName, filePath, error, hasError, canOpen }. Files with `hasError` show an error
// InlineMessage above the section, and each entry appears in a SettingRow with its path in
// `Metrics.fontMono` and an optional "Open file" action.
//
//   ConfigFilesList {
//       files: controller.configFiles
//       onOpenFileRequested: path => controller.openFile(path)
//   }
Column {
    id: root

    property var files: []
    property string title: qsTr("Files")

    signal openFileRequested(string path)

    readonly property var _files: {
        const list = files;
        const count = list && typeof list !== "string" && typeof list.length === "number" ? list.length : 0;
        const out = [];
        for (let i = 0; i < count; ++i) {
            const raw = list[i];
            if (!raw || typeof raw !== "object")
                continue;
            const ownerId = String(raw.ownerId ?? i);
            const ownerName = String(raw.ownerName ?? ownerId);
            const filePath = String(raw.filePath ?? "");
            const error = String(raw.error ?? "");
            const hasError = raw.hasError !== undefined ? raw.hasError === true : error !== "";
            out.push({
                "ownerId": ownerId,
                "ownerName": ownerName,
                "filePath": filePath,
                "error": error,
                "hasError": hasError,
                "canOpen": raw.canOpen === true && filePath !== ""
            });
        }
        return out;
    }

    readonly property var _errorFiles: _files.filter(entry => entry.hasError)

    width: parent ? parent.width : Metrics.pageWidth
    spacing: Metrics.gapSection

    Accessible.role: Accessible.Grouping
    Accessible.name: root.title

    Column {
        id: errorBanners

        objectName: "errorBanners"
        width: parent.width
        visible: root._errorFiles.length > 0
        spacing: Metrics.gapLoose

        Repeater {
            model: root._errorFiles

            InlineMessage {
                required property var modelData

                objectName: "errorBanner_" + modelData.ownerId
                width: errorBanners.width
                kind: "error"
                text: modelData.error !== "" ? modelData.error : qsTr("The file of %1 has an error.").arg(modelData.ownerName)

                PushButton {
                    objectName: "errorOpenButton_" + modelData.ownerId
                    visible: modelData.canOpen
                    text: qsTr("Open file")
                    Accessible.name: qsTr("Open file, %1").arg(modelData.ownerName)
                    onClicked: root.openFileRequested(modelData.filePath)
                }
            }
        }
    }

    SettingSection {
        id: filesSection

        objectName: "filesSection"
        width: parent.width
        text: root.title

        SettingGroup {
            width: parent.width
            visible: root._files.length > 0

            Repeater {
                model: root._files

                SettingRow {
                    id: fileRow

                    required property var modelData

                    objectName: "fileRow_" + modelData.ownerId
                    text: modelData.ownerName

                    Row {
                        spacing: Metrics.space8

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: fileRow.modelData.filePath !== ""
                            width: fileRow.width > 0 ? Math.min(implicitWidth, Math.max(120, fileRow.width * 0.48)) : implicitWidth
                            text: fileRow.modelData.filePath
                            textFormat: Text.PlainText
                            elide: Text.ElideMiddle
                            color: Theme.muted
                            font.family: Metrics.fontMono
                            font.pixelSize: Metrics.textLabel
                            font.weight: Metrics.weightBody
                            // The user must see the path as it is. The ligatures of the font show "--" as one dash.
                            font.features: {
                                "liga": 0,
                                "calt": 0
                            }
                        }

                        PushButton {
                            objectName: "openButton_" + fileRow.modelData.ownerId
                            anchors.verticalCenter: parent.verticalCenter
                            visible: fileRow.modelData.canOpen
                            text: qsTr("Open file")
                            Accessible.name: qsTr("Open file, %1").arg(fileRow.modelData.ownerName)
                            onClicked: root.openFileRequested(fileRow.modelData.filePath)
                        }
                    }
                }
            }
        }

        EmptyState {
            objectName: "emptyFilesState"
            width: parent.width
            visible: root._files.length === 0
            iconName: "file"
            text: qsTr("No configuration files")
        }
    }
}

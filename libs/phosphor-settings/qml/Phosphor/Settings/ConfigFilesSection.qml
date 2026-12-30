// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design
import org.phosphor.control as PhosphorControl

// PhosphorControl-wired section connecting ModuleHost.configFiles or
// ApplicationController.configFiles to Phosphor.Design.ConfigFilesList.
// Validates that file paths are clean absolute local paths before calling
// Qt.openUrlExternally().
Item {
    id: root

    property PhosphorControl.ModuleHost moduleHost: null
    property PhosphorControl.ApplicationController settingsApp: null
    property var files: moduleHost ? moduleHost.configFiles : (settingsApp ? settingsApp.configFiles : [])
    property string title: qsTr("Files")
    property bool openExternally: true

    signal openFileRequested(string filePath)
    signal invalidFilePathRejected(string filePath)

    // Validates that @p path is a clean absolute local filesystem path with no
    // control characters or parent-directory traversal, and converts it to a
    // properly percent-encoded file:// URL. Returns empty string if invalid.
    function localFileUrl(path: string): string {
        const raw = String(path ?? "");
        if (raw.length <= 1 || !raw.startsWith("/") || raw.startsWith("//") || raw.endsWith("/"))
            return "";
        if (/[\u0000-\u001f\u007f]/.test(raw))
            return "";
        const segments = raw.split("/");
        for (let i = 1; i < segments.length; ++i) {
            if (segments[i].length === 0 || segments[i] === "." || segments[i] === "..")
                return "";
        }
        return "file://" + segments.map(seg => encodeURIComponent(seg)).join("/");
    }

    function openLocalFile(path: string): bool {
        const targetUrl = root.localFileUrl(path);
        if (targetUrl.length === 0) {
            root.invalidFilePathRejected(path);
            return false;
        }
        root.openFileRequested(path);
        if (root.openExternally)
            Qt.openUrlExternally(targetUrl);
        return true;
    }

    width: parent ? parent.width : Metrics.pageWidth
    implicitWidth: filesList.implicitWidth
    implicitHeight: filesList.implicitHeight

    ConfigFilesList {
        id: filesList

        objectName: "configFilesListView"
        width: parent.width
        files: root.files
        title: root.title
        onOpenFileRequested: path => root.openLocalFile(path)
    }
}

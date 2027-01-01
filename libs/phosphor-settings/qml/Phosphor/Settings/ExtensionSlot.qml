// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Phosphor.Design
import org.phosphor.control as PhosphorControl

// A slot on a settings page where other modules contribute ExtensionFrame
// sections in deterministic order. Collapses cleanly when no frame is shown.
ColumnLayout {
    id: root

    required property PhosphorControl.ApplicationController settingsApp
    required property string pageId
    required property string slot
    readonly property int count: sections.count
    readonly property int shownCount: root._shownCount

    property int _shownCount: 0

    function _countShown() {
        let n = 0;
        for (let i = 0; i < frames.count; ++i) {
            const frame = frames.itemAt(i) as ExtensionFrame;
            if (frame !== null && frame.shown)
                ++n;
        }
        root._shownCount = n;
    }

    visible: root.shownCount > 0
    spacing: Metrics.gapSection

    Repeater {
        id: frames

        onItemAdded: root._countShown()
        onItemRemoved: root._countShown()
        model: PhosphorControl.ExtensionSlotModel {
            id: sections

            settingsApp: root.settingsApp
            pageId: root.pageId
            slot: root.slot
        }

        delegate: ExtensionFrame {
            required property var model

            Layout.fillWidth: true
            settingsApp: root.settingsApp
            // An older phosphor-control does not have this role.
            modulePageAction: model.modulePageAction ?? ""
            onShownChanged: root._countShown()
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// One key of a shortcut. `lit` is a key that the app waits for now, for example the label of a
// link that the user selects with the keyboard. `dim` is a key that the user pressed already.
Rectangle {
    property string text
    property bool lit: false
    property bool dim: false

    implicitWidth: Math.max(22, label.implicitWidth + 14)
    implicitHeight: 22
    radius: Metrics.radiusInner
    color: lit ? Theme.accent : Theme.track
    opacity: dim ? Theme.disabled : 1

    Text {
        id: label

        anchors.centerIn: parent
        text: parent.text
        textFormat: Text.PlainText
        color: parent.lit ? Theme.ink : Theme.text
        font.family: Metrics.fontMono
        font.pixelSize: Metrics.textCaption
        font.weight: Metrics.weightBody
    }
}

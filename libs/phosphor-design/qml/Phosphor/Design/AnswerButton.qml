// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A PushButton that gives an answer or starts something, for example in a DialogCard. Return and Enter take it too. A
// key that the user holds gives `taken` one time. A PushButton gives `clicked` for each repeat of Space.
//
//   AnswerButton { text: qsTr("Save"); highlighted: true; onTaken: save() }
PushButton {
    id: control

    signal taken

    onClicked: taken()
    Keys.onPressed: event => {
        const isReturn = event.key === Qt.Key_Return || event.key === Qt.Key_Enter;
        event.accepted = isReturn || (event.isAutoRepeat && event.key === Qt.Key_Space);
        if (isReturn && !event.isAutoRepeat)
            taken();
    }
    Keys.onReleased: event => {
        event.accepted = event.isAutoRepeat && event.key === Qt.Key_Space;
    }
}

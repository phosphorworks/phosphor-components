// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A PushButton that gives an answer or starts something, for example in a DialogCard. Return and Enter take it too.
//
//   AnswerButton { text: qsTr("Save"); highlighted: true; onTaken: save() }
PushButton {
    id: control

    signal taken

    onClicked: taken()
    Keys.onReturnPressed: taken()
    Keys.onEnterPressed: taken()
}

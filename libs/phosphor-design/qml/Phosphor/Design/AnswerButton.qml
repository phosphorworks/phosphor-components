// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A PushButton that gives an answer or starts something, for example in a DialogCard. HeldKeys gives it Return and
// Enter. The two handlers here are for a program that loads the module from its source files, where HeldKeys does not.
//
//   AnswerButton { text: qsTr("Save"); highlighted: true; onTaken: save() }
PushButton {
    id: control

    signal taken

    onClicked: taken()
    Keys.onReturnPressed: taken()
    Keys.onEnterPressed: taken()
}

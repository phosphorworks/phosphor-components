// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Item {
    readonly property bool ready: Theme !== null && Metrics !== null

    Style.Button {
        text: "OK"
    }
}

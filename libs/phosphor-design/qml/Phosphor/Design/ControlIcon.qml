// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls.impl

// The icon of a control that takes the `icon` group of Qt Quick Controls. A name in Icons shows the symbol of this
// module. Each other name comes from the icon theme of the desktop, and `source` is a file.
//
//   ControlIcon { name: control.icon.name; source: control.icon.source; color: control.icon.color }
Item {
    id: root

    property string name
    property url source
    property size sourceSize: Qt.size(Metrics.iconSmall, Metrics.iconSmall)
    property color color: Theme.text
    property bool cache: true

    readonly property bool _symbol: Icons.has(name)

    implicitWidth: _symbol ? symbol.implicitWidth : image.implicitWidth
    implicitHeight: _symbol ? symbol.implicitHeight : image.implicitHeight

    Icon {
        id: symbol

        anchors.centerIn: parent
        visible: root._symbol
        name: root._symbol ? root.name : ""
        size: Math.min(root.sourceSize.width, root.sourceSize.height)
        color: root.color
    }

    IconImage {
        id: image

        anchors.centerIn: parent
        visible: !root._symbol
        name: root._symbol ? "" : root.name
        source: root._symbol ? "" : root.source
        sourceSize: root.sourceSize
        color: root.color
        cache: root.cache
    }
}

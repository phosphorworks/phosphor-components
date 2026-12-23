// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A card of related settings. Put SettingRow items inside. The rows are in a column, and a line
// separates each row from the row above it.
//
// A group has no title. A group that must have a name is a section of the page, with a heading
// above the card.
//
// The sliders of a group have one width for their values, so the tracks of rows of one kind have the
// same two ends.
// Each slider adds itself to `sliders`, and `readoutWidth` is the width of the widest value.
// A slider that is hidden counts too, so the tracks do not move when an ExpandRow opens.
Rectangle {
    default property alias rows: column.data

    property list<Item> sliders: []
    readonly property real readoutWidth: sliders.reduce((widest, slider) => Math.max(widest, slider.implicitReadoutWidth), 0)

    implicitWidth: Metrics.pageWidth
    implicitHeight: column.height
    radius: Metrics.radiusCard
    color: Theme.card

    Column {
        id: column

        x: Metrics.padCard
        width: parent.width - 2 * Metrics.padCard
    }
}

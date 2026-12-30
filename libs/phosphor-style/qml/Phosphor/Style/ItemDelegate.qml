// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

// A row in a list. The current row has a tint and not a fill. A fill is for small controls.
T.ItemDelegate {
    id: control

    Keys.forwardTo: HeldKeys

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
    opacity: Theme.disabledOpacity(control)
    padding: 0
    horizontalPadding: Metrics.space10
    spacing: 11

    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightBody

    icon.width: Metrics.iconSmall
    icon.height: Metrics.iconSmall
    icon.color: highlighted ? Theme.accent : Theme.muted

    contentItem: Item {
        // IconLabel reads markup and drops each "&" as a mnemonic. The text of a row is often user
        // data, such as a folder name, so a Text with plain text shows it as it is.
        // From the implicit sizes, because the width of the label follows the width of this item.
        // Not from `visible`: that is false while the control hides, so a hidden control would have a wrong size.
        readonly property bool _hasGlyph: control.display !== T.AbstractButton.TextOnly && (control.icon.name !== "" || control.icon.source.toString() !== "")
        readonly property bool _hasLabel: control.display !== T.AbstractButton.IconOnly && control.text !== ""
        readonly property real _glyphWidth: _hasGlyph ? glyph.implicitWidth : 0
        readonly property real _glyphHeight: _hasGlyph ? glyph.implicitHeight : 0
        readonly property real _labelWidth: _hasLabel ? label.implicitWidth : 0
        readonly property real _labelHeight: _hasLabel ? label.implicitHeight : 0

        implicitWidth: layout.columns === 2 ? _glyphWidth + layout.spacing + _labelWidth : Math.max(_glyphWidth, _labelWidth)
        implicitHeight: layout.columns === 2 ? Math.max(_glyphHeight, _labelHeight) : _glyphHeight + layout.spacing + _labelHeight

        Grid {
            id: layout

            anchors.verticalCenter: parent.verticalCenter
            x: control.display === T.AbstractButton.IconOnly || control.display === T.AbstractButton.TextUnderIcon ? (parent.width - width) / 2 : control.mirrored ? parent.width - width : 0
            columns: control.display === T.AbstractButton.TextUnderIcon ? 1 : 2
            spacing: layout.parent._hasGlyph && layout.parent._hasLabel ? control.spacing : 0
            horizontalItemAlignment: Grid.AlignHCenter
            verticalItemAlignment: Grid.AlignVCenter
            layoutDirection: control.mirrored ? Qt.RightToLeft : Qt.LeftToRight

            ControlIcon {
                id: glyph

                visible: layout.parent._hasGlyph
                name: control.icon.name
                source: control.icon.source
                sourceSize: Qt.size(control.icon.width, control.icon.height)
                color: control.icon.color
                cache: control.icon.cache
            }

            Text {
                id: label

                visible: layout.parent._hasLabel
                width: Math.min(implicitWidth, layout.parent.width - (layout.columns === 2 && layout.parent._hasGlyph ? glyph.width + layout.spacing : 0))
                text: control.text
                textFormat: Text.PlainText
                font: control.font
                color: control.highlighted || (control.enabled && control.hovered) ? Theme.text : Theme.muted
                elide: Text.ElideRight
            }
        }
    }

    background: Rectangle {
        implicitWidth: 100
        implicitHeight: 36
        radius: Metrics.radiusControl
        color: control.highlighted ? Theme.selected : control.enabled && control.hovered ? Theme.hover : "transparent"

        Behavior on color {
            Tint {}
        }

        FocusRing {
            target: control
            around: parent.radius
        }
    }
}

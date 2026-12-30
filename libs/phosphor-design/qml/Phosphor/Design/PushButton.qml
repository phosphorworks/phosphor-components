// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A button with a name. It is the `Button` of Phosphor.Style. This module does not import
// QtQuick.Controls, so a component of this module uses it where it needs a button with text.
//
// `highlighted` gives the accent button: the one action that a surface requests. `flat` gives the
// button with no ground, for the action that cancels. A button becomes smaller while the pointer
// presses it, and the snap spring returns it. In the compact density the ground is lower than the
// minimum press size. The insets keep the area that takes a press at that size.
//
//   PushButton { text: qsTr("Save"); highlighted: true; onClicked: save() }
T.Button {
    id: control

    Keys.forwardTo: HeldKeys

    readonly property color _ink: highlighted ? Theme.ink : flat && !(enabled && hovered) ? Theme.muted : Theme.text
    readonly property real _inset: Math.max(0, (Metrics.targetMin - Metrics.controlHeight) / 2)

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: 0
    horizontalPadding: Metrics.padControl
    topInset: _inset
    bottomInset: _inset
    spacing: Metrics.space8
    scale: down ? Metrics.pressScale : 1
    opacity: Theme.disabledOpacity(control)

    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightStrong

    icon.width: Metrics.iconSmall
    icon.height: Metrics.iconSmall
    icon.color: _ink

    Accessible.role: Accessible.Button
    Accessible.name: text

    Behavior on scale {
        SnapSpring {
            epsilon: 0.002
        }
    }

    contentItem: Item {
        // IconLabel reads markup in the text. This label escapes the markup and, as IconLabel does,
        // underlines the mnemonic that "&" marks and shows "&&" as "&". StyledText folds white space,
        // so a line break becomes "<br>" and each other white space "&nbsp;".
        // From the implicit sizes, because the width of the label follows the width of this item.
        // Not from `visible`: that is false while the button hides, so a hidden button would have a wrong size.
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

            anchors.centerIn: parent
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
                text: {
                    let marked = false;
                    const escape = c => c === "<" ? "&lt;" : c === ">" ? "&gt;" : c === "&" ? "&amp;" : c === "\n" || c === "\u2028" || c === "\u2029" ? "<br>" : c === "\r" ? "" : /\s/.test(c) ? "&nbsp;" : c;
                    return control.text.replace(/&([\s\S])?|[<>]|\s/g, (match, next) => {
                        if (match[0] !== "&")
                            return escape(match);
                        if (next === undefined || next === "&")
                            return "&amp;";
                        if (marked)
                            return escape(next);
                        marked = true;
                        return "<u>" + escape(next) + "</u>";
                    });
                }
                textFormat: Text.StyledText
                font: control.font
                color: control._ink
                elide: Text.ElideRight
            }
        }
    }

    background: Rectangle {
        implicitWidth: 30
        implicitHeight: Metrics.controlHeight
        radius: Metrics.radiusControl - 1
        color: control.highlighted ? Theme.accent : control.flat ? (control.enabled && control.hovered ? Theme.hover : "transparent") : control.enabled && control.hovered ? Theme.track : Theme.field

        Behavior on color {
            Tint {}
        }

        // The accent has no lighter step.
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.highlighted && control.enabled && control.hovered ? Theme.hover : "transparent"

            Behavior on color {
                Tint {}
            }
        }

        FocusRing {
            target: control
            around: parent.radius
        }
    }
}

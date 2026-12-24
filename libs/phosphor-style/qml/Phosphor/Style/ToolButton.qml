// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

T.ToolButton {
    id: control

    readonly property color _ink: checked ? Theme.accent : (enabled && hovered) || down ? Theme.text : Theme.muted

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Metrics.space6
    spacing: Metrics.space6
    scale: down ? Metrics.pressScaleSmall : 1
    opacity: Theme.disabledOpacity(control)

    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightStrong

    icon.width: Metrics.iconSmall
    icon.height: Metrics.iconSmall
    icon.color: _ink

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
        readonly property real _glyphWidth: glyph.visible ? glyph.implicitWidth : 0
        readonly property real _glyphHeight: glyph.visible ? glyph.implicitHeight : 0
        readonly property real _labelWidth: label.visible ? label.implicitWidth : 0
        readonly property real _labelHeight: label.visible ? label.implicitHeight : 0

        implicitWidth: layout.columns === 2 ? _glyphWidth + layout.spacing + _labelWidth : Math.max(_glyphWidth, _labelWidth)
        implicitHeight: layout.columns === 2 ? Math.max(_glyphHeight, _labelHeight) : _glyphHeight + layout.spacing + _labelHeight

        Grid {
            id: layout

            anchors.centerIn: parent
            columns: control.display === T.AbstractButton.TextUnderIcon ? 1 : 2
            spacing: glyph.visible && label.visible ? control.spacing : 0
            horizontalItemAlignment: Grid.AlignHCenter
            verticalItemAlignment: Grid.AlignVCenter
            layoutDirection: control.mirrored ? Qt.RightToLeft : Qt.LeftToRight

            ControlIcon {
                id: glyph

                visible: control.display !== T.AbstractButton.TextOnly && (control.icon.name !== "" || control.icon.source.toString() !== "")
                name: control.icon.name
                source: control.icon.source
                sourceSize: Qt.size(control.icon.width, control.icon.height)
                color: control.icon.color
                cache: control.icon.cache
            }

            Text {
                id: label

                visible: control.display !== T.AbstractButton.IconOnly && text !== ""
                width: Math.min(implicitWidth, layout.parent.width - (layout.columns === 2 && glyph.visible ? glyph.width + layout.spacing : 0))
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
        implicitWidth: 28
        implicitHeight: 28
        radius: Metrics.radiusControl - 2
        color: control.enabled && control.hovered ? Theme.hover : "transparent"

        Behavior on color {
            Tint {}
        }

        FocusRing {
            target: control
            around: parent.radius
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// One entry of a menu. It is the `MenuItem` of Phosphor.Style. A checked item shows a check at its end. A submenu shows a chevron.
//
// `iconName` is an icon of the set (Icons), at the start of the item. `keys` is the shortcut of the
// action, one entry for each key, as keycaps at the end of the item. With `iconSpace`, an item
// without an icon keeps the space of the icon. Its text then starts where the text of an item
// with an icon starts. `danger` is an action that the user cannot undo. ContextMenu has the same
// plate and the same keycaps.
//
//   MenuEntry { text: qsTr("Copy"); iconName: "copy"; keys: ["Ctrl", "Shift", "C"] }
T.MenuItem {
    id: control

    Keys.forwardTo: HeldKeys

    // The plate below the current entry.
    component Plate: Rectangle {
        property bool current: false
        property bool danger: false

        radius: Metrics.radiusControl
        color: current ? (danger ? Theme.tint(Theme.danger, Theme.selectedAlpha) : Theme.selected) : "transparent"

        Behavior on color {
            enabled: !Motion.reduced

            Tint {}
        }
    }

    // The shortcut of an entry.
    component KeyRow: Row {
        id: keycaps

        property var keys: []

        spacing: Metrics.space4

        Repeater {
            model: keycaps.keys

            Keycap {
                required property string modelData

                text: modelData
            }
        }
    }

    property bool danger: false
    property string iconName
    property list<string> keys
    property bool iconSpace: iconName !== ""

    // The space at the end: the check or the chevron, or the padding only.
    readonly property real _end: checkable || subMenu !== null ? Metrics.space10 + Metrics.iconSmall + Metrics.space8 : Metrics.space10
    readonly property color _textColor: danger ? Theme.danger : checked ? Theme.accent : Theme.text
    readonly property color _iconColor: danger ? Theme.danger : checked ? Theme.accent : Theme.muted
    readonly property real _startPadding: Metrics.space10 + (iconSpace ? Metrics.iconSmall + Metrics.iconGap : 0)
    readonly property real _endPadding: _end + (keys.length > 0 ? keyRow.implicitWidth + Metrics.space16 + Metrics.space4 : 0)

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
    opacity: Theme.disabledOpacity(control)
    padding: 0
    // In a right-to-left language, the start is at the right.
    leftPadding: mirrored ? _endPadding : _startPadding
    rightPadding: mirrored ? _startPadding : _endPadding
    spacing: Metrics.space10

    Accessible.description: keys.join("+")

    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightBody

    icon.width: Metrics.iconSmall
    icon.height: Metrics.iconSmall
    icon.color: _iconColor

    contentItem: Item {
        // IconLabel reads markup in the text. This label escapes the markup and, as IconLabel does,
        // underlines the mnemonic that "&" marks and shows "&&" as "&". StyledText folds white space,
        // so a line break becomes "<br>" and each other white space "&nbsp;".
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
            x: control.mirrored ? parent.width - width : 0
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
                color: control._textColor
                elide: Text.ElideRight
            }
        }
    }

    Icon {
        x: control.mirrored ? control.width - width - Metrics.space10 : Metrics.space10
        y: (control.height - height) / 2
        visible: control.iconName !== ""
        name: control.iconName
        size: Metrics.iconSmall
        color: control._iconColor
    }

    KeyRow {
        id: keyRow

        x: control.mirrored ? control._end : control.width - control._end - width
        y: (control.height - height) / 2
        keys: control.keys
    }

    indicator: Icon {
        x: control.mirrored ? Metrics.space10 : control.width - width - Metrics.space10
        y: (control.height - height) / 2
        name: "check"
        size: Metrics.iconSmall
        color: Theme.accent
        visible: control.checkable
        opacity: control.checked ? 1 : 0
        scale: control.checked ? 1 : 0.4

        Behavior on opacity {
            Fade {}
        }
        Behavior on scale {
            FlowSpring {
                epsilon: 0.002
            }
        }
    }

    arrow: Icon {
        x: control.mirrored ? Metrics.space10 : control.width - width - Metrics.space10
        y: (control.height - height) / 2
        name: "chevronRight"
        size: Metrics.iconSmall
        color: Theme.muted
        visible: control.subMenu !== null
    }

    background: Plate {
        implicitWidth: 168
        implicitHeight: Metrics.controlHeight + Metrics.space6
        current: control.enabled && (control.highlighted || control.down)
        danger: control.danger
    }
}

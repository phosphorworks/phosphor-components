// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A short list that opens below a control, for example the completions of a field. It also
// shows the folders in a part of a path, or the parts of a path that a bar does not show. With
// `message`, it shows the cause of an error in place of the list.
//
// `model` is a list of names, or of { text, icon, checked }. `current` is the item that the keys
// are on, or -1. The pointer shows the hover plate and does not change it. `checked` shows the
// check, for example on the folder that the path has now. The popup does not take the keys when
// `keys` is false, so the field below the list keeps them. The list shows at most `rows` items, and
// it scrolls to show the rest.
//
//   ListPopup {
//       y: parent.height + Metrics.space4
//       model: ["src", "docs"]
//       visible: field.text.length > 0
//       onPicked: index => field.text += model[index]
//   }
T.Popup {
    id: root

    property var model: []
    property int current: -1
    property string message
    property bool keys: true
    property int rows: 8

    signal picked(int index)

    // The space at the end of a row, for the check.
    readonly property int _end: Metrics.space10 + Metrics.iconSmall + Metrics.space8
    readonly property real _row: Metrics.controlHeight + Metrics.space6
    // The narrowest list, and the widest message before it wraps.
    readonly property real _min: 200
    readonly property real _max: 420
    // The widest row, from all of the items and not only the rows that show.
    readonly property real _widest: {
        const icon = _items.some(entry => (entry.icon ?? "") !== "");
        return Metrics.padRow + (icon ? Metrics.iconSmall + Metrics.iconGap : 0) + Math.ceil(allTexts.implicitWidth) + _end;
    }

    // Each text on a line of its own, so the width is that of the widest one. A Text can need more than the
    // advance width of its font, because the last letter can go past it. A space at the end of a line has no width,
    // and the name of a folder can end with one, so these spaces are no-break spaces.
    Text {
        id: allTexts

        visible: false
        text: root._items.map(entry => (entry.text ?? "").replace(/ +$/, spaces => "\u00a0".repeat(spaces.length))).join("\n")
        textFormat: Text.PlainText
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textBody
        font.weight: Metrics.weightBody
        // It can show the name of a folder. The ligatures of the font show "--" as one dash.
        font.features: {
            "liga": 0
        }
    }
    readonly property var _items: model.map(entry => typeof entry === "string" ? {
            "text": entry
        } : entry)

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: message !== "" ? 0 : Metrics.space6
    margins: 0
    focus: keys
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent

    contentItem: Item {
        focus: true
        implicitWidth: root.message !== "" ? cause.implicitWidth : Math.max(root._min, Math.min(root._widest, root._max))
        implicitHeight: root.message !== "" ? cause.implicitHeight : list.height

        Keys.onDownPressed: root.current = Math.min(root.current + 1, root._items.length - 1)
        Keys.onUpPressed: root.current = Math.max(root.current - 1, 0)
        Keys.onReturnPressed: event => {
            if (!event.isAutoRepeat && root.current >= 0)
                root.picked(root.current);
        }
        Keys.onEnterPressed: event => {
            if (!event.isAutoRepeat && root.current >= 0)
                root.picked(root.current);
        }

        // The cause of an error.
        Row {
            id: cause

            objectName: "message"
            visible: root.message !== ""
            leftPadding: Metrics.space12
            rightPadding: Metrics.space12
            topPadding: Metrics.space8
            bottomPadding: Metrics.space8
            spacing: Metrics.space8

            Accessible.role: Accessible.AlertMessage
            Accessible.name: root.message

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: "error"
                size: Metrics.iconSmall
                color: Theme.danger
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, root._max)
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: root.message
                color: Theme.danger
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textLabel
                font.weight: Metrics.weightBody
            }
        }

        ListView {
            id: list

            width: parent.width
            height: Math.min(count, root.rows) * root._row
            visible: root.message === ""
            clip: true
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            currentIndex: root.current
            highlightFollowsCurrentItem: false
            model: root.message === "" ? root._items : []
            onCurrentIndexChanged: if (currentIndex >= 0)
                positionViewAtIndex(currentIndex, ListView.Contain)

            Accessible.role: Accessible.List

            delegate: T.AbstractButton {
                id: entry

                required property int index
                required property var modelData
                readonly property bool isCurrent: index === root.current

                width: list.width
                implicitWidth: label.implicitWidth + label.x + root._end
                implicitHeight: root._row
                hoverEnabled: true
                // The keys of the popup move `current`, so a row takes no focus of its own.
                focusPolicy: Qt.NoFocus
                text: modelData.text ?? ""
                onClicked: root.picked(index)

                Accessible.role: Accessible.ListItem
                Accessible.name: text
                Accessible.selected: isCurrent
                Accessible.checked: modelData.checked === true

                background: Rectangle {
                    radius: Metrics.radiusControl
                    color: entry.isCurrent ? Theme.selected : entry.enabled && entry.hovered ? Theme.hover : "transparent"

                    Behavior on color {
                        Tint {}
                    }
                }

                contentItem: Item {
                    Icon {
                        id: glyph

                        x: Metrics.padRow
                        anchors.verticalCenter: parent.verticalCenter
                        visible: (entry.modelData.icon ?? "") !== ""
                        name: entry.modelData.icon ?? ""
                        size: Metrics.iconSmall
                        color: entry.modelData.checked === true ? Theme.accent : Theme.muted
                    }

                    Text {
                        id: label

                        x: glyph.visible ? glyph.x + glyph.width + Metrics.iconGap : Metrics.padRow
                        width: parent.width - x - root._end
                        anchors.verticalCenter: parent.verticalCenter
                        text: entry.text
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: entry.modelData.checked === true ? Theme.accent : Theme.text
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textBody
                        font.weight: Metrics.weightBody
                        // It can show the name of a folder. The ligatures of the font show "--" as one dash.
                        font.features: {
                            "liga": 0
                        }
                    }

                    Icon {
                        x: parent.width - width - Metrics.space10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: entry.modelData.checked === true
                        name: "check"
                        size: Metrics.iconSmall
                        color: Theme.accent
                    }
                }
            }
        }
    }

    background: Rectangle {
        radius: Metrics.radiusCard
        // The danger color of a message needs the card ground for its contrast.
        color: root.message !== "" ? Theme.card : Theme.surface
        border.width: Metrics.lineWidth
        border.color: Theme.line
    }

    enter: Transition {
        Fade {
            property: "opacity"
            from: 0
            to: 1
            duration: Motion.fadeFast
        }
    }
}

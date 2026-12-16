// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A field and the items that match it. Examples are the launcher of the shell, the list of commands
// of an app and a list from which a script lets the user select. The user types, moves with the
// arrow keys and takes the current item with Enter.
//
// `model` is the list of items that match, in the order of their rank. The owner filters it when
// `query` changes. An item is { text, icon, detail, keys, group, tone }. `detail` is a second name
// at the right, for example the group of a command. `keys` is the shortcut, one entry for each key.
// `tone` colors the text: "muted", "accent", "success", "warning" or "danger". Another value, or
// none, keeps the color of the text.
//
// `group` puts the items in groups while the field is empty, for a user who opens the list with
// the mouse and reads it. Give the items of a group one after the other. A heading with the
// name of the group is above the first item of each group. While the user types, the list is in the
// order of the rank and has no headings.
//
// The palette has no title, no count and no line of key hints. The list becomes shorter while the
// user types. A search with no result is an icon. With no text and no item, the palette is the
// field only.
//
//   Palette {
//       model: commands.matches(query)
//       onActivated: index => commands.run(model[index])
//   }
Item {
    id: root

    property var model: []
    property alias query: field.text
    property alias placeholderText: field.placeholderText
    property int current: 0
    // The most rows that show. The list scrolls when it has more.
    property int rows: 8

    signal activated(int index)
    signal dismissed

    function takeFocus() {
        field.forceActiveFocus();
    }

    implicitWidth: 520
    readonly property bool _nothing: model.length === 0 && query.trim() !== ""
    readonly property bool _grouped: query.trim() === "" && model.some(item => (item.group ?? "") !== "")
    readonly property int _headings: _grouped ? model.filter((item, index) => _heading(index) !== "").length : 0
    readonly property real _listHeight: Math.min(model.length * Metrics.listRowHeight + _headings * Metrics.navRowHeight, rows * Metrics.listRowHeight)

    // The name of the group that starts at `index`, or no text.
    function _heading(index: int): string {
        if (!_grouped)
            return "";
        const group = model[index].group ?? "";
        return index === 0 || (model[index - 1].group ?? "") !== group ? group : "";
    }

    implicitHeight: field.height + (model.length > 0 ? Metrics.gap + _listHeight : _nothing ? Metrics.gap + Metrics.rowHeight : 0)

    onModelChanged: current = Math.max(0, Math.min(current, model.length - 1))

    SearchField {
        id: field

        width: parent.width
        onTextEdited: root.current = 0
        Keys.onDownPressed: root.current = Math.min(root.current + 1, root.model.length - 1)
        Keys.onUpPressed: root.current = Math.max(root.current - 1, 0)
        Keys.onReturnPressed: if (root.model.length > 0)
            root.activated(root.current)
        Keys.onEnterPressed: if (root.model.length > 0)
            root.activated(root.current)
        Keys.onEscapePressed: root.dismissed()
    }

    ListView {
        id: list

        y: field.height + Metrics.gap
        width: parent.width
        // A palette that its owner makes lower than its implicit height shows fewer rows, so the list never
        // draws under what the owner puts below it.
        height: Math.max(0, Math.min(root._listHeight, root.height - y))
        clip: true
        // Only the rows in view exist, so a row below the list draws nothing.
        cacheBuffer: 0
        boundsBehavior: Flickable.StopAtBounds
        model: root.model
        currentIndex: root.current
        highlightFollowsCurrentItem: false

        delegate: Column {
            id: entry

            required property int index
            required property var modelData
            readonly property string heading: root._heading(index)

            width: list.width

            // The name of the group that starts here.
            Text {
                objectName: "heading"
                width: parent.width
                height: Metrics.navRowHeight
                visible: entry.heading !== ""
                leftPadding: Metrics.padRow
                verticalAlignment: Text.AlignBottom
                bottomPadding: Metrics.space4
                textFormat: Text.PlainText
                text: entry.heading
                elide: Text.ElideRight
                color: Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textCaption
                font.weight: Metrics.weightStrong

                Accessible.role: Accessible.Heading
                Accessible.name: text
            }

            T.AbstractButton {
                id: item

                readonly property int index: entry.index
                readonly property var modelData: entry.modelData
                readonly property bool isCurrent: index === root.current

                width: list.width
                height: Metrics.listRowHeight
                hoverEnabled: true
                onClicked: root.activated(index)
                // The pointer selects the row that it moves over.
                onHoveredChanged: if (hovered)
                    root.current = index

                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.text ?? ""
                Accessible.selected: isCurrent

                background: Rectangle {
                    radius: Metrics.radiusControl
                    color: item.isCurrent ? Theme.selected : "transparent"
                }

                contentItem: Item {
                    Icon {
                        id: glyph

                        x: Metrics.padRow
                        anchors.verticalCenter: parent.verticalCenter
                        visible: (item.modelData.icon ?? "") !== ""
                        name: item.modelData.icon ?? ""
                        size: Metrics.iconSize
                        color: item.isCurrent ? Theme.accent : Theme.muted
                    }

                    Text {
                        objectName: "itemText"
                        anchors.left: glyph.visible ? glyph.right : parent.left
                        anchors.leftMargin: glyph.visible ? Metrics.iconGap : Metrics.padRow
                        anchors.right: trail.left
                        anchors.rightMargin: Metrics.space12
                        anchors.verticalCenter: parent.verticalCenter
                        text: item.modelData.text ?? ""
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: {
                            const tone = item.modelData.tone ?? "";
                            return tone === "muted" ? Theme.muted : tone === "accent" ? Theme.accent : tone === "success" ? Theme.success : tone === "warning" ? Theme.warning : tone === "danger" ? Theme.danger : Theme.text;
                        }
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textRow
                        font.weight: Metrics.weightStrong
                    }

                    Row {
                        id: trail

                        anchors.right: parent.right
                        anchors.rightMargin: Metrics.padRow
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: Metrics.space8

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: text !== ""
                            text: item.modelData.detail ?? ""
                            textFormat: Text.PlainText
                            color: Theme.muted
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textLabel
                            font.weight: Metrics.weightBody
                        }

                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: Metrics.space4

                            Repeater {
                                model: item.modelData.keys ?? []

                                Keycap {
                                    required property string modelData

                                    text: modelData
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Icon {
        y: field.height + Metrics.gap + (Metrics.rowHeight - height) / 2
        anchors.horizontalCenter: parent.horizontalCenter
        visible: root._nothing
        name: "search"
        size: Metrics.iconLarge
        color: Theme.muted
        opacity: 0.5
    }
}

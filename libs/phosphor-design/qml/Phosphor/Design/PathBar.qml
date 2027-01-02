// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// The path of a folder, from its place to the folder, in a panel of a file manager or in a file
// picker. The place is the icon at the start, and it asks for the list of places
// (`placesRequested`).
//
// Each part of the path is a button that goes to that folder (`picked`). The last part is the
// folder of the panel. The arrow before a part opens the list of the folders in the part before
// it, with a check on the folder of the path. The bar asks the owner for that list
// (`foldersRequested`) and shows `folders`. `foldersOf` is the part whose folders show: -1 is the
// place, and -2 is no list. A path can have more parts than `limit`. Then the button with
// three dots holds the parts between the first part and the last parts, and its list shows them.
// A `limit` below 2 counts as 2. When the parts do not fit in the bar, more parts go
// into that button, down to the first part and the last part.
//
// The bar has two forms. The parts are buttons, or the bar is a field with the path as text.
// `editing` shows the field. A press on the empty part of the bar sets it. The owner sets it for
// Ctrl+L, or for a slash or a tilde that the user types in the panel. All of the text is then
// selected. Return gives `accepted` with the text, and Escape shows the parts again. With
// `alwaysText`, a setting of the user, the bar is always the field.
//
// `text` is the path as text. The field completes it as InputField does: `completions`,
// `completionIndex` and `completionPicked`. `errorText` is the cause of a path that the app
// cannot open: the field keeps the text and shows the cause.
//
// `chip` names how the app reaches a server. A part of the path is { text, icon } for a part with
// an icon, for example an archive. Files that the user drags over a part give it a tint and an
// edge. `dropIndex` is that part, and `dropText` tells what a drop does. A part takes a drag with
// the key "text/uri-list". The bar gives `dropEntered` and `dropped`. A press with the right button
// gives `menuRequested`.
//
// The bar also changes `editing`, `foldersOf`, `foldOpen` and `dropIndex` itself, for example
// when the user closes a list. Set them as values, not as bindings, because a change in the bar
// removes a binding.
//
//   PathBar {
//       parts: ["sam", "Projects"]
//       text: "/home/sam/Projects"
//       onPicked: index => panel.go(index)
//       onAccepted: path => panel.open(path)
//   }
Item {
    id: root

    property var parts: []
    property string placeIcon: "home"
    property string placeName: qsTr("Places")
    property string text
    property string chip
    property bool editing: false
    property bool alwaysText: false
    property int limit: 4
    property int foldersOf: -2
    property var folders: []
    property bool foldOpen: false
    property var completions: []
    property alias completionIndex: field.completionIndex
    property string errorText
    property int dropIndex: -1
    property string dropText

    signal placesRequested
    signal picked(int index)
    signal foldersRequested(int index)
    signal folderPicked(int index, string name)
    signal accepted(string text)
    signal canceled
    signal textEdited(string text)
    signal completionPicked(int index)
    signal dropEntered(int index, var drag)
    signal dropped(int index, var drop)
    signal menuRequested(point position)

    readonly property Item placeItem: place
    // The widest name of a part.
    readonly property real _longest: 240
    readonly property bool _field: editing || alwaysText
    readonly property var _parts: parts.map((entry, index) => Object.assign({
            "index": index
        }, typeof entry === "string" ? {
            "text": entry
        } : entry))
    // The number of parts that fit in the width. A narrow bar lowers it.
    property int _fit: limit
    readonly property int _limit: Math.max(2, Math.min(limit, _fit))
    // The width for the parts. The rest keeps an empty part that the pointer can press.
    readonly property real _room: width - Metrics.targetMin
    readonly property bool _folded: _parts.length > _limit
    // The first part and the last parts stay. The parts between them are in the list of the dots.
    readonly property var _shown: _folded ? [_parts[0]].concat(_parts.slice(_parts.length - (_limit - 1))) : _parts
    readonly property var _hidden: _folded ? _parts.slice(1, _parts.length - (_limit - 1)) : []

    function _name(index: int): string {
        return index < 0 ? placeName : (_parts[index] ?? ({})).text ?? "";
    }

    function _openFolders(index: int) {
        if (foldersOf === index) {
            foldersOf = -2;
            return;
        }
        foldersOf = index;
        foldersRequested(index);
    }

    implicitWidth: 480
    // The parts and the field keep the minimum press size in the compact density.
    implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight)

    Accessible.role: Accessible.ToolBar
    Accessible.name: qsTr("Path")

    // A bar that starts with the field has all of the path selected too. A field with completions
    // or an error has text that the user typed, so it keeps the cursor.
    Component.onCompleted: {
        if (editing && completions.length === 0 && errorText === "")
            field.selectAll();
    }
    // Starts again from `limit` and folds one part more while the parts do not fit.
    function _refit() {
        _fit = limit;
        _fold();
    }

    function _fold() {
        // The Row measures its parts in its polish. Measure them now, after the last fold.
        steps.forceLayout();
        if (steps.implicitWidth > _room && _limit > 2) {
            _fit = _limit - 1;
            Qt.callLater(_fold);
        }
    }

    onWidthChanged: Qt.callLater(_refit)
    onLimitChanged: Qt.callLater(_refit)
    onPartsChanged: Qt.callLater(_refit)
    onEditingChanged: {
        field.text = Qt.binding(() => root.text);
        if (editing) {
            field.forceActiveFocus();
            field.selectAll();
        }
    }

    // The right button opens the menu of the bar. The buttons of the bar take only the left button.
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => root.menuRequested(point.position)
    }

    // A press on the empty part of the bar, after the parts, opens the field.
    Item {
        objectName: "empty"
        x: steps.width
        width: Math.max(0, parent.width - x)
        height: parent.height
        visible: !root._field

        TapHandler {
            onTapped: root.editing = true
        }
    }

    // The arrow before a part: the list of the folders in the part before it.
    component Arrow: IconButton {
        id: arrow

        // The part whose folders the list has: -1 for the place.
        property int owner: -1
        readonly property bool open: root.foldersOf === owner

        implicitWidth: Metrics.targetMin
        iconName: open ? "chevronDown" : "chevronRight"
        text: qsTr("Folders in %1").arg(root._name(owner))
        color: open ? Theme.accent : (enabled && hovered) || down ? Theme.text : Theme.muted
        onClicked: root._openFolders(owner)

        ListPopup {
            y: arrow.height + Metrics.space6
            visible: arrow.open
            model: root.folders.map(name => ({
                        "text": name,
                        "icon": "folder",
                        "checked": name === root._name(arrow.owner + 1)
                    }))
            onPicked: index => {
                root.foldersOf = -2;
                root.folderPicked(arrow.owner, root.folders[index]);
            }
            onClosed: if (arrow.open)
                root.foldersOf = -2
        }
    }

    // One part of the path.
    component Step: T.AbstractButton {
        id: step

        Keys.forwardTo: HeldKeys

        property int part: 0
        property string iconName
        readonly property bool last: part === root._parts.length - 1
        readonly property bool lit: root.dropIndex === part

        implicitWidth: Math.max(Metrics.targetMin, label.width + (glyph.visible ? glyph.width + Metrics.space4 : 0) + 2 * Metrics.space6)
        implicitHeight: Metrics.targetMin
        hoverEnabled: true
        scale: down ? Metrics.pressScaleSmall : 1
        onClicked: root.picked(part)

        Accessible.role: Accessible.Button
        Accessible.name: text

        Behavior on scale {
            SnapSpring {
                epsilon: 0.002
            }
        }

        DropArea {
            anchors.fill: parent
            keys: ["text/uri-list"]
            onEntered: drag => {
                root.dropIndex = step.part;
                root.dropEntered(step.part, drag);
            }
            onExited: if (root.dropIndex === step.part)
                root.dropIndex = -1
            onDropped: drop => {
                root.dropIndex = -1;
                root.dropped(step.part, drop);
            }
        }

        background: Rectangle {
            radius: Metrics.radiusInner
            color: step.lit ? Theme.selected : step.enabled && step.hovered ? Theme.hover : "transparent"
            border.width: step.lit ? Metrics.lineWidth : 0
            // A drop target has the color of a second selection, because the focus color shows only
            // focus.
            border.color: Theme.target

            Behavior on color {
                Tint {}
            }

            FocusRing {
                target: step
                around: parent.radius
            }
        }

        contentItem: Item {
            Icon {
                id: glyph

                x: Metrics.space6
                anchors.verticalCenter: parent.verticalCenter
                visible: step.iconName !== ""
                name: step.iconName
                size: Metrics.iconSmall
                color: step.last ? Theme.text : Theme.muted
            }

            Text {
                id: label

                x: Metrics.space6 + (glyph.visible ? glyph.width + Metrics.space4 : 0)
                // A long name is cut in the middle, so the bar keeps room for the other parts.
                width: Math.min(implicitWidth, root._longest)
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
                text: step.text
                color: step.last ? Theme.text : Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: step.last ? Metrics.weightStrong : Metrics.weightBody
                // It can show the name of a folder. The ligatures of the font show "--" as one dash.
                font.features: {
                    "liga": 0
                }
            }
        }
    }

    Row {
        id: steps

        objectName: "steps"
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, root._room)
        // Only the first part and the last part are left, and they do not fit: they stay inside
        // the bar.
        clip: implicitWidth > root._room
        onImplicitWidthChanged: if (implicitWidth > root._room)
            Qt.callLater(root._fold)

        IconButton {
            id: place

            objectName: "place"
            anchors.verticalCenter: parent.verticalCenter
            iconName: root.placeIcon
            text: root.placeName
            color: Theme.text
            onClicked: root.placesRequested()
        }

        Chip {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.chip !== "" && !root._field
            text: root.chip
        }

        Repeater {
            model: root._field ? [] : root._shown

            Row {
                id: part

                required property int index
                required property var modelData

                anchors.verticalCenter: parent.verticalCenter

                // In a long path, the first part has its arrow and then the button with three
                // dots. That button has the parts that the bar does not show.
                Loader {
                    anchors.verticalCenter: parent.verticalCenter
                    active: root._folded && part.index === 1
                    visible: active

                    sourceComponent: Row {
                        Arrow {
                            anchors.verticalCenter: parent.verticalCenter
                            owner: 0
                        }

                        IconButton {
                            id: dots

                            objectName: "fold"
                            anchors.verticalCenter: parent.verticalCenter
                            iconName: "more"
                            text: qsTr("Hidden folders")
                            color: root.foldOpen ? Theme.accent : (enabled && hovered) || down ? Theme.text : Theme.muted
                            onClicked: root.foldOpen = !root.foldOpen

                            // The parts that the bar does not show, from the place down.
                            ListPopup {
                                y: dots.height + Metrics.space6
                                visible: root.foldOpen
                                model: root._hidden.map(entry => ({
                                            "text": entry.text,
                                            "icon": "folder"
                                        }))
                                onPicked: index => {
                                    root.foldOpen = false;
                                    root.picked(root._hidden[index].index);
                                }
                                onClosed: root.foldOpen = false
                            }
                        }
                    }
                }

                Arrow {
                    anchors.verticalCenter: parent.verticalCenter
                    owner: part.modelData.index - 1
                }

                Step {
                    anchors.verticalCenter: parent.verticalCenter
                    part: part.modelData.index
                    text: part.modelData.text
                    iconName: part.modelData.icon ?? ""
                }
            }
        }
    }

    // What a drop on the lit part does.
    Chip {
        x: steps.x + steps.width + Metrics.space8
        anchors.verticalCenter: parent.verticalCenter
        visible: root.dropIndex >= 0 && root.dropText !== "" && !root._field
        tone: "accent"
        text: root.dropText
    }

    // The path as text.
    InputField {
        id: field

        objectName: "field"
        anchors.left: steps.right
        anchors.leftMargin: Metrics.space4
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        height: root.implicitHeight
        visible: root._field
        text: root.text
        font.family: Metrics.fontMono
        font.pixelSize: Metrics.textLabel
        // The user must see the path as it is. The ligatures of the font show "--" as one dash.
        font.features: {
            "liga": 0,
            "calt": 0
        }
        persistentSelection: true
        errorText: root.errorText
        completions: root.completions
        onCompletionPicked: index => root.completionPicked(index)
        onTextEdited: root.textEdited(text)
        onAccepted: root.accepted(text)
        Keys.onEscapePressed: event => {
            if (event.isAutoRepeat)
                return;
            root.canceled();
            root.editing = false;
        }

        Accessible.name: qsTr("Path")
    }
}

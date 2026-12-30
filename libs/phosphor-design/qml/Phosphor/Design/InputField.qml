// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T

// A field for one line of text. It is the `TextField` of Phosphor.Style. This module does not
// import QtQuick.Controls, so a component of this module uses it where it needs a field.
//
// A field has no label above it and no helper line below it. The placeholder names the content. A
// focus color on the edge shows focus.
//
// `errorText` is the cause of a value that is not valid, for example a path that does not exist.
// The field keeps the text, its edge has the danger color, and a box below it tells the cause.
// The user corrects the text and does not type it again.
//
// `completions` is the list of values that complete the text, as names or as { text, icon }. The
// owner changes it when the text changes, and the list opens below the field while it has items.
// Down and Up move `completionIndex`, the current completion. A click takes a completion. Tab
// takes the current completion, or the first. Return takes the current completion when the keys
// are on one. Escape hides the list until the user types again, and then Tab leaves the field. A
// new text sets `completionIndex` to -1. The field gives
// `completionPicked`, and the owner changes the text.
//
//   InputField {
//       completions: folders.matching(text)
//       onTextEdited: folders.search(text)
//       onCompletionPicked: index => text = folders.complete(text, index)
//   }
T.TextField {
    id: control

    property string errorText
    property var completions: []
    property int completionIndex: -1

    // The user works in the field. Its menu takes the focus and gives it back, so `activeFocus` alone does not tell it.
    readonly property bool editing: activeFocus || fieldMenu.isOpen()

    signal completionPicked(int index)

    // Escape hides the list until the user types again.
    property bool _dismissed: false
    // Escape closed the list, and the user can still hold the key.
    property bool _held: false
    readonly property bool _completing: completions.length > 0 && errorText === "" && !_dismissed

    implicitWidth: implicitBackgroundWidth + leftInset + rightInset || Math.max(contentWidth, placeholder.implicitWidth) + leftPadding + rightPadding
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding, placeholder.implicitHeight + topPadding + bottomPadding)
    opacity: Theme.disabledOpacity(control)
    leftPadding: Metrics.space12
    rightPadding: Metrics.space12
    topPadding: 0
    bottomPadding: 0

    color: Theme.text
    selectionColor: Theme.tint(Theme.accent, 0.45)
    selectedTextColor: Theme.text
    placeholderTextColor: Theme.muted
    verticalAlignment: TextInput.AlignVCenter

    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textRow
    font.weight: Metrics.weightBody
    // The ligatures of the font show "--" as one dash. The user must see the text of a command as it is.
    font.features: {
        "liga": 0
    }

    Accessible.description: errorText

    onCompletionsChanged: completionIndex = Math.min(completionIndex, completions.length - 1)
    // A new text gives new completions: the keys start again above the list.
    onTextEdited: {
        _dismissed = false;
        completionIndex = -1;
    }

    T.ContextMenu.onRequested: position => fieldMenu.open(position)

    FieldMenu {
        id: fieldMenu

        editor: control
    }

    Keys.onPressed: event => {
        const isReturn = event.key === Qt.Key_Return || event.key === Qt.Key_Enter;
        const isEscape = event.key === Qt.Key_Escape;
        if (!event.isAutoRepeat && isEscape)
            _held = false;
        // A held key is one answer. Qt gives `accepted` for each repeat of Return. A held Escape that closed the list
        // must not also close what the field is in.
        if (event.isAutoRepeat && (isReturn || (isEscape && (_held || _completing)))) {
            event.accepted = true;
            return;
        }
        if (!_completing)
            return;
        if (event.key === Qt.Key_Down) {
            completionIndex = Math.min(completionIndex + 1, completions.length - 1);
            event.accepted = true;
        } else if (event.key === Qt.Key_Up) {
            completionIndex = Math.max(completionIndex - 1, 0);
            event.accepted = true;
        } else if (event.key === Qt.Key_Tab) {
            completionPicked(Math.max(0, completionIndex));
            event.accepted = true;
        } else if (isReturn && completionIndex >= 0) {
            completionPicked(completionIndex);
            event.accepted = true;
        } else if (isEscape) {
            _held = true;
            _dismissed = true;
            completionIndex = -1;
            event.accepted = true;
        }
    }

    cursorDelegate: Rectangle {
        width: 2
        radius: 1
        color: Theme.focus
        visible: control.activeFocus && control.cursorVisible

        SequentialAnimation on opacity {
            loops: Animation.Infinite
            running: control.activeFocus

            PauseAnimation {
                duration: 500
            }
            NumberAnimation {
                to: 0.25
                duration: 500
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                to: 1
                duration: 120
            }
        }
    }

    PlaceholderText {
        id: placeholder

        x: control.leftPadding
        y: control.topPadding
        width: control.width - (control.leftPadding + control.rightPadding)
        height: control.height - (control.topPadding + control.bottomPadding)
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        verticalAlignment: control.verticalAlignment
        visible: !control.length && !control.preeditText && (!control.activeFocus || control.horizontalAlignment !== Qt.AlignHCenter)
        elide: Text.ElideRight
        renderType: control.renderType
    }

    background: Rectangle {
        implicitWidth: 200
        implicitHeight: Metrics.fieldHeight
        radius: Metrics.radiusControl + 2
        color: control.enabled && control.hovered ? Theme.track : Theme.field
        border.width: control.activeFocus || control.errorText !== "" ? 1.5 : 0
        border.color: control.errorText !== "" ? Theme.danger : Theme.focus

        Behavior on color {
            Tint {}
        }

        Behavior on border.color {
            Tint {}
        }

        // The edge in the danger color shows the error, so the ring shows the focus.
        FocusRing {
            target: control
            around: parent.radius
            visible: control.activeFocus && control.errorText !== ""
        }
    }

    // The completions, or the cause of the error.
    ListPopup {
        id: list

        objectName: "completions"
        y: control.height + Metrics.space4
        width: control.errorText !== "" ? implicitWidth : Math.max(control.width, implicitWidth)
        visible: control.visible && (control.errorText !== "" || control._completing)
        keys: false
        closePolicy: T.Popup.NoAutoClose
        model: control.completions
        message: control.errorText
        current: control.completionIndex
        onPicked: index => control.completionPicked(index)
    }
}

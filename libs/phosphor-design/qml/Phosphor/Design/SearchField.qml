// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A field that filters a list or finds a page. The search icon is at the left. A button at the
// right removes the text, and Escape does the same.
T.TextField {
    id: control

    implicitWidth: 240
    implicitHeight: Metrics.fieldHeight
    opacity: Theme.disabledOpacity(control)
    leftPadding: Metrics.space12 + Metrics.iconSmall + Metrics.iconGap
    rightPadding: clearButton.visible ? clearButton.width + Metrics.space6 : Metrics.space12
    topPadding: 0
    bottomPadding: 0
    placeholderText: qsTr("Search")
    color: Theme.text
    selectionColor: Theme.tint(Theme.accent, 0.45)
    selectedTextColor: Theme.text
    placeholderTextColor: Theme.muted
    verticalAlignment: TextInput.AlignVCenter
    font.family: Metrics.fontUi
    font.pixelSize: Metrics.textRow
    font.weight: Metrics.weightBody

    Accessible.role: Accessible.EditableText
    Accessible.name: placeholderText
    Accessible.searchEdit: true

    T.ContextMenu.onRequested: position => fieldMenu.open(position)

    FieldMenu {
        id: fieldMenu

        editor: control
    }

    // A held Return gives `accepted` one time. Qt gives it for each repeat.
    Keys.onPressed: event => {
        event.accepted = event.isAutoRepeat && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter);
    }
    Keys.onEscapePressed: event => {
        // A held key must not also close what the field is in.
        event.accepted = text !== "" || event.isAutoRepeat;
        if (!event.isAutoRepeat)
            control.clear();
    }

    Icon {
        x: Metrics.space12
        anchors.verticalCenter: parent.verticalCenter
        name: "search"
        size: Metrics.iconSmall
        color: control.activeFocus ? Theme.text : Theme.muted
    }

    Text {
        x: control.leftPadding
        width: control.width - control.leftPadding - control.rightPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: control.length === 0 && control.preeditText === ""
        text: control.placeholderText
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: control.placeholderTextColor
        font: control.font
    }

    IconButton {
        id: clearButton

        anchors.right: parent.right
        anchors.rightMargin: Metrics.space6
        anchors.verticalCenter: parent.verticalCenter
        visible: control.length > 0
        iconName: "close"
        text: qsTr("Clear")
        onClicked: control.clear()
    }

    background: Rectangle {
        radius: Metrics.radiusControl + 2
        color: control.enabled && control.hovered ? Theme.track : Theme.field
        border.width: control.activeFocus ? 1.5 : 0
        border.color: Theme.focus

        Behavior on color {
            Tint {}
        }
    }
}

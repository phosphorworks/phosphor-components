// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A question as an item, inside a pane or a window, and not a popup. The app puts it where the
// question applies, for example above the pane of the program that asks. The user continues to
// see the rest of the window.
//
// `title` is the question. `text` is one sentence below it. The content goes below the sentence.
// `titleStyle` "label" shows the title as a muted label, as above a field or a list, where the
// content is the question, for example a text field. The default, "heading", is a strong heading.
// The buttons are at the bottom: `acceptText` and `rejectText` at the right, and `extraText`, a
// third action, at the left. An empty text removes its button. `tools` holds other controls at
// the left, after that button, for example the preset of the content.
//
// The accent goes on the safe answer. That button is the last one, and Return takes it. Normally
// the safe answer is the action that the user asked for, so `defaultAnswer` is "accept". When a
// program asks for something, for example a file transfer or the clipboard, the safe answer is to
// refuse: set `defaultAnswer` to "reject". Then a Return that the user typed for the program does
// not allow it. Escape rejects when the card has a reject button. Without one, it accepts when
// accept is safe.
//
// A click on the card that no control takes does not reach a Scrim or another MouseArea below the
// card, so it cannot dismiss the question. A pointer handler below the card can still see it.
//
// The keys reach the card while it or one of its buttons has the keyboard. Call
// `forceActiveFocus()` when the question shows. Return on a button that has the keyboard takes that
// button. The buttons are in the order of the screen, also for Tab.
//
//   DialogCard {
//       title: qsTr("Save report.pdf?")
//       text: qsTr("ssh in the tab deploy sends this file.")
//       acceptText: qsTr("Save to Downloads")
//       rejectText: qsTr("Deny")
//       extraText: qsTr("Save as")
//       defaultAnswer: "reject"
//   }
Rectangle {
    id: root

    property string title
    // "heading" or "label".
    property string titleStyle: "heading"
    property string text
    property string acceptText: qsTr("OK")
    property string rejectText: qsTr("Cancel")
    property string extraText
    property string defaultAnswer: "accept"
    property alias tools: toolSlot.data
    default property alias content: body.data

    signal accepted
    signal rejected
    signal extraClicked

    readonly property bool _rejectFirst: defaultAnswer === "reject"

    // The safe answer: the button that has the accent and that Return takes.
    function _answer() {
        if (_rejectFirst) {
            if (rejectText !== "")
                rejected();
        } else if (acceptText !== "") {
            accepted();
        }
    }

    implicitWidth: 440
    implicitHeight: column.implicitHeight + 2 * Metrics.space20
    radius: Metrics.radiusSurface
    color: Theme.surface
    border.width: Metrics.lineWidth
    border.color: Theme.line

    Accessible.role: Accessible.Dialog
    Accessible.name: title
    Accessible.description: text

    activeFocusOnTab: true
    Keys.onReturnPressed: _answer()
    Keys.onEnterPressed: _answer()
    Keys.onEscapePressed: event => {
        if (rejectText !== "") {
            rejected();
            event.accepted = true;
        } else if (!_rejectFirst && acceptText !== "") {
            accepted();
            event.accepted = true;
        } else {
            event.accepted = false;
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
    }

    // The card takes the keyboard when the question shows.
    FocusRing {
        target: root
        around: root.radius
        visible: root.activeFocus
    }

    Column {
        id: column

        x: Metrics.space20
        y: Metrics.space20
        width: parent.width - 2 * Metrics.space20
        spacing: Metrics.gapLoose

        Text {
            objectName: "title"
            width: parent.width
            textFormat: Text.PlainText
            text: root.title
            wrapMode: Text.Wrap
            readonly property bool label: root.titleStyle === "label"

            color: label ? Theme.muted : Theme.text
            font.family: Metrics.fontUi
            font.pixelSize: label ? Metrics.textLabel : Metrics.textHeading
            font.weight: label ? Metrics.weightBody : Metrics.weightStrong

            Accessible.role: Accessible.Heading
            Accessible.name: text
        }

        Column {
            id: body

            width: parent.width
            // Not `sentence.visible`: that is false while this column hides, so a later text would not show.
            visible: root.text !== "" || children.length > 1
            spacing: Metrics.gapLoose

            Text {
                id: sentence

                width: parent.width
                visible: root.text !== ""
                textFormat: Text.PlainText
                text: root.text
                wrapMode: Text.Wrap
                color: Theme.muted
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textBody
                font.weight: Metrics.weightBody
                lineHeight: Metrics.lineBody
                lineHeightMode: Text.FixedHeight
            }
        }

        Item {
            width: parent.width
            height: Math.max(leading.implicitHeight, answers.implicitHeight)

            Row {
                id: leading

                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.gap

                PushButton {
                    id: extra

                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.extraText !== ""
                    flat: true
                    text: root.extraText
                    onClicked: root.extraClicked()
                    Keys.onReturnPressed: root.extraClicked()
                    Keys.onEnterPressed: root.extraClicked()
                }

                Row {
                    id: toolSlot

                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Metrics.gap
                }
            }

            Row {
                id: answers

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.gap

                // The safe answer is last, on the screen and for Tab.
                Repeater {
                    model: root._rejectFirst ? ["accept", "reject"] : ["reject", "accept"]

                    PushButton {
                        id: answer

                        required property string modelData
                        readonly property bool _safe: (modelData === "reject") === root._rejectFirst

                        function _take() {
                            if (modelData === "accept")
                                root.accepted();
                            else
                                root.rejected();
                        }

                        objectName: modelData
                        visible: (modelData === "accept" ? root.acceptText : root.rejectText) !== ""
                        flat: !_safe
                        highlighted: _safe
                        text: modelData === "accept" ? root.acceptText : root.rejectText
                        onClicked: _take()
                        Keys.onReturnPressed: _take()
                        Keys.onEnterPressed: _take()
                    }
                }
            }
        }
    }
}

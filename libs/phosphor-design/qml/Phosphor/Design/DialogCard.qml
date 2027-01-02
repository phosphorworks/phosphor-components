// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A question as an item, inside a pane or a window, and not a popup. The app puts it where the
// question applies, for example above the pane of the program that asks. The user continues to
// see the rest of the window.
//
// `title` is the question. `text` is one sentence below it. The content goes below the sentence.
// `titleStyle` "label" shows the title as a muted label, as above a field or a list, where the
// content is the question, for example a text field. The default, "heading", is a strong heading.
// The buttons are at the bottom: `acceptText` and `rejectText` at the right, and `extraText`, a
// third action, at the left. An empty text removes its button. `tools` holds other controls at
// the left, after that button, for example the preset of the content. `titleTools` holds controls at
// the right of the title, for example a Segmented that selects the kind of the content.
//
// The accent goes on the safe answer. That button is the last one, and Return takes it. Normally
// the safe answer is the action that the user asked for, so `defaultAnswer` is "accept". When a
// program asks for something, for example a file transfer or the clipboard, the safe answer is to
// refuse: set `defaultAnswer` to "reject". Then a Return that the user typed for the program does
// not allow it. Escape rejects when the card has a reject button. Without one, it accepts when
// accept is safe.
//
// Set `acceptEnabled` to false while the user cannot accept, for example because nothing is selected
// in the content. The accept button is then dim, and no key accepts. The other buttons and Escape for
// the reject button still work. When the button has the keyboard, the card takes it back. It then sets
// its `focus`, so do not bind that property.
//
// `textScale` is the size of the texts of the card and of its buttons. It is `Metrics.textScale`, unless the
// app gives the card a scale of its own, which replaces it.
// When the buttons do not fit side by side, they go below each other, and the safe answer stays the last one.
//
// A click on the card that no control takes does not reach a Scrim or another MouseArea below the
// card, so it cannot dismiss the question. A pointer handler below the card can still see it.
//
// The keys reach the card while it or one of its buttons has the keyboard. Call
// `forceActiveFocus()` when the question shows. The card then shows no focus ring: as for a button, the ring shows
// only when the user moves the focus with a key, for example Tab. Return on a button that has the keyboard takes that
// button, one time for a key that the user holds. The buttons are in the order of the screen, also for Tab.
//
//   DialogCard {
//       title: qsTr("Save report.pdf?")
//       text: qsTr("ssh in the tab deploy sends this file.")
//       acceptText: qsTr("Save to Downloads")
//       rejectText: qsTr("Deny")
//       extraText: qsTr("Save as")
//       defaultAnswer: "reject"
//   }
T.Control {
    id: root

    property string title
    // "heading" or "label".
    property string titleStyle: "heading"
    property string text
    property string acceptText: qsTr("OK")
    property bool acceptEnabled: true
    property string rejectText: qsTr("Cancel")
    property string extraText
    property string defaultAnswer: "accept"
    property real textScale: Metrics.textScale
    property color color: Theme.surface
    property alias tools: toolSlot.data
    property alias titleTools: titleSlot.data
    default property alias content: body.data

    signal accepted
    signal rejected
    signal extraClicked

    readonly property bool _rejectFirst: defaultAnswer === "reject"
    readonly property bool _canAccept: acceptText !== "" && acceptEnabled

    function _scaled(name: string): int {
        return Metrics.textSize(name, textScale);
    }

    // The safe answer: the button that has the accent and that Return takes.
    function _answer() {
        if (_rejectFirst) {
            if (rejectText !== "")
                rejected();
        } else if (_canAccept) {
            accepted();
        }
    }

    // A disabled button gets no keys, so the card takes its turn. Not while the whole card is off: it then gives the
    // keyboard back to a button that is still on.
    function _keepKeyboard(): void {
        const button = answerButtons.itemAt(_rejectFirst ? 0 : 1);
        if (!enabled || acceptEnabled || !button?.focus)
            return;
        const ring = button.ring;
        focus = true;
        // A user who works with the keys continues to see the place of the focus.
        if (ring)
            focusReason = Qt.TabFocusReason;
    }

    implicitWidth: 440
    implicitHeight: column.implicitHeight + 2 * Metrics.space20

    Accessible.role: Accessible.Dialog
    Accessible.name: title
    Accessible.description: text

    activeFocusOnTab: true
    onEnabledChanged: _keepKeyboard()
    // A key that the user holds since a press on a button is no answer to the card.
    Keys.onReturnPressed: event => {
        if (!event.isAutoRepeat)
            _answer();
    }
    Keys.onEnterPressed: event => {
        if (!event.isAutoRepeat)
            _answer();
    }
    Keys.onEscapePressed: event => {
        const isReject = rejectText !== "";
        event.accepted = isReject || (!_rejectFirst && _canAccept);
        if (!event.accepted || event.isAutoRepeat)
            return;
        if (isReject)
            rejected();
        else
            accepted();
    }

    background: Rectangle {
        radius: Metrics.radiusSurface
        color: root.color
        border.width: Metrics.lineWidth
        border.color: Theme.line

        FocusRing {
            target: root
            around: parent.radius
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
    }

    Column {
        id: column

        x: Metrics.space20
        y: Metrics.space20
        width: parent.width - 2 * Metrics.space20
        spacing: Metrics.gapLoose

        Item {
            width: parent.width
            height: Math.max(heading.height, titleSlot.height)

            Text {
                id: heading

                objectName: "title"
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - (titleSlot.width > 0 ? titleSlot.width + Metrics.gap : 0)
                textFormat: Text.PlainText
                text: root.title
                wrapMode: Text.Wrap
                readonly property bool label: root.titleStyle === "label"

                color: label ? Theme.muted : Theme.text
                font.family: Metrics.fontUi
                font.pixelSize: root._scaled(label ? "textLabel" : "textHeading")
                font.weight: label ? Metrics.weightBody : Metrics.weightStrong
                // It can show the name of a file. The ligatures of the font show "--" as one dash.
                font.features: {
                    "liga": 0
                }

                Accessible.role: Accessible.Heading
                Accessible.name: text
            }

            Row {
                id: titleSlot

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.gap
            }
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
                font.pixelSize: root._scaled("textBody")
                font.weight: Metrics.weightBody
                // It can show the name of a file. The ligatures of the font show "--" as one dash.
                font.features: {
                    "liga": 0
                }
                lineHeight: root._scaled("lineBody")
                lineHeightMode: Text.FixedHeight
            }
        }

        Item {
            id: buttons

            // The width of the buttons on one line. A button counts by its text: `visible` is also false while the
            // card hides.
            readonly property real _answersWidth: {
                let total = 0;
                for (let i = 0; i < answerButtons.count; ++i) {
                    const button = answerButtons.itemAt(i);
                    if (button && button.text !== "")
                        total += button.implicitWidth + (total > 0 ? Metrics.gap : 0);
                }
                return total;
            }
            readonly property real _leadingWidth: (extra.text !== "" ? extra.implicitWidth : 0) + (toolSlot.implicitWidth > 0 ? toolSlot.implicitWidth + (extra.text !== "" ? Metrics.gap : 0) : 0)
            // The other actions go above the answers when all of them do not fit on one line.
            readonly property bool _isSplit: _leadingWidth > 0 && _answersWidth > 0 && _leadingWidth + Metrics.gap + _answersWidth > width

            width: parent.width
            height: _isSplit ? leading.implicitHeight + Metrics.gap + answers.implicitHeight : Math.max(leading.implicitHeight, answers.implicitHeight)

            // Not anchors: a change from one anchor to another can fix the height of the item.
            function _centered(outer: real, inner: real): real {
                return Math.round(outer / 2) - Math.round(inner / 2);
            }

            Item {
                id: leading

                readonly property real _extraHeight: extra.text !== "" ? extra.implicitHeight : 0
                readonly property bool _isStacked: extra.text !== "" && toolSlot.implicitWidth > 0 && buttons._leadingWidth > buttons.width

                y: buttons._isSplit ? 0 : buttons._centered(buttons.height, implicitHeight)
                implicitHeight: _isStacked ? _extraHeight + Metrics.gap + toolSlot.implicitHeight : Math.max(_extraHeight, toolSlot.implicitHeight)

                AnswerButton {
                    id: extra

                    y: leading._isStacked ? 0 : buttons._centered(leading.implicitHeight, height)
                    width: Math.min(implicitWidth, buttons.width)
                    visible: root.extraText !== ""
                    flat: true
                    text: root.extraText
                    font.pixelSize: root._scaled("textBody")
                    onTaken: root.extraClicked()
                }

                Row {
                    id: toolSlot

                    x: extra.text !== "" && !leading._isStacked ? extra.width + Metrics.gap : 0
                    y: leading._isStacked ? leading._extraHeight + Metrics.gap : buttons._centered(leading.implicitHeight, implicitHeight)
                    spacing: Metrics.gap
                }
            }

            Grid {
                id: answers

                anchors.right: parent.right
                y: buttons._isSplit ? buttons.height - implicitHeight : buttons._centered(buttons.height, implicitHeight)
                // One column for a single button: a Grid adds the spacing of an empty column too.
                columns: buttons._answersWidth > buttons.width || root.acceptText === "" || root.rejectText === "" ? 1 : 2
                spacing: Metrics.gap
                horizontalItemAlignment: Grid.AlignRight

                // The safe answer is last, on the screen and for Tab.
                Repeater {
                    id: answerButtons

                    model: root._rejectFirst ? ["accept", "reject"] : ["reject", "accept"]

                    AnswerButton {
                        id: answer

                        required property string modelData
                        readonly property bool _safe: (modelData === "reject") === root._rejectFirst
                        // The ring as it was before the button went off.
                        property bool ring: false

                        function _keepRing(): void {
                            if (enabled)
                                ring = visualFocus;
                        }

                        objectName: modelData
                        width: Math.min(implicitWidth, buttons.width)
                        visible: text !== ""
                        enabled: modelData !== "accept" || root.acceptEnabled
                        flat: !_safe
                        highlighted: _safe
                        text: modelData === "accept" ? root.acceptText : root.rejectText
                        font.pixelSize: root._scaled("textBody")
                        // Dim also in a card that fades out, where the other buttons are not.
                        opacity: modelData === "accept" && !root.acceptEnabled ? Theme.disabled : Theme.disabledOpacity(answer)
                        onActiveFocusChanged: _keepRing()
                        onVisualFocusChanged: _keepRing()
                        onEnabledChanged: root._keepKeyboard()
                        onTaken: modelData === "accept" ? root.accepted() : root.rejected()
                    }
                }
            }
        }
    }
}

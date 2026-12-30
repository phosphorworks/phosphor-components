// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

// Modal confirmation popup for unsaved settings changes, hosting DialogCard
// over a Theme.shade scrim. Supports 2-button (Discard / Keep editing) and
// 3-button (`applyAvailable`: Apply / Discard / Cancel) flows.
T.Popup {
    id: root

    property bool applyAvailable: false
    property string title: qsTr("Discard unsaved changes?")
    property string subtitle: applyAvailable ? qsTr("Apply the changes before closing, or discard them.") : qsTr("Closing now discards the changes that you did not apply.")

    signal discardConfirmed
    signal applyConfirmed

    modal: true
    dim: true
    focus: true
    padding: 0
    closePolicy: T.Popup.CloseOnEscape
    parent: T.Overlay.overlay
    anchors.centerIn: T.Overlay.overlay
    width: {
        const host = T.Overlay.overlay ?? parent;
        return Math.min(card.implicitWidth, host && host.width > 0 ? Math.max(280, host.width - 2 * Metrics.pageMargin) : card.implicitWidth);
    }
    height: card.implicitHeight

    onOpened: card.forceActiveFocus()

    background: Item {}

    T.Overlay.modal: Rectangle {
        color: Theme.shade
    }

    contentItem: DialogCard {
        id: card

        objectName: "discardChangesCard"
        width: root.width
        title: root.title
        text: root.subtitle
        acceptText: root.applyAvailable ? qsTr("Apply") : qsTr("Discard")
        rejectText: root.applyAvailable ? qsTr("Cancel") : qsTr("Keep editing")
        extraText: root.applyAvailable ? qsTr("Discard") : ""
        defaultAnswer: root.applyAvailable ? "accept" : "reject"
        onAccepted: {
            if (root.applyAvailable)
                root.applyConfirmed();
            else
                root.discardConfirmed();
            root.close();
        }
        onExtraClicked: {
            root.discardConfirmed();
            root.close();
        }
        onRejected: root.close()
    }
}

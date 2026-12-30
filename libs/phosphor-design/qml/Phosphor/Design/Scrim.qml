// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick

// A translucent backdrop behind a modal surface or overlay. It uses Theme.shade, blocks pointer
// and wheel input from reaching items behind it, and emits `dismissed` when the user clicks the
// backdrop or presses Escape.
//
// Put the overlay either as a sibling after the scrim or as a child inside the scrim. When
// `dismissOnClick` is false, the scrim still blocks input behind it without dismissing.
//
//   Scrim {
//       anchors.fill: parent
//       shown: dialogOpen
//       onDismissed: dialogOpen = false
//   }
Rectangle {
    id: root

    property bool shown: false
    readonly property bool active: shown || opacity > 0
    // See Theme.disabledOpacity().
    readonly property bool dimsContent: !shown
    property bool dismissOnClick: true
    property bool dismissOnEscape: true
    property string accessibleName: qsTr("Dismiss overlay")
    default property alias content: slot.data

    signal dismissed

    color: Theme.shade
    opacity: shown ? 1 : 0
    visible: shown || opacity > 0
    enabled: shown

    Accessible.role: Accessible.Pane
    Accessible.name: accessibleName
    Accessible.ignored: !shown

    Behavior on opacity {
        enabled: !Motion.reduced

        Fade {}
    }

    Keys.onEscapePressed: event => {
        event.accepted = root.shown && root.dismissOnEscape;
        if (event.accepted && !event.isAutoRepeat)
            root.dismissed();
    }

    HoverHandler {
        enabled: root.shown
        blocking: true
    }

    MouseArea {
        id: blocker

        objectName: "scrimBlocker"
        anchors.fill: parent
        enabled: root.shown
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        preventStealing: true

        onPressed: mouse => {
            mouse.accepted = true;
        }
        onClicked: {
            if (root.dismissOnClick)
                root.dismissed();
        }
        onWheel: wheel => {
            wheel.accepted = true;
        }
    }

    Item {
        id: slot

        anchors.fill: parent
    }
}

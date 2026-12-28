// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

// A question that the user must answer before the work continues. `title` is the question or the
// name of the task. Set `standardButtons`, and name the accept button with the action that it does.
// A dialog fades in and becomes its full size on the flow spring.
T.Dialog {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding, implicitFooterWidth)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding + (implicitHeaderHeight > 0 ? implicitHeaderHeight + spacing : 0) + (implicitFooterHeight > 0 ? implicitFooterHeight + spacing : 0))
    padding: Metrics.space20
    topPadding: Metrics.space8
    bottomPadding: Metrics.space16

    enter: Transition {
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: Motion.fadeFast
            easing.type: Easing.OutCubic
        }

        SpringAnimation {
            property: "scale"
            from: 0.96
            to: 1
            spring: Motion.flowSpring
            damping: Motion.flowDamping
            epsilon: 0.002
        }
    }

    exit: Transition {
        NumberAnimation {
            property: "opacity"
            to: 0
            duration: Motion.fadeFast
            easing.type: Easing.OutCubic
        }
    }

    // The dialog fades out. The menu of a text field in it closes at once.
    onAboutToHide: TextMenus.closeIn(contentItem?.parent ?? null)

    header: Text {
        visible: control.title !== ""
        text: control.title
        textFormat: Text.PlainText
        leftPadding: Metrics.space20
        rightPadding: Metrics.space20
        topPadding: Metrics.space20
        wrapMode: Text.Wrap
        color: Theme.text
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textHeading
        font.weight: Metrics.weightStrong
    }

    footer: DialogButtonBox {
        visible: count > 0
    }

    background: Rectangle {
        implicitWidth: 360
        radius: Metrics.radiusSurface
        color: Theme.surface
        border.width: Metrics.lineWidth
        border.color: Theme.line
    }

    T.Overlay.modal: Rectangle {
        color: Theme.shade
    }

    T.Overlay.modeless: Rectangle {
        color: Theme.shade
    }
}

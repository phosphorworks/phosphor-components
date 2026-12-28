// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A menu that opens in a popup. It is the `Menu` of Phosphor.Style. This module does not import
// QtQuick.Controls, so a component of this module uses it where it needs a menu. ContextMenu has the
// same ground and the same scroll indicator.
T.Menu {
    id: control

    // The ground of an open menu.
    component Ground: Rectangle {
        radius: Metrics.radiusCard
        color: Theme.surface
        border.width: Metrics.lineWidth
        border.color: Theme.line
    }

    component Indicator: T.ScrollIndicator {
        id: bar

        implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
        padding: Metrics.space2

        contentItem: Rectangle {
            implicitWidth: Metrics.space4
            radius: width / 2
            color: Theme.muted
            opacity: bar.active && bar.size < 1 ? 0.5 : 0

            Behavior on opacity {
                enabled: !Motion.reduced

                Fade {}
            }
        }
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    margins: 0
    padding: Metrics.space6
    overlap: 4
    transformOrigin: Item.Top

    delegate: MenuEntry {}

    enter: Transition {
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: Motion.fadeFast
        }
        SpringAnimation {
            property: "scale"
            from: 0.94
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
        }
    }

    contentItem: ListView {
        // The widest entry, up to the widest ContextMenu.
        implicitWidth: {
            let widest = 0;
            for (let i = 0; i < control.count; ++i)
                widest = Math.max(widest, control.itemAt(i)?.implicitWidth ?? 0);
            return Math.min(Math.ceil(widest), 320 - control.leftPadding - control.rightPadding);
        }
        implicitHeight: contentHeight
        model: control.contentModel
        interactive: Window.window ? contentHeight + control.topPadding + control.bottomPadding > control.height : false
        clip: true
        currentIndex: control.currentIndex

        T.ScrollIndicator.vertical: Indicator {}
    }

    background: Ground {
        implicitWidth: 180
        implicitHeight: 36
    }
}

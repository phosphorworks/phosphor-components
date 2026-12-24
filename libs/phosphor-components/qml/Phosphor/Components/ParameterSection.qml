// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Controls as QQC
import QtQuick.Layouts
import Phosphor.Design as Design
import org.phosphor.animation

/**
 * @brief Collapsible accordion section for a group of parameters.
 *
 * Header shows the group title, a parameter-count badge, and an optional
 * group-level lock toggle. Bind `expanded` to a shared index and react to
 * `toggled()` for accordion behavior:
 *
 *   ParameterSection {
 *       title: groupName
 *       groupParams: paramsForGroup
 *       expanded: sharedIndex === myIndex
 *       onToggled: sharedIndex = (expanded ? -1 : myIndex)
 *   }
 *
 * Lock-all state is computed from `lockedParams` (a `{ paramId: bool }`
 * map). The host owns the map; we emit `groupLockToggled(lock)` so the
 * host can write a batched update (one map mutation, not one per param).
 *
 * Required:
 *   - `title`: string
 *
 * Optional:
 *   - `groupParams`: var — parameter array for this group (default `[]`)
 *   - `expanded`: bool
 *   - `lockedParams`: var — `{ paramId: bool }`
 *   - `enableLocking`: bool — show the group-lock toggle
 *   - `contentComponent`: Component — body content (rows)
 *   - `actionButtonWidth`: real — width of the lock and randomize buttons
 *   - `trailingInset`: real — space right of the randomize button
 *
 * Must be placed inside a `ColumnLayout` / `RowLayout` / Layout-aware
 * parent — the root is itself a `ColumnLayout`.
 *
 * ## The body is in the layout, also when collapsed
 *
 * The body is a `ColumnLayout` that holds the content directly, so the
 * minimum and preferred width of the rows reach the host's layout as they
 * do for rows outside a section. An `Item` or a `Loader` gives a layout no
 * width: a host that shares its width with another column (a preview beside
 * the editor) then gives that column the width that the rows need, and the
 * rows are clipped at the right edge.
 *
 * The content stays instantiated while the section is collapsed. Only its
 * height goes to zero, so the width that the host gives the editor does not
 * change when every section is collapsed.
 *
 * ## The lock and randomize buttons line up with the rows
 *
 * The buttons are the last items of the header, with the width
 * `actionButtonWidth` and the right inset `trailingInset`. A host gives the
 * same two values to its rows, so the group buttons sit in the same column
 * as the buttons of each row.
 */
ColumnLayout {
    id: root

    required property string title
    property var groupParams: []
    readonly property int paramCount: groupParams ? groupParams.length : 0
    property bool expanded: true
    property Component contentComponent: null
    /// Width of the group lock and randomize buttons. A host sets the width
    /// that its rows use, so the buttons line up in one column.
    property real actionButtonWidth: Design.Metrics.iconLarge + Design.Metrics.space8
    /// Space right of the randomize button: the right margin of the rows.
    property real trailingInset: Design.Metrics.space8
    property var lockedParams: ({})
    property bool enableLocking: true
    /// Show the group-level randomize button (right of the group lock),
    /// which rolls fresh values for every unlocked param in this group.
    property bool enableRandomize: true
    /// True when every param in the group is locked. Reading
    /// `lockedParams[p.id]` in the loop registers the map as a binding
    /// dependency directly, so the derived value stays reactive.
    readonly property bool allLocked: {
        if (!groupParams || groupParams.length === 0 || !lockedParams)
            return false;

        for (var i = 0; i < groupParams.length; i++) {
            var p = groupParams[i];
            if (p && p.id !== undefined && lockedParams[p.id] !== true)
                return false;
        }
        return true;
    }

    signal toggled
    /// Emitted when the group-lock button is clicked. `lock` is the new
    /// state (true = lock all, false = unlock all). Host applies it as a
    /// single batched mutation across all `groupParams`.
    signal groupLockToggled(bool lock)
    /// Emitted when the group-randomize button is clicked. The host rolls
    /// every unlocked param in this group and persists them in one batch.
    signal groupRandomizeRequested

    Layout.fillWidth: true
    spacing: 0

    QQC.ItemDelegate {
        id: headerDelegate

        Layout.fillWidth: true
        Layout.preferredHeight: Math.round(Design.Metrics.lineBody * 2.5)
        // The style pads the delegate. Zero here, so that `trailingInset` alone
        // sets where the buttons end, as the right margin of a row does.
        leftPadding: 0
        rightPadding: 0
        Accessible.name: root.title
        Accessible.role: Accessible.Button
        // Use complete sentences in each branch — substituting the verb
        // leaves translators with detached "collapse"/"expand" tokens that
        // can't be re-ordered, gendered, or pluralised. qsTr's count argument
        // picks the plural form (the English forms are in the _en catalog).
        Accessible.description: root.expanded ? qsTr("%n parameter. Click to collapse.", "@info:tooltip expanded section", root.paramCount) : qsTr("%n parameter. Click to expand.", "@info:tooltip collapsed section", root.paramCount)
        onClicked: root.toggled()

        contentItem: Item {
            implicitWidth: paramHeaderRow.implicitWidth + Design.Metrics.space8 + root.trailingInset
            implicitHeight: paramHeaderRow.implicitHeight

            // Inset with margins inside contentItem, so the header content does
            // not touch the edge and the buttons end where the rows' buttons end.
            RowLayout {
                id: paramHeaderRow

                anchors.fill: parent
                anchors.leftMargin: Design.Metrics.space8
                anchors.rightMargin: root.trailingInset
                spacing: Design.Metrics.space4

                Design.Icon {
                    name: "chevronRight"
                    size: Design.Metrics.iconSmall
                    color: Design.Theme.text
                    rotation: root.expanded ? 90 : 0

                    Behavior on rotation {
                        PhosphorMotionAnimation {
                            // Direction-bound: profile reads root.expanded after the
                            // flip — true is the expand direction, false is collapse.
                            profile: root.expanded ? "widget.accordionExpand" : "widget.accordionCollapse"
                            durationOverride: Design.Motion.fade
                        }
                    }
                }

                QQC.Label {
                    text: root.title
                    textFormat: Text.PlainText
                    font.family: Design.Metrics.fontUi
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                    // Its own width, and narrower only when the header has no
                    // room: the space after the badge goes to the spacer.
                    Layout.minimumWidth: 0
                }

                Rectangle {
                    Layout.alignment: Qt.AlignVCenter
                    implicitWidth: countLabel.implicitWidth + Design.Metrics.space8
                    implicitHeight: Design.Metrics.lineBody
                    radius: height / 2
                    color: Design.Theme.selected

                    QQC.Label {
                        id: countLabel

                        anchors.centerIn: parent
                        text: root.paramCount
                        font.family: Design.Metrics.fontUi
                        font.pixelSize: Design.Metrics.textCaption
                        font.weight: Design.Metrics.weightBody
                        color: Design.Theme.text
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                QQC.ToolButton {
                    id: lockAll

                    // Hide the lock button on empty groups too — there's
                    // nothing to lock there, and rendering the unlocked-icon
                    // button on an empty section is just visual noise.
                    visible: root.enableLocking && root.paramCount > 0
                    Layout.preferredWidth: root.actionButtonWidth
                    icon.name: root.allLocked ? "object-locked" : "object-unlocked"
                    icon.width: Design.Metrics.iconSmall
                    icon.height: Design.Metrics.iconSmall
                    opacity: (root.allLocked ? 1 : 0.4) * Design.Theme.disabledOpacity(lockAll)
                    display: QQC.ToolButton.IconOnly
                    QQC.ToolTip.text: root.allLocked ? qsTr("Unlock all in %1", "@info:tooltip").arg(root.title) : qsTr("Lock all in %1", "@info:tooltip").arg(root.title)
                    QQC.ToolTip.visible: hovered
                    QQC.ToolTip.delay: 700
                    Accessible.name: root.allLocked ? qsTr("Unlock all in %1", "@action:button").arg(root.title) : qsTr("Lock all in %1", "@action:button").arg(root.title)
                    onClicked: root.groupLockToggled(!root.allLocked)
                }

                QQC.ToolButton {
                    // Rolls every unlocked param in the group. Disabled when
                    // all are locked (nothing to roll); hidden on empty groups.
                    visible: root.enableRandomize && root.paramCount > 0
                    Layout.preferredWidth: root.actionButtonWidth
                    enabled: !root.allLocked
                    icon.name: "roll"
                    icon.width: Design.Metrics.iconSmall
                    icon.height: Design.Metrics.iconSmall
                    display: QQC.ToolButton.IconOnly
                    QQC.ToolTip.text: qsTr("Randomize all in %1", "@info:tooltip").arg(root.title)
                    QQC.ToolTip.visible: hovered
                    QQC.ToolTip.delay: 700
                    Accessible.name: qsTr("Randomize all in %1", "@action:button").arg(root.title)
                    onClicked: root.groupRandomizeRequested()
                }
            }
        }

        background: Rectangle {
            color: headerDelegate.enabled && headerDelegate.hovered ? Design.Theme.hover : "transparent"
            radius: Design.Metrics.space4

            Rectangle {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                // Hairline divider: 1 device-independent px. Qt scales DIPs
                // to physical pixels itself; multiplying by devicePixelRatio
                // here would double-scale into a thicker, not crisper, line.
                height: Design.Metrics.lineWidth
                color: Design.Theme.line
                visible: root.expanded
            }
        }
    }

    // The body: a layout, not an Item with a Loader in it, so the width of
    // the rows reaches the host's layout. See "The body is in the layout" above.
    ColumnLayout {
        id: body

        // See Theme.disabledOpacity().
        readonly property bool dimsContent: !root.expanded

        // No indent of its own: a row in a group starts and ends where a row
        // outside one does, and needs no more width.
        Layout.fillWidth: true
        // Collapsed is zero height, not invisible: a layout ignores an invisible
        // item, and the host's width would then change with the sections.
        Layout.minimumHeight: 0
        Layout.preferredHeight: root.expanded ? body.implicitHeight : 0
        Layout.maximumHeight: Layout.preferredHeight
        clip: true
        spacing: 0
        // A collapsed body takes no keyboard focus and no pointer input.
        enabled: root.expanded
        opacity: root.expanded ? 1 : 0

        Behavior on Layout.preferredHeight {
            PhosphorMotionAnimation {
                profile: root.expanded ? "widget.accordionExpand" : "widget.accordionCollapse"
                durationOverride: Design.Motion.fade
            }
        }

        Behavior on opacity {
            PhosphorMotionAnimation {
                profile: root.expanded ? "widget.accordionExpand" : "widget.accordionCollapse"
                durationOverride: Design.Motion.fade
            }
        }

        // A Repeater, not a Loader: the item it makes is a child of the body,
        // so the body lays it out and reads its width.
        Repeater {
            model: root.contentComponent ? 1 : 0
            delegate: root.contentComponent
        }
    }
}

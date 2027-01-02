// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// An in-scene context menu positioned at `(anchorX, anchorY)` inside `(boundsWidth, boundsHeight)`.
// It flips horizontally or vertically to stay inside the bounds and scrolls when taller than the
// available height.
//
// `items` is a list of entry objects:
//   - Action: { id (or actionId), label (or text), icon, shortcut (or keys), enabled, checkable,
//     checked, danger, submenu }
//   - Separator: { separator: true }
//   - Section header: { section: true, label }
//
// Keyboard navigation supports Up, Down, Home, End, Return, Enter, Space, Escape, and Right/Left
// for single-level submenus. Activating an action closes the menu and emits `triggered(id, item)`.
//
// A left click outside only closes the menu. A right-click outside closes it and also goes to the item
// below, so that the host can open the menu at the new place. With `dismissOnOutsideClick` false, the
// menu takes no press outside.
//
// The menu can be in a popup window of its own. Its submenu then needs a second window: `submenuHost` is an item of
// that window, and the submenu shows at its top left corner. The host places the window at `submenuAnchor`, gives it
// `submenuSize` while `submenuVisible` is true, and forwards its keys to the menu.
//
//   ContextMenu {
//       anchors.fill: parent
//       items: [
//           { id: "copy", label: qsTr("Copy"), icon: "copy", shortcut: "Ctrl+C" },
//           { separator: true },
//           { id: "delete", label: qsTr("Delete"), icon: "trash", danger: true }
//       ]
//       onTriggered: (id, item) => runAction(id)
//   }
Item {
    id: root

    property bool shown: false
    property real anchorX: 0
    property real anchorY: 0
    property real boundsWidth: parent ? parent.width : 0
    property real boundsHeight: parent ? parent.height : 0
    // The menu and its submenu keep this distance to each edge of the bounds.
    property real boundsMargin: 0
    property real minWidth: 180
    property real maxWidth: 320
    property real maxHeight: 0
    property bool dismissOnOutsideClick: true
    property Item submenuHost: null
    property var items: []
    property int currentIndex: -1
    readonly property int openSubmenuIndex: _openSubmenuIndex
    readonly property int submenuCurrentIndex: _submenuCurrentIndex
    // The area in the menu that the submenu goes beside, at the top right corner. A submenu that does not fit there
    // goes to the left side of the area, or puts its bottom edge on the bottom edge of the area. The area keeps
    // its last place after the submenu closed, because the submenu fades out there.
    readonly property rect submenuAnchor: Qt.rect(_subAnchor.x + Metrics.space4, _subAnchorY - _panelPadding, Math.max(0, _subAnchor.width - 2 * Metrics.space4), _rowHeight + 2 * _panelPadding)
    readonly property size submenuSize: Qt.size(_subWidth, _subHeight)
    // Also true while the submenu fades out. It does not wait for the panel, which is not visible while its host has no
    // window: this property asks the host for the window.
    readonly property bool submenuVisible: _submenuShown || subPanel.visible
    property string accessibleName: qsTr("Context menu")

    signal triggered(string id, var item)
    signal closed

    property int _openSubmenuIndex: -1
    property int _submenuCurrentIndex: -1
    property bool _submenuFocused: false
    property var _lastSubmenuItems: []
    property string _lastSubmenuName
    property rect _lastSubAnchor

    readonly property var _items: items && items.length !== undefined ? Array.from(items) : []
    readonly property var _submenuItems: {
        if (_openSubmenuIndex < 0 || _openSubmenuIndex >= _items.length)
            return [];
        const sub = _items[_openSubmenuIndex]?.submenu;
        return sub && sub.length > 0 ? Array.from(sub) : [];
    }
    readonly property bool _submenuShown: shown && _openSubmenuIndex >= 0 && _submenuItems.length > 0
    readonly property var _renderedSubmenuItems: _submenuShown ? _submenuItems : _lastSubmenuItems

    readonly property real _boundsW: boundsWidth > 0 ? boundsWidth : width
    readonly property real _boundsH: boundsHeight > 0 ? boundsHeight : height
    // With no bounds yet, the size of the menu must not depend on itself.
    readonly property real _margin: boundsWidth > 0 && boundsHeight > 0 ? boundsMargin : 0
    readonly property real _panelPadding: Metrics.space6
    readonly property real _rowHeight: Metrics.controlHeight + Metrics.space6
    readonly property real _separatorHeight: Metrics.space10 + Metrics.lineWidth
    readonly property real _sectionHeight: Metrics.navRowHeight

    readonly property real _mainWidth: _measurePanelWidth(_items)
    readonly property real _mainHeight: _measurePanelHeight(_items)
    readonly property bool _mainFlippedX: _boundsW > 0 && anchorX + _mainWidth > _boundsW - _margin
    readonly property bool _mainFlippedY: _boundsH > 0 && anchorY + _mainHeight > _boundsH - _margin
    readonly property real _mainX: {
        if (_boundsW <= 0)
            return anchorX;
        const raw = _mainFlippedX ? anchorX - _mainWidth : anchorX;
        return Math.max(_margin, Math.min(raw, _boundsW - _mainWidth - _margin));
    }
    readonly property real _mainY: {
        if (_boundsH <= 0)
            return anchorY;
        const raw = _mainFlippedY ? anchorY - _mainHeight : anchorY;
        return Math.max(_margin, Math.min(raw, _boundsH - _mainHeight - _margin));
    }

    readonly property real _subWidth: _renderedSubmenuItems.length > 0 ? _measurePanelWidth(_renderedSubmenuItems) : 0
    readonly property real _subHeight: _renderedSubmenuItems.length > 0 ? _measurePanelHeight(_renderedSubmenuItems) : 0
    // The entry with the open submenu, as wide as the menu. A submenu that closed keeps the last place.
    readonly property rect _subAnchor: _openSubmenuIndex >= 0 ? Qt.rect(_mainX, _mainY + _panelPadding + _itemOffsetY(_items, _openSubmenuIndex) - mainPanel.scrollY, _mainWidth, _rowHeight) : _lastSubAnchor
    readonly property real _subAnchorY: _subAnchor.y
    readonly property bool _subFlippedX: _boundsW > 0 && (_subAnchor.x + _subAnchor.width - Metrics.space4 + _subWidth > _boundsW - _margin)
    readonly property bool _subFlippedY: _boundsH > 0 && (_subAnchorY - _panelPadding + _subHeight > _boundsH - _margin)
    readonly property real _subX: {
        const rightX = _subAnchor.x + _subAnchor.width - Metrics.space4;
        if (_boundsW <= 0)
            return rightX;
        const raw = _subFlippedX ? _subAnchor.x - _subWidth + Metrics.space4 : rightX;
        return Math.max(_margin, Math.min(raw, _boundsW - _subWidth - _margin));
    }
    readonly property real _subY: {
        const preferred = _subAnchorY - _panelPadding;
        if (_boundsH <= 0)
            return preferred;
        const raw = _subFlippedY ? (_subAnchorY + _rowHeight + _panelPadding - _subHeight) : preferred;
        return Math.max(_margin, Math.min(raw, _boundsH - _subHeight - _margin));
    }

    function open(ax: real, ay: real, newItems) {
        // First, so that a submenu fades out at the old place.
        _closeSubmenu();
        if (newItems !== undefined && newItems !== null)
            items = newItems;
        anchorX = ax;
        anchorY = ay;
        currentIndex = -1;
        mainPanel.resetScroll();
        shown = true;
        forceActiveFocus();
    }

    // Opens the submenu of the entry `index` of an open menu, and makes that entry the current one. The keys stay in the
    // menu. An entry with no submenu, or one that is disabled, changes nothing.
    function openSubmenu(index: int) {
        if (!shown || !_isActionable(_items, index) || !_hasSubmenu(_items[index]))
            return;
        currentIndex = index;
        _openSubmenu(index, false);
    }

    function close() {
        const wasShown = shown;
        shown = false;
        currentIndex = -1;
        _openSubmenuIndex = -1;
        _submenuCurrentIndex = -1;
        _submenuFocused = false;
        if (wasShown)
            closed();
    }

    function _itemId(entry): string {
        return String(entry?.actionId ?? entry?.id ?? "");
    }

    function _itemLabel(entry): string {
        return String(entry?.label ?? entry?.text ?? "");
    }

    function _isSeparator(entry): bool {
        return entry?.separator === true;
    }

    function _isSection(entry): bool {
        return entry?.section === true;
    }

    function _isEnabled(entry): bool {
        return entry?.enabled !== false;
    }

    function _isCheckable(entry): bool {
        return entry?.checkable === true || typeof entry?.checked === "boolean";
    }

    function _isChecked(entry): bool {
        return entry?.checked === true;
    }

    function _isDanger(entry): bool {
        return entry?.danger === true;
    }

    function _hasSubmenu(entry): bool {
        return !!(entry && entry.submenu && entry.submenu.length > 0);
    }

    function _isActionable(list, index: int): bool {
        if (!list || index < 0 || index >= list.length)
            return false;
        const entry = list[index];
        return !!entry && !_isSeparator(entry) && !_isSection(entry) && _isEnabled(entry);
    }

    function _shortcutKeys(entry): var {
        const raw = entry?.keys ?? entry?.shortcut;
        if (!raw)
            return [];
        if (Array.isArray(raw) || (typeof raw !== "string" && typeof raw.length === "number"))
            return Array.from(raw).map(k => String(k)).filter(k => k !== "");
        const text = String(raw);
        if (text === "")
            return [];
        const parts = [];
        let token = "";
        for (let i = 0; i < text.length; ++i) {
            if (text[i] === "+" && token !== "") {
                parts.push(token);
                token = "";
            } else {
                token += text[i];
            }
        }
        if (token !== "")
            parts.push(token);
        return parts;
    }

    function _rowHeightFor(entry): real {
        if (_isSeparator(entry))
            return _separatorHeight;
        if (_isSection(entry))
            return _sectionHeight;
        return _rowHeight;
    }

    function _listContentHeight(list): real {
        let total = 0;
        for (let i = 0; i < list.length; ++i)
            total += _rowHeightFor(list[i]);
        return total;
    }

    function _itemOffsetY(list, index: int): real {
        let offset = 0;
        const limit = Math.min(index, list.length);
        for (let i = 0; i < limit; ++i)
            offset += _rowHeightFor(list[i]);
        return offset;
    }

    function _listHasIcons(list): bool {
        for (let i = 0; i < list.length; ++i) {
            const e = list[i];
            if (!_isSeparator(e) && !_isSection(e) && (e?.icon ?? "") !== "")
                return true;
        }
        return false;
    }

    function _listHasTrailing(list): bool {
        for (let i = 0; i < list.length; ++i) {
            const e = list[i];
            if (!_isSeparator(e) && !_isSection(e) && (_isCheckable(e) || _hasSubmenu(e)))
                return true;
        }
        return false;
    }

    function _shortcutWidth(keys): real {
        if (!keys || keys.length === 0)
            return 0;
        let total = 0;
        for (let i = 0; i < keys.length; ++i) {
            if (i > 0)
                total += Metrics.space4;
            total += Math.max(22, Math.ceil(keyMetrics.advanceWidth(keys[i])) + 14);
        }
        return total;
    }

    // The last letter of a text can go past the advance width, and the Text then needs more. This is the largest
    // value that a measurement of about 680 font families gave, not a limit of all fonts.
    readonly property int _overhang: 4

    function _measurePanelWidth(list): real {
        // advanceWidth() is a call: only this read measures again after a font change.
        const revision = _fontRevision;
        const hasIcons = _listHasIcons(list);
        const hasTrailing = _listHasTrailing(list);
        const startPad = Metrics.space10 + (hasIcons ? Metrics.iconSmall + Metrics.iconGap : 0);
        const endPad = hasTrailing ? Metrics.space10 + Metrics.iconSmall + Metrics.space8 : Metrics.space10;
        let widest = 0;
        for (let i = 0; i < list.length; ++i) {
            const e = list[i];
            if (_isSeparator(e))
                continue;
            if (_isSection(e)) {
                widest = Math.max(widest, Metrics.padRow + Math.ceil(sectionMetrics.advanceWidth(_itemLabel(e))) + _overhang + Metrics.padRow);
                continue;
            }
            const labelW = Math.ceil(labelMetrics.advanceWidth(_itemLabel(e))) + _overhang;
            const keys = _shortcutKeys(e);
            const keysW = keys.length > 0 ? Metrics.space16 + _shortcutWidth(keys) : 0;
            widest = Math.max(widest, startPad + labelW + keysW + endPad);
        }
        let w = Math.max(minWidth, Math.min(widest + 2 * _panelPadding, maxWidth));
        if (_boundsW > 0)
            w = Math.min(w, Math.max(0, _boundsW - 2 * _margin));
        return w;
    }

    function _measurePanelHeight(list): real {
        const natural = _listContentHeight(list) + 2 * _panelPadding;
        let limit = natural;
        if (maxHeight > 0)
            limit = Math.min(limit, maxHeight);
        if (_boundsH > 0)
            limit = Math.min(limit, _boundsH - 2 * _margin);
        return Math.max(0, limit);
    }

    function _firstActionable(list): int {
        for (let i = 0; i < list.length; ++i) {
            if (_isActionable(list, i))
                return i;
        }
        return -1;
    }

    function _lastActionable(list): int {
        for (let i = list.length - 1; i >= 0; --i) {
            if (_isActionable(list, i))
                return i;
        }
        return -1;
    }

    function _nextActionable(list, from: int, step: int): int {
        if (!list || list.length === 0)
            return -1;
        if (from < 0 || from >= list.length)
            return step > 0 ? _firstActionable(list) : _lastActionable(list);
        for (let count = 1; count <= list.length; ++count) {
            const candidate = (from + step * count + list.length) % list.length;
            if (_isActionable(list, candidate))
                return candidate;
        }
        return -1;
    }

    function _openSubmenu(index: int, focusFirst: bool) {
        if (!_isActionable(_items, index) || !_hasSubmenu(_items[index]))
            return;
        _openSubmenuIndex = index;
        _lastSubmenuItems = _submenuItems;
        _lastSubmenuName = _itemLabel(_items[index]);
        subPanel.resetScroll();
        _submenuFocused = focusFirst;
        _submenuCurrentIndex = focusFirst ? _firstActionable(_submenuItems) : -1;
    }

    function _closeSubmenu() {
        _openSubmenuIndex = -1;
        _submenuCurrentIndex = -1;
        _submenuFocused = false;
    }

    // The submenu of another entry closes first: the new current entry can scroll the menu.
    function _moveTo(index: int) {
        if (_openSubmenuIndex !== index)
            _closeSubmenu();
        currentIndex = index;
    }

    function _activate(entry) {
        const id = _itemId(entry);
        close();
        triggered(id, entry);
    }

    implicitWidth: _mainWidth
    implicitHeight: _mainHeight
    visible: shown || mainPanel.opacity > 0 || outsideCatcher.pressed
    focus: shown

    Component.onCompleted: {
        if (shown)
            forceActiveFocus();
    }

    // The submenu fades out at its last place, also when the menu scrolled since the submenu opened. An entry that a
    // change of the items takes away gives no place.
    on_SubAnchorChanged: {
        if (_isActionable(_items, _openSubmenuIndex) && _hasSubmenu(_items[_openSubmenuIndex]))
            _lastSubAnchor = _subAnchor;
    }

    onShownChanged: {
        if (shown) {
            currentIndex = -1;
            _closeSubmenu();
            mainPanel.resetScroll();
            forceActiveFocus();
        } else {
            _closeSubmenu();
        }
    }

    onItemsChanged: {
        const list = items && items.length !== undefined ? Array.from(items) : [];
        if (!_isActionable(list, currentIndex))
            currentIndex = -1;
        if (_openSubmenuIndex >= 0) {
            if (!_isActionable(list, _openSubmenuIndex) || !_hasSubmenu(list[_openSubmenuIndex])) {
                _closeSubmenu();
            } else {
                const sub = Array.from(list[_openSubmenuIndex].submenu);
                _lastSubmenuItems = sub;
                _lastSubmenuName = _itemLabel(list[_openSubmenuIndex]);
                if (!_isActionable(sub, _submenuCurrentIndex))
                    _submenuCurrentIndex = -1;
            }
        }
    }

    // A shortcut of the window, such as Alt+Left, does not take the keys of a submenu while the menu is open.
    Keys.onShortcutOverride: event => event.accepted = shown && (event.key === Qt.Key_Left || event.key === Qt.Key_Right)
    Keys.onPressed: event => {
        if (!root.shown)
            return;
        const openKey = LayoutMirroring.enabled ? Qt.Key_Left : Qt.Key_Right;
        const closeKey = LayoutMirroring.enabled ? Qt.Key_Right : Qt.Key_Left;
        if (event.key === Qt.Key_Down) {
            if (_submenuFocused) {
                _submenuCurrentIndex = _nextActionable(_submenuItems, _submenuCurrentIndex, 1);
            } else {
                _moveTo(_nextActionable(_items, currentIndex, 1));
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_Up) {
            if (_submenuFocused) {
                _submenuCurrentIndex = _nextActionable(_submenuItems, _submenuCurrentIndex, -1);
            } else {
                _moveTo(_nextActionable(_items, currentIndex, -1));
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_Home) {
            if (_submenuFocused) {
                _submenuCurrentIndex = _firstActionable(_submenuItems);
            } else {
                _moveTo(_firstActionable(_items));
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_End) {
            if (_submenuFocused) {
                _submenuCurrentIndex = _lastActionable(_submenuItems);
            } else {
                _moveTo(_lastActionable(_items));
            }
            event.accepted = true;
        } else if (event.key === openKey) {
            if (!_submenuFocused && _isActionable(_items, currentIndex) && _hasSubmenu(_items[currentIndex]))
                _openSubmenu(currentIndex, true);
            event.accepted = true;
        } else if (event.key === closeKey) {
            if (_openSubmenuIndex >= 0)
                _closeSubmenu();
            event.accepted = true;
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
            // A held key that opens a submenu must not start its first entry.
            if (event.isAutoRepeat) {
                event.accepted = true;
                return;
            }
            if (_submenuFocused) {
                if (_isActionable(_submenuItems, _submenuCurrentIndex))
                    _activate(_submenuItems[_submenuCurrentIndex]);
            } else if (_isActionable(_items, currentIndex)) {
                if (_hasSubmenu(_items[currentIndex]))
                    _openSubmenu(currentIndex, true);
                else
                    _activate(_items[currentIndex]);
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_Escape) {
            if (!event.isAutoRepeat)
                close();
            event.accepted = true;
        }
    }

    // Counts the font changes of the three metrics.
    property int _fontRevision: 0

    FontMetrics {
        id: labelMetrics

        onFontChanged: root._fontRevision++
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textBody
        font.weight: Metrics.weightBody
    }

    FontMetrics {
        id: sectionMetrics

        onFontChanged: root._fontRevision++
        font.family: Metrics.fontUi
        font.pixelSize: Metrics.textCaption
        font.weight: Metrics.weightStrong
    }

    FontMetrics {
        id: keyMetrics

        onFontChanged: root._fontRevision++
        font.family: Metrics.fontMono
        font.pixelSize: Metrics.textCaption
        font.weight: Metrics.weightBody
    }

    // Transparent outside-click catcher covering the bounding container while the menu is open.
    MouseArea {
        id: outsideCatcher

        objectName: "outsideCatcher"
        // A DragHandler below must not take the press.
        preventStealing: true
        width: root._boundsW
        height: root._boundsH
        // An item that hides during its press does not get the grab. The press then also goes to the handlers below, for
        // example to a TapHandler that starts an app.
        visible: (root.shown || pressed) && root.dismissOnOutsideClick && root._boundsW > 0 && root._boundsH > 0
        acceptedButtons: Qt.AllButtons
        // A right-click also goes to the item below, so that its menu opens at the new place.
        onPressed: mouse => {
            root.close();
            // A press that is not accepted releases each button of the area with no signal, so only a right button
            // alone goes below.
            mouse.accepted = pressedButtons !== Qt.RightButton;
        }
    }

    component Panel: MenuPanel.Ground {
        id: panel

        property var entries: []
        property int activeIndex: -1
        property bool panelShown: false
        property bool allowSubmenu: false
        property string menuName
        readonly property real scrollY: flick.contentY
        readonly property bool scrollable: flick.contentHeight > flick.height

        signal itemHovered(int index)
        signal itemClicked(int index)

        function resetScroll() {
            flick.contentY = 0;
        }

        readonly property bool _hasIcons: root._listHasIcons(entries)
        readonly property bool _hasTrailing: root._listHasTrailing(entries)

        opacity: panelShown ? 1 : 0
        scale: panelShown ? 1 : 0.94
        visible: panelShown || opacity > 0
        enabled: panelShown

        Accessible.role: Accessible.PopupMenu
        Accessible.name: panel.menuName

        Behavior on opacity {
            enabled: !Motion.reduced

            Fade {
                duration: Motion.fadeFast
            }
        }

        Behavior on scale {
            enabled: !Motion.reduced

            FlowSpring {
                epsilon: 0.002
            }
        }

        onActiveIndexChanged: {
            if (activeIndex < 0 || activeIndex >= entries.length)
                return;
            if (flick.height <= 0 || flick.contentHeight <= flick.height)
                return;
            const maxScroll = Math.max(0, flick.contentHeight - flick.height);
            const top = root._itemOffsetY(entries, activeIndex);
            const bottom = top + root._rowHeightFor(entries[activeIndex]);
            if (top < flick.contentY)
                flick.contentY = Math.max(0, Math.min(top, maxScroll));
            else if (bottom > flick.contentY + flick.height)
                flick.contentY = Math.max(0, Math.min(bottom - flick.height, maxScroll));
        }

        // Consume pointer and wheel input over the panel surface, padding, disabled items,
        // separators, and section headers so clicks never fall through to outsideCatcher.
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            acceptedButtons: Qt.AllButtons
            hoverEnabled: true
            onPressed: mouse => {
                mouse.accepted = true;
            }
            onWheel: wheel => {
                wheel.accepted = true;
            }
        }

        Flickable {
            id: flick

            objectName: "menuFlick"
            anchors.fill: parent
            anchors.margins: root._panelPadding
            clip: true
            contentWidth: width
            contentHeight: column.implicitHeight
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds

            T.ScrollIndicator.vertical: MenuPanel.Indicator {}

            Column {
                id: column

                width: flick.width

                Repeater {
                    model: panel.entries

                    Item {
                        id: rowBox

                        required property int index
                        required property var modelData
                        readonly property bool isSep: root._isSeparator(modelData)
                        readonly property bool isSec: root._isSection(modelData)
                        readonly property bool isAction: !isSep && !isSec

                        width: column.width
                        height: root._rowHeightFor(modelData)

                        // Separator line.
                        MenuDivider {
                            objectName: "menuSeparator"
                            visible: rowBox.isSep
                            anchors.fill: parent
                        }

                        // Section header.
                        Text {
                            objectName: "menuSection"
                            visible: rowBox.isSec
                            anchors.fill: parent
                            leftPadding: Metrics.padRow
                            rightPadding: Metrics.padRow
                            bottomPadding: Metrics.space4
                            verticalAlignment: Text.AlignBottom
                            text: rowBox.isSec ? root._itemLabel(rowBox.modelData) : ""
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            color: Theme.muted
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textCaption
                            font.weight: Metrics.weightStrong

                            Accessible.role: Accessible.Heading
                            Accessible.name: text
                        }

                        // Action item.
                        T.AbstractButton {
                            id: btn

                            readonly property int itemIndex: rowBox.index
                            readonly property var entry: rowBox.modelData
                            readonly property bool itemEnabled: root._isEnabled(entry)
                            readonly property bool isCheckable: root._isCheckable(entry)
                            readonly property bool isChecked: root._isChecked(entry)
                            readonly property bool isDanger: root._isDanger(entry)
                            readonly property bool hasSub: panel.allowSubmenu && root._hasSubmenu(entry)
                            readonly property bool isCurrent: itemIndex === panel.activeIndex
                            readonly property var keys: root._shortcutKeys(entry)
                            readonly property color labelColor: isDanger ? Theme.danger : isChecked ? Theme.accent : Theme.text
                            readonly property color iconColor: isDanger ? Theme.danger : isChecked ? Theme.accent : Theme.muted

                            objectName: "menuItem"
                            visible: rowBox.isAction
                            anchors.fill: parent
                            enabled: itemEnabled
                            hoverEnabled: true
                            focusPolicy: Qt.NoFocus
                            text: rowBox.isAction ? root._itemLabel(entry) : ""
                            onHoveredChanged: if (hovered && itemEnabled)
                                panel.itemHovered(itemIndex)
                            onClicked: if (itemEnabled)
                                panel.itemClicked(itemIndex)

                            Accessible.role: Accessible.MenuItem
                            Accessible.name: text
                            Accessible.description: hasSub ? qsTr("Submenu") : keys.join("+")
                            Accessible.checkable: isCheckable
                            Accessible.checked: isChecked
                            Accessible.focused: isCurrent

                            background: MenuEntry.Plate {
                                current: btn.isCurrent
                                danger: btn.isDanger
                            }

                            contentItem: Item {
                                opacity: btn.itemEnabled ? 1 : Theme.disabled

                                Icon {
                                    id: leadingIcon

                                    anchors.left: parent.left
                                    anchors.leftMargin: Metrics.space10
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: (btn.entry?.icon ?? "") !== ""
                                    name: btn.entry?.icon ?? ""
                                    size: Metrics.iconSmall
                                    color: btn.iconColor
                                }

                                Text {
                                    id: itemLabel

                                    anchors.left: parent.left
                                    anchors.leftMargin: Metrics.space10 + (panel._hasIcons ? Metrics.iconSmall + Metrics.iconGap : 0)
                                    anchors.right: trailingRow.left
                                    anchors.rightMargin: (btn.keys.length > 0 || panel._hasTrailing) ? Metrics.space8 : 0
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: btn.text
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    color: btn.labelColor
                                    font.family: Metrics.fontUi
                                    font.pixelSize: Metrics.textBody
                                    font.weight: Metrics.weightBody
                                }

                                Row {
                                    id: trailingRow

                                    anchors.right: parent.right
                                    anchors.rightMargin: Metrics.space10
                                    anchors.verticalCenter: parent.verticalCenter
                                    spacing: Metrics.space8

                                    MenuEntry.KeyRow {
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: btn.keys.length > 0
                                        keys: btn.keys
                                    }

                                    Item {
                                        visible: panel._hasTrailing
                                        width: Metrics.iconSmall
                                        height: Metrics.iconSmall
                                        anchors.verticalCenter: parent.verticalCenter

                                        Icon {
                                            anchors.centerIn: parent
                                            visible: btn.isCheckable && !btn.hasSub
                                            name: "check"
                                            size: Metrics.iconSmall
                                            color: Theme.accent
                                            opacity: btn.isChecked ? 1 : 0

                                            Behavior on opacity {
                                                enabled: !Motion.reduced

                                                Fade {}
                                            }
                                        }

                                        Icon {
                                            anchors.centerIn: parent
                                            visible: btn.hasSub
                                            name: "chevronRight"
                                            size: Metrics.iconSmall
                                            color: Theme.muted
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Panel {
        id: mainPanel

        objectName: "menuPanel"
        x: root._mainX
        y: root._mainY
        width: root._mainWidth
        height: root._mainHeight
        entries: root._items
        activeIndex: root.currentIndex
        panelShown: root.shown
        allowSubmenu: true
        menuName: root.accessibleName
        transformOrigin: root._mainFlippedY ? (root._mainFlippedX ? Item.BottomRight : Item.BottomLeft) : (root._mainFlippedX ? Item.TopRight : Item.TopLeft)

        onItemHovered: index => {
            // Before the new current entry can scroll the menu.
            if (!root._hasSubmenu(root._items[index]))
                root._closeSubmenu();
            root.currentIndex = index;
            root._submenuFocused = false;
            if (root._hasSubmenu(root._items[index])) {
                if (root._openSubmenuIndex !== index)
                    root._openSubmenu(index, false);
                else
                    root._submenuCurrentIndex = -1;
            }
        }

        onItemClicked: index => {
            const entry = root._items[index];
            if (root._hasSubmenu(entry)) {
                root.currentIndex = index;
                root._openSubmenu(index, true);
            } else {
                root._activate(entry);
            }
        }
    }

    Panel {
        id: subPanel

        objectName: "submenuPanel"
        parent: root.submenuHost ?? root
        x: root.submenuHost ? 0 : root._subX
        y: root.submenuHost ? 0 : root._subY
        width: root._subWidth
        height: root._subHeight
        entries: root._renderedSubmenuItems
        activeIndex: root._submenuCurrentIndex
        panelShown: root._submenuShown
        allowSubmenu: false
        menuName: root._openSubmenuIndex >= 0 ? root._itemLabel(root._items[root._openSubmenuIndex]) : root._lastSubmenuName
        transformOrigin: root.submenuHost ? Item.TopLeft : root._subFlippedY ? (root._subFlippedX ? Item.BottomRight : Item.BottomLeft) : (root._subFlippedX ? Item.TopRight : Item.TopLeft)

        onVisibleChanged: {
            if (!visible && !root._submenuShown) {
                root._lastSubmenuItems = [];
                root._lastSubmenuName = "";
            }
        }

        onItemHovered: index => {
            root._submenuFocused = true;
            root._submenuCurrentIndex = index;
        }

        onItemClicked: index => {
            root._activate(root._submenuItems[index]);
        }
    }
}

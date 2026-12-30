// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

// The fill shows the value. After a click away from the handle, the fill moves on the flow spring.
// During a drag, the fill follows the pointer.
//
// The number of the value is at the right of the track, in the mono font. `suffix` is the unit, for
// example "px". A "%" has no gap before it, unless the locale writes one. `decimals` is the number of
// digits after the decimal point. For other text, set `format` to a function that gets the value and
// returns the text. This text shows with no unit after it. When it is only a number in another scale,
// set `formatIsNumber`, and `suffix` shows after it as after each number. Set `valueVisible` to false
// for a slider that has its value in a different location. A vertical slider does not show the number.
//
// In a SettingGroup, all the sliders keep the room of the widest value. Thus their tracks line up.
T.Slider {
    id: control

    property string suffix
    property int decimals: 0
    property var format: null
    property bool formatIsNumber: false
    property bool valueVisible: true

    // Qt calls these two for the actions of a screen reader. Its own step changes the value and sends no
    // `moved`. A handler of `Accessible.increaseAction` or `Accessible.decreaseAction` replaces them.
    function accessibleIncreaseAction(): void {
        _step(true);
    }

    function accessibleDecreaseAction(): void {
        _step(false);
    }

    function _step(up: bool): void {
        const old = value;
        if (!enabled)
            return;
        if (up)
            increase();
        else
            decrease();
        if (value !== old)
            moved();
    }

    function _text(number) {
        if (format)
            return format(number);

        return Number(number).toLocaleString(locale, "f", decimals);
    }

    readonly property real _unitGap: Metrics.unitGap(suffix, locale.name)

    readonly property bool _shown: valueVisible && horizontal
    readonly property bool _hasUnit: suffix !== "" && (!format || formatIsNumber)

    // The fill shows at each value above the lowest one, and the grip is on it at each of these values.
    readonly property bool _filled: position > 0

    // The length of the fill, from the side of the lowest value. The fill and the grip both take their
    // place from it. They keep their limits when the spring moves past its target.
    property real _length: position * availableWidth

    Behavior on _length {
        enabled: !control.pressed

        FlowSpring {}
    }

    // The width of the number and the unit, and the gap between them and the track.
    readonly property real implicitReadoutWidth: _shown ? Math.max(low.implicitWidth, high.implicitWidth) + (_hasUnit ? unit.implicitWidth + _unitGap : 0) + Metrics.space12 : 0
    readonly property real _readout: _shown ? Math.max(implicitReadoutWidth, _group?.readoutWidth ?? 0) : 0

    // The group that has this slider, at any depth.
    readonly property SettingGroup _group: {
        let item = parent;
        while (item && !(item instanceof SettingGroup))
            item = item.parent;
        return item;
    }
    property SettingGroup _joined: null

    function _join(group) {
        if (_joined === group)
            return;
        if (_joined)
            _joined.sliders = Array.from(_joined.sliders).filter(slider => slider !== control);
        _joined = group;
        if (group)
            group.sliders = Array.from(group.sliders).concat([control]);
    }

    on_GroupChanged: _join(_group)
    Component.onCompleted: _join(_group)
    Component.onDestruction: _join(null)

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitHandleWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitHandleHeight + topPadding + bottomPadding)
    opacity: Theme.disabledOpacity(control)
    rightInset: mirrored ? 0 : _readout
    rightPadding: mirrored ? 0 : _readout
    leftInset: mirrored ? _readout : 0
    leftPadding: mirrored ? _readout : 0
    font.family: Metrics.fontMono
    font.pixelSize: Metrics.textBody
    font.weight: Metrics.weightBody

    // The two ends of the range. The wider one gives the width of the number, so the track keeps
    // one width for all the values.
    Text {
        id: low

        visible: false
        font: control.font
        text: control._text(control.from)
    }

    Text {
        id: high

        visible: false
        font: control.font
        text: control._text(control.to)
    }

    Row {
        x: control.mirrored ? 0 : control.width - width
        anchors.verticalCenter: parent.verticalCenter
        visible: control.valueVisible && control.horizontal
        spacing: control._unitGap

        Text {
            width: Math.max(low.implicitWidth, high.implicitWidth)
            horizontalAlignment: Text.AlignRight
            text: control._text(control.value)
            color: Theme.text
            font: control.font
        }

        Text {
            id: unit

            visible: control._hasUnit
            text: control.suffix
            textFormat: Text.PlainText
            color: Theme.muted
            font: control.font
        }
    }

    background: Rectangle {
        implicitWidth: 190
        implicitHeight: 22
        radius: Metrics.radiusControl - 2
        color: Theme.track

        Rectangle {
            x: control.mirrored ? parent.width - width : 0
            // The least width has room for the grip.
            width: Math.max(parent.radius * 2, 12, Math.min(parent.width, control._length))
            height: parent.height
            radius: parent.radius
            color: Theme.accent
            visible: control._filled
        }

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.enabled && control.hovered ? Theme.hover : "transparent"

            Behavior on color {
                Tint {}
            }
        }

        FocusRing {
            target: control
            around: parent.radius
        }
    }

    handle: Rectangle {
        // The distance from the side of the lowest value.
        readonly property real _from: Math.max(4, Math.min(control.availableWidth - 8, control._length - 8))

        x: control.leftPadding + (control.mirrored ? control.availableWidth - width - _from : _from)
        y: control.topPadding + (control.availableHeight - height) / 2
        implicitWidth: 4
        implicitHeight: 12
        radius: 2
        color: control._filled ? Theme.ink : Theme.text
    }
}

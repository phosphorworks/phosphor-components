// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T
import QtQuick.Window
import Phosphor.Design
import Phosphor.Style as Style

// The dialog that changes the curve of an animation: an easing curve or a spring. The graph is the largest part, and
// the presets are small pictures of curves.
//
// The dialog takes the curve when it opens, and changes nothing itself. Apply sends `applied` with the curve as text
// (see Curves), and also `curveApplied` or `springApplied`. Apply with no change only closes the dialog, unless the
// setting has no curve of its own (see `unset`).
//
//   CurveDialog {
//       id: dialog
//       overlayParent: page.T.Overlay.overlay
//       title: qsTr("Curve for tabs")
//       onApplied: curve => page.tabCurve = curve
//   }
//   PushButton { text: Curves.label(page.tabCurve); onClicked: dialog.openCurve(page.tabCurve) }
//
// A value that no control offers shows as it is. Parts that an app does not have are off:
//
//   canSpring     false for an app whose curves are no springs
//   hasDuration   true for an app that has no row for the duration of its own. Apply then also sends
//                 `durationApplied`, when the user changed it.
//   unset         true while the setting has no curve of its own, and the dialog shows an inherited or a default one.
//                 Apply then sends this curve also with no change.
//   animations    an object with `addUserPreset(name, profile)`, which gives "Save as preset". It can also have
//                 springOmegaMin, springOmegaMax, springZetaMin and springZetaMax, the limits of the sliders.
//   userPresets   the curves of the user, a list of { name, curve, duration }. `curve` is a text as `applied` sends it.
//                 With `hasDuration`, an easing curve also sets its `duration`, in milliseconds, if it has one. They
//                 show below the included presets. The list can change while the dialog is open.
T.Popup {
    id: root

    property QtObject animations: null
    property bool canSpring: true
    property bool hasDuration: false
    property bool unset: false
    property var userPresets: []

    property string eventLabel: ""
    property string title: eventLabel.length > 0 ? qsTr("Curve for %1", "title of a dialog").arg(eventLabel) : qsTr("Curve", "title of a dialog")
    property int timingMode: Curves.timingModeEasing
    property string easingCurve: Curves.defaultEasingCurve
    property real springOmega: Curves.defaultSpringOmega
    property real springZeta: Curves.defaultSpringZeta
    // In milliseconds. It is the speed of the preview, and a saved preset gets it.
    property int duration: Curves.defaultDurationMs

    // The item that the dialog is over, and the item whose window stops its page stepping meanwhile.
    property Item overlayParent: null
    property Item hostItem: null
    // The item that gets the focus afterwards. The default is the item that had it before.
    property Item focusReturnItem: null
    property Item fallbackFocusItem: null

    signal applied(string curve)
    signal curveApplied(string curve)
    signal springApplied(real omega, real zeta)
    signal durationApplied(int duration)

    // The state while the dialog is open.
    property bool _spring: false
    property string _curve: Curves.defaultEasingCurve
    property real _omega: Curves.defaultSpringOmega
    property real _zeta: Curves.defaultSpringZeta
    property int _duration: Curves.defaultDurationMs
    property string _loaded: ""
    property bool _savingPreset: false
    property Item _focusReturn: null
    property QtObject _holder: null
    // The limits of the sliders. A value outside of them from a file makes them larger.
    property real _omegaMin: 1
    property real _omegaMax: 40
    property real _zetaMin: 0.1
    property real _zetaMax: 4
    property int _durationMin: 50
    property int _durationMax: 2000

    readonly property var _parts: Curves.parseEasing(_curve)
    readonly property var _style: Curves.findStyle(_curve)
    readonly property var _offered: Curves.easingStyles.filter(style => style.offered)
    readonly property real _springSeconds: 1.3 * Curves.springSettleTime(_omega, _zeta)
    readonly property bool _canSave: typeof animations?.addUserPreset === "function"
    readonly property Item _host: overlayParent ?? parent
    // The curves of the user that are of the type that shows. One that Curves cannot read is not there.
    readonly property var _mine: {
        const found = [];
        for (const entry of Array.from(userPresets ?? [])) {
            const curve = entry?.curve;
            if (typeof curve !== "string" || (_spring ? !canSpring || !Curves.isSpring(curve) : !Curves.isEasing(curve)))
                continue;
            found.push({
                "text": String(entry.name ?? ""),
                "curve": curve,
                "duration": Math.min(Math.round(Number(entry.duration ?? 0)), 2147483647),
                "spring": _spring ? Curves.parseSpring(curve) : null,
                "parts": _spring ? null : Curves.parseEasing(curve)
            });
        }
        return found;
    }
    on_MineChanged: if (visible)
        _markPreset()

    // Opens the dialog for a curve as text.
    function openCurve(curve: string): void {
        if (Curves.isSpring(curve)) {
            const spring = Curves.parseSpring(curve);
            timingMode = Curves.timingModeSpring;
            springOmega = spring.omega;
            springZeta = spring.zeta;
        } else {
            timingMode = Curves.timingModeEasing;
            easingCurve = curve;
        }
        if (visible)
            _load();
        else
            open();
    }

    function _load(): void {
        _savingPreset = false;
        _spring = timingMode === Curves.timingModeSpring;
        // The limits first: a slider cuts a value that is outside of them.
        _omegaMin = Math.min(animations?.springOmegaMin ?? 1, springOmega);
        _omegaMax = Math.max(animations?.springOmegaMax ?? 40, springOmega);
        _zetaMin = Math.min(animations?.springZetaMin ?? 0.1, springZeta);
        _zetaMax = Math.max(animations?.springZetaMax ?? 4, springZeta);
        _durationMin = Math.min(50, duration);
        _durationMax = Math.max(2000, duration);
        _omega = springOmega;
        _zeta = springZeta;
        _duration = duration;
        _curve = Curves.isEasing(easingCurve) ? easingCurve : Curves.defaultEasingCurve;
        // A text that Curves cannot read shows as the default curve, which is not the value of the setting.
        _loaded = unset || (!_spring && !Curves.isEasing(easingCurve)) ? "" : _key();
        _showCurve();
        bodyFlickable.contentY = 0;
    }

    // Equal for two curves that are the same, also when their texts are not.
    function _key(): string {
        return _spring ? Curves.springText(_omega, _zeta) : JSON.stringify(_parts);
    }

    // The graph and the presets take the curve that did not come from them.
    function _showCurve(): void {
        if (_parts.family === "bezier") {
            graph.x1 = _parts.x1;
            graph.y1 = _parts.y1;
            graph.x2 = _parts.x2;
            graph.y2 = _parts.y2;
        }
        graph.fit();
        _markPreset();
        preview.replay();
    }

    function _isCurve(entry: var): bool {
        if (!entry)
            return false;
        if (_spring)
            return Math.abs(entry.spring.omega - _omega) < 0.005 && Math.abs(entry.spring.zeta - _zeta) < 0.005;
        return Curves.easingText(entry.parts) === Curves.easingText(_parts);
    }

    // Marks one preset. An included one comes first when it is the same curve. An elastic curve of the user also has the
    // style of an included one, with other numbers.
    function _markPreset(): void {
        const style = _offered.findIndex(candidate => candidate.key === Curves.easingStyles[_style.style]?.key);
        const spring = Curves.findSpringPreset(_omega, _zeta);
        const included = _spring ? spring >= 0 : style >= 0 && _offered[style][_style.direction] === Curves.easingText(_parts);
        let mine = -1;
        // Two entries can have the same curve: the one that the user picked keeps the mark.
        if (!included)
            mine = _isCurve(_mine[userStrip.current]) ? userStrip.current : _mine.findIndex(entry => _isCurve(entry));
        userStrip.current = mine;
        easingPresets.current = !_spring && mine >= 0 ? -1 : style;
        springPresets.current = spring;
    }

    function _pickMine(entry: var): void {
        // A spring has no duration, so no row shows one.
        if (hasDuration && !_spring && entry.duration > 0) {
            _durationMin = Math.min(_durationMin, entry.duration);
            _durationMax = Math.max(_durationMax, entry.duration);
            _duration = entry.duration;
        }
        if (!_spring) {
            _setCurve(entry.curve);
            return;
        }
        // The limits first: a slider cuts a value that is outside of them.
        _omegaMin = Math.min(_omegaMin, entry.spring.omega);
        _omegaMax = Math.max(_omegaMax, entry.spring.omega);
        _zetaMin = Math.min(_zetaMin, entry.spring.zeta);
        _zetaMax = Math.max(_zetaMax, entry.spring.zeta);
        _setSpring(entry.spring.omega, entry.spring.zeta);
    }

    function _setCurve(curve: string): void {
        _curve = curve;
        _showCurve();
    }

    // Elastic curves and bounces have more numbers, and a change of one keeps the others.
    function _setParts(change: var): void {
        _setCurve(Curves.easingText(Object.assign({}, _parts, change)));
    }

    function _setSpring(omega: real, zeta: real): void {
        _omega = omega;
        _zeta = zeta;
        _showCurve();
    }

    function _apply(): void {
        if (!opened)
            return;
        if (_key() !== _loaded) {
            applied(_spring ? Curves.springText(_omega, _zeta) : _curve);
            if (_spring)
                springApplied(_omega, _zeta);
            else
                curveApplied(_curve);
        }
        if (_duration !== duration)
            durationApplied(_duration);
        close();
    }

    function _savePreset(byKey: bool): void {
        const name = presetName.text.trim();
        if (!opened || !_savingPreset || name.length === 0)
            return;
        const profile = {
            "curve": _spring ? Curves.springText(_omega, _zeta) : _curve
        };
        if (!_spring)
            profile.duration = _duration;
        if (animations.addUserPreset(name, profile))
            _stopSaving(byKey);
    }

    // A user who works with the keys continues to see the place of the focus.
    function _stopSaving(byKey: bool): void {
        _savingPreset = false;
        card.forceActiveFocus(byKey ? Qt.TabFocusReason : Qt.OtherFocusReason);
    }

    function _canTakeFocus(item: Item): bool {
        return item !== null && item.parent !== null && item.Window.window !== null && item.visible && item.enabled;
    }

    // The window of the page does not step to another page meanwhile.
    function _holdPage(held: bool): void {
        if (typeof _holder?.releaseHistoryInput === "function")
            _holder.releaseHistoryInput(root);
        const item = hostItem ?? _host;
        _holder = held && item ? item.Window.window : null;
        if (typeof _holder?.holdHistoryInput === "function")
            _holder.holdHistoryInput(root);
    }

    objectName: "curveDialog"
    modal: true
    dim: true
    focus: true
    padding: 0
    margins: Metrics.space8
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
    anchors.centerIn: parent
    width: Math.min(600, _host && _host.width > 0 ? Math.max(0, _host.width - 2 * margins) : 600)
    height: Math.min(card.implicitHeight, _host && _host.height > 0 ? Math.max(0, _host.height - 2 * margins) : card.implicitHeight)

    Binding {
        target: root
        property: "parent"
        value: root.overlayParent
        when: root.overlayParent !== null
        restoreMode: Binding.RestoreNone
    }

    onVisibleChanged: _holdPage(visible)
    Component.onDestruction: _holdPage(false)

    onAboutToShow: {
        _focusReturn = focusReturnItem ?? card.Window.activeFocusItem;
        _load();
    }
    onOpened: card.forceActiveFocus()
    onClosed: {
        const target = [_focusReturn, fallbackFocusItem].find(item => _canTakeFocus(item));
        _focusReturn = null;
        focusReturnItem = null;
        _savingPreset = false;
        target?.forceActiveFocus(Qt.OtherFocusReason);
    }

    background: Item {}

    T.Overlay.modal: Rectangle {
        color: Theme.shade
    }

    contentItem: DialogCard {
        id: card

        objectName: "curveDialogCard"
        width: root.width
        title: root.title
        acceptText: qsTr("Apply")
        rejectText: qsTr("Cancel")
        onAccepted: root._apply()
        onRejected: root.close()

        titleTools: Segmented {
            // Segmented sets its own value at a click, which ends a plain binding.
            Binding on value {
                value: root._spring
                restoreMode: Binding.RestoreNone
            }

            objectName: "curveType"
            visible: root.canSpring || root._spring
            label: qsTr("Curve type")
            options: [
                {
                    "value": false,
                    "text": qsTr("Easing")
                },
                {
                    "value": true,
                    "text": qsTr("Spring")
                }
            ]
            onPicked: value => {
                if (value === root._spring)
                    return;
                root._spring = value;
                root._showCurve();
            }
        }

        tools: Row {
            spacing: Metrics.space6
            visible: root._canSave

            PushButton {
                objectName: "saveAsPresetButton"
                anchors.verticalCenter: parent.verticalCenter
                visible: !root._savingPreset
                flat: true
                text: qsTr("Save as preset")
                onClicked: {
                    root._savingPreset = true;
                    presetName.text = "";
                    presetName.forceActiveFocus();
                }
            }

            InputField {
                id: presetName

                objectName: "presetNameField"
                anchors.verticalCenter: parent.verticalCenter
                visible: root._savingPreset
                width: 180
                placeholderText: qsTr("Preset name")
                Accessible.name: qsTr("Preset name")
                Keys.onPressed: event => {
                    const isReturn = event.key === Qt.Key_Return || event.key === Qt.Key_Enter;
                    event.accepted = isReturn || event.key === Qt.Key_Escape;
                    if (!event.accepted || event.isAutoRepeat)
                        return;
                    if (isReturn)
                        root._savePreset(true);
                    else
                        root._stopSaving(true);
                }
            }

            IconButton {
                id: confirmPreset

                objectName: "confirmPresetButton"
                anchors.verticalCenter: parent.verticalCenter
                visible: root._savingPreset
                enabled: presetName.text.trim().length > 0
                iconName: "check"
                text: qsTr("Save preset")
                onClicked: root._savePreset(confirmPreset.visualFocus)
            }

            IconButton {
                id: cancelPreset

                objectName: "cancelPresetButton"
                anchors.verticalCenter: parent.verticalCenter
                visible: root._savingPreset
                iconName: "close"
                text: qsTr("Do not save the preset")
                onClicked: root._stopSaving(cancelPreset.visualFocus)
            }
        }

        Flickable {
            id: bodyFlickable

            objectName: "curveDialogBody"
            width: parent.width
            // The title and the buttons stay on the screen in a low window. The field for the name can take a line of
            // its own.
            height: root._host && root._host.height > 0 ? Math.min(body.implicitHeight, Math.max(80, root._host.height - 2 * root.margins - (root._savingPreset ? 184 : 160))) : body.implicitHeight
            contentWidth: width
            contentHeight: body.implicitHeight
            flickableDirection: Flickable.VerticalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: contentHeight > height

            T.ScrollIndicator.vertical: Style.ScrollIndicator {}

            Column {
                id: body

                width: bodyFlickable.width
                spacing: Metrics.gapLoose

                CurveEditor {
                    id: graph

                    // The graph shows all of the curve. A drag does not change the limits below the pointer.
                    function fit(): void {
                        let least = root._spring ? -0.1 : -0.25;
                        let most = root._spring ? 1.3 : 1.5;
                        if (!root._spring && root._parts.family === "bezier") {
                            least = Math.min(least, y1, y2);
                            most = Math.max(most, y1, y2);
                        } else {
                            for (let i = 0; i <= 96; ++i) {
                                const value = preview.at(i / 96);
                                least = Math.min(least, value);
                                most = Math.max(most, value);
                            }
                        }
                        low = least;
                        high = most;
                    }

                    objectName: "curveGraph"
                    // The limits of PhosphorAnimation.
                    least: -1
                    most: 2
                    width: parent.width
                    height: 232
                    samples: root._spring ? time => Curves.springAt(root._omega, root._zeta, time * root._springSeconds) : root._parts.family === "bezier" ? null : time => Curves.easingAt(root._curve, time)
                    onEdited: {
                        root._curve = Curves.easingText({
                            "family": "bezier",
                            "x1": x1,
                            "y1": y1,
                            "x2": x2,
                            "y2": y2
                        });
                        root._markPreset();
                        preview.replay();
                    }
                    onEditFinished: fit()

                    TapHandler {
                        onTapped: preview.replay()
                    }
                }

                // The value of the curve as text, and a box that shows the motion.
                Item {
                    id: preview

                    property real time: 1

                    function at(progress: real): real {
                        return root._spring ? Curves.springAt(root._omega, root._zeta, progress * root._springSeconds) : Curves.easingAt(root._curve, progress);
                    }

                    function replay(): void {
                        if (Motion.reduced || !root.visible) {
                            motion.stop();
                            time = 1;
                        } else {
                            motion.restart();
                        }
                    }

                    objectName: "curvePreview"
                    width: parent.width
                    height: Metrics.space20

                    NumberAnimation {
                        id: motion

                        target: preview
                        property: "time"
                        from: 0
                        to: 1
                        duration: root._spring ? Math.round(1000 * root._springSeconds) : Math.max(50, root._duration)
                    }

                    Connections {
                        target: root

                        function onVisibleChanged(): void {
                            if (!root.visible)
                                motion.stop();
                        }
                    }

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - formula.width - Metrics.space16
                        height: Metrics.space4
                        radius: height / 2
                        color: Theme.track

                        // The way has room for a curve that goes past its end.
                        Rectangle {
                            objectName: "curvePreviewBox"
                            x: {
                                const value = preview.time >= 1 ? 1 : preview.at(preview.time);
                                return (parent.width - width) * Math.min(1, Math.max(0, (value - graph.low) / (graph.high - graph.low)));
                            }
                            anchors.verticalCenter: parent.verticalCenter
                            width: Metrics.space16
                            height: Metrics.space16
                            radius: Metrics.radiusInner
                            color: Theme.accent
                        }
                    }

                    Text {
                        id: formula

                        objectName: "curveFormula"
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        textFormat: Text.PlainText
                        text: {
                            const parts = root._parts;
                            if (root._spring)
                                return "spring(%1, %2)".arg(root._omega.toFixed(1)).arg(root._zeta.toFixed(2));
                            if (parts.family === "elastic")
                                return "elastic-%1(%2, %3)".arg(parts.direction).arg(parts.amplitude.toFixed(2)).arg(parts.period.toFixed(2));
                            if (parts.family === "bounce")
                                return "bounce-%1(%2, %3)".arg(parts.direction).arg(parts.amplitude.toFixed(2)).arg(parts.bounces);
                            return "cubic-bezier(%1, %2, %3, %4)".arg(parts.x1.toFixed(2)).arg(parts.y1.toFixed(2)).arg(parts.x2.toFixed(2)).arg(parts.y2.toFixed(2));
                        }
                        color: Theme.muted
                        font.family: Metrics.fontMono
                        font.pixelSize: Metrics.textLabel
                        font.weight: Metrics.weightBody
                    }

                    TapHandler {
                        onTapped: preview.replay()
                    }
                }

                // The presets can be wider than a small window.
                Flickable {
                    width: parent.width
                    height: strips.height
                    contentWidth: strips.width
                    contentHeight: height
                    flickableDirection: Flickable.HorizontalFlick
                    boundsBehavior: Flickable.StopAtBounds
                    clip: contentWidth > width

                    Item {
                        id: strips

                        width: root._spring ? springPresets.width : easingPresets.width
                        height: root._spring ? springPresets.height : easingPresets.height

                        PickerStrip {
                            id: easingPresets

                            objectName: "easingPresets"
                            visible: !root._spring
                            label: qsTr("Preset")
                            model: root._offered
                            onPicked: index => root._setCurve(root._offered[index][root._style.direction || "out"])

                            delegate: CurveEditor {
                                readonly property string _out: parent.modelData.out
                                readonly property var _shape: Curves.parseEasing(_out)

                                width: 62
                                height: 40
                                plain: true
                                low: -0.3
                                high: 1.4
                                color: parent.selected ? Theme.accent : Theme.muted
                                samples: _shape.family === "bezier" ? null : time => Curves.easingAt(_out, time)
                                x1: _shape.x1 ?? 0
                                y1: _shape.y1 ?? 0
                                x2: _shape.x2 ?? 1
                                y2: _shape.y2 ?? 1
                            }
                        }

                        PickerStrip {
                            id: springPresets

                            objectName: "springPresets"
                            visible: root._spring
                            label: qsTr("Preset")
                            model: Curves.springPresets
                            onPicked: index => root._setSpring(Curves.springPresets[index].omega, Curves.springPresets[index].zeta)

                            delegate: CurveEditor {
                                readonly property var _preset: parent.modelData

                                width: 96
                                height: 40
                                plain: true
                                low: -0.3
                                high: 1.4
                                color: parent.selected ? Theme.accent : Theme.muted
                                samples: time => Curves.springAt(_preset.omega, _preset.zeta, time * 1.1)
                            }
                        }
                    }
                }

                // The curves that the user saved.
                Column {
                    objectName: "userPresetGroup"
                    visible: root._mine.length > 0
                    width: parent.width
                    spacing: Metrics.space8

                    Text {
                        textFormat: Text.PlainText
                        text: userStrip.label
                        color: Theme.muted
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textLabel
                        font.weight: Metrics.weightBody
                    }

                    PickerStrip {
                        id: userStrip

                        objectName: "userPresets"
                        width: parent.width
                        label: qsTr("Mine", "the presets of the user")
                        captionWidth: 96
                        model: root._mine
                        onPicked: index => root._pickMine(root._mine[index])

                        delegate: CurveEditor {
                            id: userPicture

                            readonly property var _entry: parent.modelData

                            width: _entry.spring ? 96 : 62
                            height: 40
                            plain: true
                            low: -0.3
                            high: 1.4
                            color: parent.selected ? Theme.accent : Theme.muted
                            samples: _entry.spring ? time => Curves.springAt(_entry.spring.omega, _entry.spring.zeta, time * 1.1) : _entry.parts.family === "bezier" ? null : time => Curves.easingAt(_entry.curve, time)
                            x1: _entry.parts?.x1 ?? 0
                            y1: _entry.parts?.y1 ?? 0
                            x2: _entry.parts?.x2 ?? 1
                            y2: _entry.parts?.y2 ?? 1

                            Style.ToolTip {
                                visible: userPicture.parent !== null && userPicture.parent.captionCut && userPicture.parent.pointed
                                text: userPicture._entry.text
                            }
                        }
                    }
                }

                SettingGroup {
                    width: parent.width

                    SettingRow {
                        visible: !root._spring
                        text: qsTr("Direction")
                        // A curve of the user has no direction, and a linear one is the same in each.
                        enabled: root._style.style > 0

                        Segmented {
                            Binding on value {
                                value: root._style.direction
                                restoreMode: Binding.RestoreNone
                            }

                            objectName: "curveDirection"
                            label: qsTr("Direction")
                            options: [
                                {
                                    "value": "in",
                                    "text": qsTr("In", "direction of a curve")
                                },
                                {
                                    "value": "out",
                                    "text": qsTr("Out", "direction of a curve")
                                },
                                {
                                    "value": "in-out",
                                    "text": qsTr("In and out", "direction of a curve")
                                }
                            ]
                            onPicked: value => {
                                if (root._parts.family === "bezier")
                                    root._setCurve(Curves.easingStyles[root._style.style][value]);
                                else
                                    root._setParts({
                                        "direction": value
                                    });
                            }
                        }
                    }

                    SettingRow {
                        visible: root.hasDuration && !root._spring
                        text: qsTr("Duration")

                        Style.Slider {
                            objectName: "curveDuration"
                            from: root._durationMin
                            to: root._durationMax
                            stepSize: 10
                            value: root._duration
                            suffix: "ms"
                            Accessible.name: qsTr("Duration")
                            onMoved: {
                                root._duration = Math.round(value);
                            }
                            onPressedChanged: {
                                if (!pressed)
                                    preview.replay();
                            }
                        }
                    }

                    SettingRow {
                        visible: !root._spring && root._parts.family === "elastic"
                        text: qsTr("Overshoot")

                        Style.Slider {
                            objectName: "curveOvershoot"
                            from: 1
                            to: 2
                            stepSize: 0.05
                            // `onMoved` writes the value, which ends a plain binding.
                            Binding on value {
                                value: root._parts.amplitude ?? 1
                                restoreMode: Binding.RestoreNone
                            }

                            format: value => qsTr("+%1%", "a part of the way, past the end").arg(Math.round((value - 1) * 100))
                            Accessible.name: qsTr("Overshoot")
                            // An elastic curve has a least peak, which moves with the period. The handle does not stay
                            // below it.
                            onMoved: {
                                value = Math.max(value, Curves.minElasticPeak(root._parts.period));
                                root._setParts({
                                    "amplitude": value
                                });
                            }
                        }
                    }

                    SettingRow {
                        visible: !root._spring && root._parts.family === "elastic"
                        text: qsTr("Period")

                        Style.Slider {
                            objectName: "curvePeriod"
                            from: 0.1
                            to: 1
                            stepSize: 0.05
                            value: root._parts.period ?? 0.3
                            decimals: 2
                            Accessible.name: qsTr("Period")
                            // The smallest peak moves with the period.
                            onMoved: root._setParts({
                                "period": value,
                                "amplitude": Math.max(root._parts.amplitude, Curves.minElasticPeak(value))
                            })
                        }
                    }

                    SettingRow {
                        visible: !root._spring && root._parts.family === "bounce"
                        text: qsTr("Amplitude")

                        Style.Slider {
                            objectName: "curveAmplitude"
                            from: 0.5
                            to: 3
                            stepSize: 0.05
                            value: root._parts.amplitude ?? 1
                            decimals: 2
                            Accessible.name: qsTr("Amplitude")
                            onMoved: root._setParts({
                                "amplitude": value
                            })
                        }
                    }

                    SettingRow {
                        visible: !root._spring && root._parts.family === "bounce"
                        text: qsTr("Bounces")

                        Style.Slider {
                            objectName: "curveBounces"
                            from: 1
                            to: 8
                            stepSize: 1
                            value: root._parts.bounces ?? 3
                            Accessible.name: qsTr("Bounces")
                            onMoved: root._setParts({
                                "bounces": Math.round(value)
                            })
                        }
                    }

                    SettingRow {
                        visible: root._spring
                        text: qsTr("Speed")

                        Style.Slider {
                            objectName: "curveSpeed"
                            from: root._omegaMin
                            to: root._omegaMax
                            stepSize: 0.5
                            value: root._omega
                            decimals: 1
                            Accessible.name: qsTr("Speed")
                            onMoved: root._setSpring(value, root._zeta)
                        }
                    }

                    SettingRow {
                        visible: root._spring
                        text: qsTr("Damping")

                        Style.Slider {
                            objectName: "curveDamping"
                            from: root._zetaMin
                            to: root._zetaMax
                            stepSize: 0.05
                            value: root._zeta
                            decimals: 2
                            Accessible.name: qsTr("Damping")
                            onMoved: root._setSpring(root._omega, value)
                        }
                    }
                }
            }
        }
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Templates as T
import Phosphor.Design as Design
import "CurveMath.js" as CurveMath

/**
 * Interactive animation curve and spring editor panel built on Phosphor.Design.
 *
 * Wraps Phosphor.Design.CurveEditor with an Easing or Spring mode toggle and
 * built-in presets. Handle dragging stays synced with the numeric control point
 * fields. Supports spring omega and zeta controls, optional easing duration,
 * dirty tracking, and Apply or Reset actions.
 */
Item {
    id: root

    /// External timing mode: 0 = easing curve, 1 = damped spring.
    property int timingMode: 0
    /// External easing curve string ("cubic-bezier(...)", "x1,y1,x2,y2", or named).
    property string curve: "cubic-bezier(0.33, 1.00, 0.68, 1.00)"
    /// External spring natural frequency (rad/s).
    property real omega: 12
    /// External spring damping ratio.
    property real zeta: 0.8
    property real omegaMin: 2
    property real omegaMax: 40
    property real zetaMin: 0.1
    property real zetaMax: 2.0
    /// Optional easing duration in milliseconds.
    property int duration: 150
    property bool showDuration: false
    property int durationMin: 50
    property int durationMax: 1000
    /// Show the Easing / Spring segmented mode switch.
    property bool allowModeSwitch: true
    /// Show the Apply / Reset footer row.
    property bool showActions: true
    /// Optional heading above the editor.
    property string title: ""

    readonly property bool dirty: _dirty
    readonly property int workingMode: _workingMode
    readonly property string workingCurve: _workingCurve
    readonly property real workingOmega: _workingOmega
    readonly property real workingZeta: _workingZeta
    readonly property int workingDuration: _workingDuration

    signal curveApplied(string curve)
    signal springApplied(real omega, real zeta)
    signal durationApplied(int duration)
    signal resetRequested

    property int _workingMode: 0
    property string _workingCurve: "cubic-bezier(0.33, 1.00, 0.68, 1.00)"
    property real _workingOmega: 12
    property real _workingZeta: 0.8
    property int _workingDuration: 150
    property bool _dirty: false
    property bool _syncingEditor: false
    property real _bezierLow: -0.25
    property real _bezierHigh: 1.25

    readonly property var _easingPresets: [
        {
            "label": qsTr("Linear", "@label:preset"),
            "curve": "cubic-bezier(0.00, 0.00, 1.00, 1.00)"
        },
        {
            "label": qsTr("Standard", "@label:preset"),
            "curve": "cubic-bezier(0.33, 1.00, 0.68, 1.00)"
        },
        {
            "label": qsTr("Smooth", "@label:preset"),
            "curve": "cubic-bezier(0.50, 1.00, 0.89, 1.00)"
        },
        {
            "label": qsTr("Snappy", "@label:preset"),
            "curve": "cubic-bezier(0.25, 1.00, 0.50, 1.00)"
        },
        {
            "label": qsTr("Overshoot", "@label:preset"),
            "curve": "cubic-bezier(0.18, 0.89, 0.32, 1.28)"
        },
        {
            "label": qsTr("Elastic", "@label:preset"),
            "curve": "elastic-out:1.40,0.30"
        },
        {
            "label": qsTr("Bounce", "@label:preset"),
            "curve": "bounce-out:1.00,3"
        }
    ]

    readonly property var _springPresets: [
        {
            "label": qsTr("Snappy", "@label:preset"),
            "omega": 12,
            "zeta": 0.8
        },
        {
            "label": qsTr("Smooth", "@label:preset"),
            "omega": 8,
            "zeta": 1.0
        },
        {
            "label": qsTr("Bouncy", "@label:preset"),
            "omega": 10,
            "zeta": 0.5
        }
    ]

    readonly property var _parsedBezier: root._workingMode === 0 ? CurveMath.parseBezier(root._workingCurve) : null
    readonly property bool _isBezierMode: root._workingMode === 0 && _parsedBezier !== null

    readonly property var _sampleFn: {
        if (root._workingMode === 1) {
            const w = root._workingOmega;
            const z = root._workingZeta;
            return function (t) {
                return CurveMath.evaluateSpringNormalized(t, w, z, CurveMath.DEFAULT_SETTLE_EPSILON);
            };
        }
        if (root._parsedBezier === null) {
            const c = root._workingCurve;
            return function (t) {
                return CurveMath.evaluateEasing(t, c);
            };
        }
        return null;
    }

    readonly property var _bounds: {
        if (root._sampleFn !== null)
            return CurveMath.sampleBounds(root._sampleFn, 48);
        return {
            "low": root._bezierLow,
            "high": root._bezierHigh
        };
    }

    readonly property int _settleMs: Math.round(CurveMath.estimateSettleTime(root._workingOmega, root._workingZeta, CurveMath.DEFAULT_SETTLE_EPSILON) * 1000)

    function _updateBezierBounds() {
        const b = CurveMath.parseBezier(_workingCurve);
        if (!b)
            return;
        const sb = CurveMath.sampleBounds(function (t) {
            return CurveMath.evaluateBezier(t, b.x1, b.y1, b.x2, b.y2);
        }, 48);
        _bezierLow = Math.max(-2.1, Math.min(-0.25, sb.low, b.y1 - 0.1, b.y2 - 0.1));
        _bezierHigh = Math.min(2.1, Math.max(1.25, sb.high, b.y1 + 0.1, b.y2 + 0.1));
    }

    function _syncFromExternal() {
        _syncingEditor = true;
        _workingMode = root.timingMode;
        _workingCurve = root.curve;
        _workingOmega = root.omega;
        _workingZeta = root.zeta;
        _workingDuration = root.duration;
        _dirty = false;
        _updateBezierBounds();
        _syncEditorHandles();
        _syncingEditor = false;
    }

    function _syncEditorHandles() {
        const b = CurveMath.parseBezier(_workingCurve);
        if (b) {
            curveEditor.x1 = b.x1;
            curveEditor.y1 = b.y1;
            curveEditor.x2 = b.x2;
            curveEditor.y2 = b.y2;
        }
    }

    function _setWorkingBezier(x1, y1, x2, y2) {
        const cx1 = Math.max(0, Math.min(1, isFinite(x1) ? x1 : 0));
        const cy1 = Math.max(-2, Math.min(2, isFinite(y1) ? y1 : 0));
        const cx2 = Math.max(0, Math.min(1, isFinite(x2) ? x2 : 1));
        const cy2 = Math.max(-2, Math.min(2, isFinite(y2) ? y2 : 1));
        _workingCurve = CurveMath.formatCubicBezier(cx1, cy1, cx2, cy2);
        _dirty = true;
        _syncingEditor = true;
        _updateBezierBounds();
        _syncEditorHandles();
        _syncingEditor = false;
    }

    /// Apply current working edits and emit curveApplied or springApplied.
    function apply() {
        if (_workingMode === 0) {
            root.curveApplied(_workingCurve);
            if (root.showDuration)
                root.durationApplied(_workingDuration);
        } else {
            root.springApplied(_workingOmega, _workingZeta);
        }
        _dirty = false;
    }

    /// Discard working edits, sync from external properties, and emit resetRequested.
    function reset() {
        root.forceActiveFocus(Qt.MouseFocusReason);
        _syncFromExternal();
        root.resetRequested();
    }

    /// Evaluate the currently displayed curve or spring at normalized time t in [0, 1].
    function sample(t) {
        if (root._sampleFn !== null)
            return root._sampleFn(t);
        const b = root._parsedBezier;
        return CurveMath.evaluateBezier(t, b.x1, b.y1, b.x2, b.y2);
    }

    Component.onCompleted: _syncFromExternal()
    onTimingModeChanged: if (!_dirty)
        _syncFromExternal()
    onCurveChanged: if (!_dirty)
        _syncFromExternal()
    onOmegaChanged: if (!_dirty)
        _syncFromExternal()
    onZetaChanged: if (!_dirty)
        _syncFromExternal()
    onDurationChanged: if (!_dirty)
        _syncFromExternal()

    implicitWidth: Math.max(380, mainColumn.implicitWidth)
    implicitHeight: mainColumn.implicitHeight

    ColumnLayout {
        id: mainColumn

        anchors.left: parent.left
        anchors.right: parent.right
        spacing: Design.Metrics.gapLoose

        // Header: optional title + Easing/Spring segmented toggle
        RowLayout {
            visible: root.title !== "" || root.allowModeSwitch
            Layout.fillWidth: true
            spacing: Design.Metrics.gap

            Text {
                visible: root.title !== ""
                Layout.fillWidth: true
                text: root.title
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Design.Theme.text
                font.family: Design.Metrics.fontUi
                font.pixelSize: Design.Metrics.textHeading
                font.weight: Design.Metrics.weightStrong
            }

            Item {
                visible: root.title === ""
                Layout.fillWidth: true
            }

            Design.Segmented {
                id: modeSegmented

                objectName: "curveEditorModeSegmented"
                visible: root.allowModeSwitch
                label: qsTr("Timing mode", "@label")
                options: [
                    {
                        "value": 0,
                        "text": qsTr("Easing", "@option:radio")
                    },
                    {
                        "value": 1,
                        "text": qsTr("Spring", "@option:radio")
                    }
                ]
                onPicked: val => {
                    const nextMode = Number(val);
                    if (root._workingMode !== nextMode) {
                        root._workingMode = nextMode;
                        root._dirty = true;
                        root._syncingEditor = true;
                        root._updateBezierBounds();
                        root._syncEditorHandles();
                        root._syncingEditor = false;
                    }
                }

                Binding on value {
                    value: root._workingMode
                    restoreMode: Binding.RestoreNone
                }
            }
        }

        // Interactive curve graph
        Design.CurveEditor {
            id: curveEditor

            objectName: "curveEditorGraph"
            Layout.fillWidth: true
            Layout.preferredHeight: 200
            plain: false
            editable: root._isBezierMode
            samples: root._sampleFn
            low: root._bounds.low
            high: root._bounds.high
            onEdited: {
                if (root._syncingEditor || !root._isBezierMode)
                    return;
                const cx1 = Math.max(0, Math.min(1, x1));
                const cy1 = Math.max(-2, Math.min(2, y1));
                const cx2 = Math.max(0, Math.min(1, x2));
                const cy2 = Math.max(-2, Math.min(2, y2));
                root._workingCurve = CurveMath.formatCubicBezier(cx1, cy1, cx2, cy2);
                root._dirty = true;
            }
        }

        // Built-in preset chips
        Flow {
            Layout.fillWidth: true
            spacing: Design.Metrics.space6

            Repeater {
                model: root._workingMode === 0 ? root._easingPresets : root._springPresets

                delegate: T.AbstractButton {
                    id: presetButton

                    Keys.forwardTo: Design.HeldKeys

                    objectName: "curveEditorPresetButton"
                    required property var modelData
                    readonly property bool isCurrent: {
                        if (root._workingMode === 0)
                            return CurveMath.normalizeCurve(root._workingCurve) === CurveMath.normalizeCurve(modelData.curve);
                        return Math.abs(root._workingOmega - modelData.omega) < 0.1 && Math.abs(root._workingZeta - modelData.zeta) < 0.01;
                    }

                    implicitWidth: presetChip.implicitWidth
                    implicitHeight: presetChip.implicitHeight
                    hoverEnabled: true
                    activeFocusOnTab: true
                    onClicked: {
                        root.forceActiveFocus(Qt.MouseFocusReason);
                        if (root._workingMode === 0) {
                            root._workingCurve = modelData.curve;
                            root._dirty = true;
                            root._syncingEditor = true;
                            root._updateBezierBounds();
                            root._syncEditorHandles();
                            root._syncingEditor = false;
                        } else {
                            root._workingOmega = modelData.omega;
                            root._workingZeta = modelData.zeta;
                            root._dirty = true;
                        }
                    }

                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.label
                    Accessible.checkable: true
                    Accessible.checked: isCurrent

                    contentItem: Design.Chip {
                        id: presetChip

                        text: presetButton.modelData.label
                        tone: presetButton.isCurrent ? "accent" : "neutral"
                        hovered: presetButton.enabled && presetButton.hovered
                    }

                    background: Item {
                        Design.FocusRing {
                            target: presetButton
                            around: presetChip.radius
                        }
                    }
                }
            }
        }

        // Bezier control point numeric inputs (Easing mode, cubic-bezier curves)
        GridLayout {
            visible: root._isBezierMode
            Layout.fillWidth: true
            columns: 4
            columnSpacing: Design.Metrics.space8
            rowSpacing: Design.Metrics.space4

            PointField {
                objectName: "curveFieldX1"
                fieldLabel: "x1"
                fieldValue: root._parsedBezier ? root._parsedBezier.x1 : 0.33
                minValue: 0
                maxValue: 1
                onValueEdited: v => {
                    const b = root._parsedBezier;
                    if (b)
                        root._setWorkingBezier(v, b.y1, b.x2, b.y2);
                }
            }

            PointField {
                objectName: "curveFieldY1"
                fieldLabel: "y1"
                fieldValue: root._parsedBezier ? root._parsedBezier.y1 : 1
                minValue: -2
                maxValue: 2
                onValueEdited: v => {
                    const b = root._parsedBezier;
                    if (b)
                        root._setWorkingBezier(b.x1, v, b.x2, b.y2);
                }
            }

            PointField {
                objectName: "curveFieldX2"
                fieldLabel: "x2"
                fieldValue: root._parsedBezier ? root._parsedBezier.x2 : 0.68
                minValue: 0
                maxValue: 1
                onValueEdited: v => {
                    const b = root._parsedBezier;
                    if (b)
                        root._setWorkingBezier(b.x1, b.y1, v, b.y2);
                }
            }

            PointField {
                objectName: "curveFieldY2"
                fieldLabel: "y2"
                fieldValue: root._parsedBezier ? root._parsedBezier.y2 : 1
                minValue: -2
                maxValue: 2
                onValueEdited: v => {
                    const b = root._parsedBezier;
                    if (b)
                        root._setWorkingBezier(b.x1, b.y1, b.x2, v);
                }
            }
        }

        // Optional duration parameter (Easing mode)
        Design.ParamRow {
            visible: root._workingMode === 0 && root.showDuration
            Layout.fillWidth: true
            text: qsTr("Duration", "@label")
            lockable: false

            Row {
                spacing: Design.Metrics.space8

                Slider {
                    id: durationSlider

                    objectName: "curveDurationSlider"
                    anchors.verticalCenter: parent.verticalCenter
                    width: 160
                    from: root.durationMin
                    to: root.durationMax
                    stepSize: 10
                    Accessible.name: qsTr("Duration", "@label")
                    onMoved: {
                        root._workingDuration = Math.round(value);
                        root._dirty = true;
                    }

                    Binding on value {
                        when: !durationSlider.pressed
                        value: root._workingDuration
                        restoreMode: Binding.RestoreNone
                    }
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.max(56, implicitWidth)
                    horizontalAlignment: Text.AlignRight
                    text: qsTr("%1 ms", "@label milliseconds").arg(root._workingDuration)
                    textFormat: Text.PlainText
                    color: Design.Theme.muted
                    font.family: Design.Metrics.fontMono
                    font.pixelSize: Design.Metrics.textLabel
                    font.weight: Design.Metrics.weightBody
                }
            }
        }

        // Spring parameters (Spring mode)
        ColumnLayout {
            visible: root._workingMode === 1
            Layout.fillWidth: true
            spacing: 0

            Design.ParamRow {
                Layout.fillWidth: true
                text: qsTr("Speed (ω)", "@label")
                lockable: false

                Row {
                    spacing: Design.Metrics.space8

                    Slider {
                        id: omegaSlider

                        objectName: "curveOmegaSlider"
                        anchors.verticalCenter: parent.verticalCenter
                        width: 160
                        from: root.omegaMin
                        to: root.omegaMax
                        stepSize: 0.5
                        Accessible.name: qsTr("Speed (ω)", "@label")
                        onMoved: {
                            root._workingOmega = value;
                            root._dirty = true;
                        }

                        Binding on value {
                            when: !omegaSlider.pressed
                            value: root._workingOmega
                            restoreMode: Binding.RestoreNone
                        }
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 48
                        horizontalAlignment: Text.AlignRight
                        text: root._workingOmega.toFixed(1)
                        textFormat: Text.PlainText
                        color: Design.Theme.muted
                        font.family: Design.Metrics.fontMono
                        font.pixelSize: Design.Metrics.textLabel
                        font.weight: Design.Metrics.weightBody
                    }
                }
            }

            Design.ParamRow {
                Layout.fillWidth: true
                text: qsTr("Damping ratio (ζ)", "@label")
                lockable: false

                Row {
                    spacing: Design.Metrics.space8

                    Slider {
                        id: zetaSlider

                        objectName: "curveZetaSlider"
                        anchors.verticalCenter: parent.verticalCenter
                        width: 160
                        from: root.zetaMin
                        to: root.zetaMax
                        stepSize: 0.05
                        Accessible.name: qsTr("Damping ratio (ζ)", "@label")
                        onMoved: {
                            root._workingZeta = value;
                            root._dirty = true;
                        }

                        Binding on value {
                            when: !zetaSlider.pressed
                            value: root._workingZeta
                            restoreMode: Binding.RestoreNone
                        }
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 48
                        horizontalAlignment: Text.AlignRight
                        text: root._workingZeta.toFixed(2)
                        textFormat: Text.PlainText
                        color: Design.Theme.muted
                        font.family: Design.Metrics.fontMono
                        font.pixelSize: Design.Metrics.textLabel
                        font.weight: Design.Metrics.weightBody
                    }
                }
            }

            Text {
                Layout.alignment: Qt.AlignRight
                Layout.topMargin: Design.Metrics.space4
                text: qsTr("Settle time: ~%1 ms", "@info:status").arg(root._settleMs)
                textFormat: Text.PlainText
                color: Design.Theme.muted
                font.family: Design.Metrics.fontMono
                font.pixelSize: Design.Metrics.textCaption
                font.weight: Design.Metrics.weightBody
            }
        }

        // Actions footer
        RowLayout {
            visible: root.showActions
            Layout.fillWidth: true
            spacing: Design.Metrics.gap

            Item {
                Layout.fillWidth: true
            }

            Design.PushButton {
                id: resetButton

                objectName: "curveEditorResetButton"
                flat: true
                text: qsTr("Reset", "@action:button")
                onClicked: root.reset()
            }

            Design.PushButton {
                id: applyButton

                objectName: "curveEditorApplyButton"
                highlighted: true
                enabled: root._dirty
                text: qsTr("Apply", "@action:button")
                onClicked: root.apply()
            }
        }
    }

    component PointField: ColumnLayout {
        id: pf

        property string fieldLabel: ""
        property real fieldValue: 0
        property real minValue: 0
        property real maxValue: 1

        signal valueEdited(real newValue)

        Layout.fillWidth: true
        spacing: Design.Metrics.space4

        Text {
            text: pf.fieldLabel
            textFormat: Text.PlainText
            color: Design.Theme.muted
            font.family: Design.Metrics.fontMono
            font.pixelSize: Design.Metrics.textCaption
            font.weight: Design.Metrics.weightStrongMono
        }

        Design.InputField {
            id: numInput

            objectName: "curvePointInput"
            Layout.fillWidth: true
            implicitWidth: 64
            font.family: Design.Metrics.fontMono
            font.pixelSize: Design.Metrics.textLabel
            validator: DoubleValidator {
                bottom: pf.minValue
                top: pf.maxValue
                decimals: 3
                notation: DoubleValidator.StandardNotation
                locale: "C"
            }
            Accessible.name: pf.fieldLabel

            // The text of the value when the user came into the field. It has fewer digits than the value, so this text
            // is no new value. The value can also change while the user is in the field.
            property string _shown

            onActiveFocusChanged: if (activeFocus && text === pf.fieldValue.toFixed(2))
                _shown = text
            onEditingFinished: {
                if (text === _shown || text === pf.fieldValue.toFixed(2))
                    return;
                const parsed = parseFloat(text);
                if (isFinite(parsed))
                    pf.valueEdited(parsed);
                text = pf.fieldValue.toFixed(2);
                _shown = text;
            }

            Binding on text {
                when: !numInput.activeFocus
                value: pf.fieldValue.toFixed(2)
                restoreMode: Binding.RestoreNone
            }
        }
    }
}

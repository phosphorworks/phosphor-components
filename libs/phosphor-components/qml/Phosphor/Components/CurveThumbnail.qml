// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Templates as T
import Phosphor.Design as Design
import "CurveMath.js" as CurveMath

/**
 * Compact clickable curve preview wrapping Phosphor.Design.CurveEditor.
 *
 * Supports cubic-bezier ("cubic-bezier(x1, y1, x2, y2)", bare "x1,y1,x2,y2",
 * CSS easing keywords), named elastic/bounce curves (timingMode: 0), and
 * damped springs (timingMode: 1, omega, zeta). Emits clicked() on pointer
 * click or keyboard activation.
 */
T.AbstractButton {
    id: root

    Keys.forwardTo: Design.HeldKeys

    /// Curve string: "cubic-bezier(...)", "x1,y1,x2,y2", CSS keyword,
    /// named elastic/bounce curve, or "spring:omega,zeta".
    property string curve: "cubic-bezier(0.33, 1.00, 0.68, 1.00)"
    /// 0 = easing curve, 1 = damped spring.
    property int timingMode: 0
    /// Spring natural frequency (rad/s) when timingMode === 1.
    property real omega: 12
    /// Spring damping ratio when timingMode === 1.
    property real zeta: 0.8
    property color curveColor: Design.Theme.accent
    property string accessibleName: qsTr("Curve preview", "@action:button")

    readonly property var _parsedSpringFromCurve: CurveMath.parseSpring(root.curve)
    readonly property bool _isSpring: root.timingMode === 1 || (root.timingMode === 0 && _parsedSpringFromCurve !== null)
    readonly property real _effectiveOmega: root.timingMode === 1 ? root.omega : (_parsedSpringFromCurve ? _parsedSpringFromCurve.omega : root.omega)
    readonly property real _effectiveZeta: root.timingMode === 1 ? root.zeta : (_parsedSpringFromCurve ? _parsedSpringFromCurve.zeta : root.zeta)
    readonly property var _parsedBezier: !_isSpring ? CurveMath.parseBezier(root.curve) : null

    readonly property var _sampleFn: {
        if (root._isSpring) {
            const w = root._effectiveOmega;
            const z = root._effectiveZeta;
            return function (t) {
                return CurveMath.evaluateSpringNormalized(t, w, z, CurveMath.DEFAULT_SETTLE_EPSILON);
            };
        }
        if (root._parsedBezier === null) {
            const c = root.curve;
            return function (t) {
                return CurveMath.evaluateEasing(t, c);
            };
        }
        return null;
    }

    readonly property var _bounds: {
        if (root._sampleFn !== null)
            return CurveMath.sampleBounds(root._sampleFn, 32);
        const b = root._parsedBezier;
        return CurveMath.sampleBounds(function (t) {
            return CurveMath.evaluateBezier(t, b.x1, b.y1, b.x2, b.y2);
        }, 32);
    }

    /// Evaluate the active curve or spring at normalized time t in [0, 1].
    function sample(t) {
        if (root._sampleFn !== null)
            return root._sampleFn(t);
        const b = root._parsedBezier;
        return CurveMath.evaluateBezier(t, b.x1, b.y1, b.x2, b.y2);
    }

    implicitWidth: Design.Metrics.lineBody * 5
    implicitHeight: Design.Metrics.lineBody * 3
    padding: Design.Metrics.lineWidth
    hoverEnabled: true
    activeFocusOnTab: true
    scale: down ? Design.Metrics.pressScaleSmall : 1

    Accessible.role: Accessible.Button
    Accessible.name: root.accessibleName

    Behavior on scale {
        Design.SnapSpring {
            epsilon: 0.002
        }
    }

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }

    background: Rectangle {
        radius: Design.Metrics.radiusInner
        color: Design.Theme.field
        border.width: Design.Metrics.lineWidth
        border.color: root.enabled && root.hovered ? Design.Theme.accent : Design.Theme.line

        Behavior on border.color {
            Design.Tint {}
        }

        Design.FocusRing {
            target: root
            around: parent.radius
        }
    }

    contentItem: Design.CurveEditor {
        id: curveEditor

        objectName: "curveThumbnailEditor"
        plain: true
        editable: false
        color: root.curveColor
        x1: root._parsedBezier ? root._parsedBezier.x1 : 0.33
        y1: root._parsedBezier ? root._parsedBezier.y1 : 1
        x2: root._parsedBezier ? root._parsedBezier.x2 : 0.68
        y2: root._parsedBezier ? root._parsedBezier.y2 : 1
        samples: root._sampleFn
        low: root._bounds.low
        high: root._bounds.high
    }
}

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

pragma Singleton

import QtQuick
import "EasingMath.js" as Easing
import "SpringMath.js" as Spring

// The curves of animations as text, as PhosphorAnimation reads them:
//
//   "0.33,1.00,0.68,1.00"     a cubic bezier curve: x1, y1, x2, y2
//   "elastic-out:1.40,0.30"   the peak and the period, also "elastic-in" and "elastic-in-out"
//   "bounce-out:1.00,3"       the amplitude and the number of bounces, also "bounce-in" and "bounce-in-out"
//   "spring:12,0.8"           the angular frequency (rad/s) and the damping ratio
//
// A page shows `Curves.label(text)` for its value, and CurveDialog changes it.
QtObject {
    id: root

    readonly property int timingModeEasing: 0
    readonly property int timingModeSpring: 1
    readonly property int defaultDurationMs: 150
    readonly property string defaultEasingCurve: "0.33,1.00,0.68,1.00"
    // What PhosphorAnimation plays for a spring that it cannot read.
    readonly property real defaultSpringOmega: 12
    readonly property real defaultSpringZeta: 0.8

    // `offered` puts the style into the list of CurveDialog. Each other one still has its name.
    readonly property var easingStyles: [
        {
            "key": "linear",
            "text": qsTr("Linear"),
            "offered": true,
            "in": "0.00,0.00,1.00,1.00",
            "out": "0.00,0.00,1.00,1.00",
            "in-out": "0.00,0.00,1.00,1.00"
        },
        {
            "key": "sine",
            "text": qsTr("Gentle"),
            "offered": true,
            "in": "0.12,0.00,0.39,0.00",
            "out": "0.61,1.00,0.88,1.00",
            "in-out": "0.37,0.00,0.63,1.00"
        },
        {
            "key": "quad",
            "text": qsTr("Smooth"),
            "offered": false,
            "in": "0.11,0.00,0.50,0.00",
            "out": "0.50,1.00,0.89,1.00",
            "in-out": "0.45,0.00,0.55,1.00"
        },
        {
            "key": "cubic",
            "text": qsTr("Standard"),
            "offered": true,
            "in": "0.32,0.00,0.67,0.00",
            "out": "0.33,1.00,0.68,1.00",
            "in-out": "0.65,0.00,0.35,1.00"
        },
        {
            "key": "quart",
            "text": qsTr("Snappy"),
            "offered": true,
            "in": "0.50,0.00,0.75,0.00",
            "out": "0.25,1.00,0.50,1.00",
            "in-out": "0.76,0.00,0.24,1.00"
        },
        {
            "key": "quint",
            "text": qsTr("Sharp"),
            "offered": true,
            "in": "0.64,0.00,0.78,0.00",
            "out": "0.23,1.00,0.32,1.00",
            "in-out": "0.83,0.00,0.17,1.00"
        },
        {
            "key": "expo",
            "text": qsTr("Aggressive"),
            "offered": false,
            "in": "0.70,0.00,0.84,0.00",
            "out": "0.16,1.00,0.30,1.00",
            "in-out": "0.87,0.00,0.13,1.00"
        },
        {
            "key": "circ",
            "text": qsTr("Circular"),
            "offered": false,
            "in": "0.55,0.00,1.00,0.45",
            "out": "0.00,0.55,0.45,1.00",
            "in-out": "0.85,0.00,0.15,1.00"
        },
        {
            "key": "back",
            "text": qsTr("Overshoot"),
            "offered": true,
            "in": "0.36,0.00,0.66,-0.56",
            "out": "0.18,0.89,0.32,1.28",
            "in-out": "0.68,-0.55,0.27,1.55"
        },
        {
            "key": "elastic",
            "text": qsTr("Elastic"),
            "offered": true,
            "in": "elastic-in:1.40,0.30",
            "out": "elastic-out:1.40,0.30",
            "in-out": "elastic-in-out:1.40,0.30"
        },
        {
            "key": "bounce",
            "text": qsTr("Bounce"),
            "offered": false,
            "in": "bounce-in:1.00,3",
            "out": "bounce-out:1.00,3",
            "in-out": "bounce-in-out:1.00,3"
        }
    ]

    // The same values as PhosphorAnimation::Spring::snappy(), smooth() and bouncy().
    readonly property var springPresets: [
        {
            "text": qsTr("Snappy"),
            "omega": 12,
            "zeta": 0.8
        },
        {
            "text": qsTr("Smooth"),
            "omega": 8,
            "zeta": 1
        },
        {
            "text": qsTr("Bouncy"),
            "omega": 10,
            "zeta": 0.5
        }
    ]

    // A spring that PhosphorAnimation cannot read is none: it plays the default easing curve for it.
    function isSpring(curve: string): bool {
        return _readSpring(curve) !== null;
    }

    function isEasing(curve: string): bool {
        return _readEasing(curve) !== null;
    }

    // The two numbers of a spring, in the limits of PhosphorAnimation. A text that is no spring gives the default.
    function parseSpring(curve: string): var {
        return _readSpring(curve) ?? {
            "omega": defaultSpringOmega,
            "zeta": defaultSpringZeta
        };
    }

    function springText(omega: real, zeta: real): string {
        return "spring:" + _number(omega) + "," + _number(zeta);
    }

    // An easing curve in its parts. `family` is "bezier", "elastic" or "bounce", and `direction` is "in", "out" or
    // "in-out" for the last two. A text that is no easing curve gives the default.
    function parseEasing(curve: string): var {
        return _readEasing(curve) ?? _readEasing(defaultEasingCurve);
    }

    function easingText(parts: var): string {
        if (parts.family === "elastic")
            return "elastic-%1:%2,%3".arg(parts.direction).arg(parts.amplitude.toFixed(2)).arg(parts.period.toFixed(2));
        if (parts.family === "bounce")
            return "bounce-%1:%2,%3".arg(parts.direction).arg(parts.amplitude.toFixed(2)).arg(parts.bounces);
        return [parts.x1, parts.y1, parts.x2, parts.y2].map(point => point.toFixed(2)).join(",");
    }

    // The style and the direction of an easing curve. `style` is -1 for a bezier curve of the user. An elastic curve
    // and a bounce keep their style with each amplitude.
    function findStyle(curve: string): var {
        const parts = parseEasing(curve);
        if (parts.family !== "bezier")
            return {
                "style": easingStyles.findIndex(style => style.key === parts.family),
                "direction": parts.direction
            };
        const text = easingText(parts);
        // "out" first: a linear curve is the same in each direction.
        for (const direction of ["out", "in", "in-out"]) {
            const style = easingStyles.findIndex(candidate => candidate[direction] === text);
            if (style >= 0)
                return {
                    "style": style,
                    "direction": direction
                };
        }
        return {
            "style": -1,
            "direction": ""
        };
    }

    function findSpringPreset(omega: real, zeta: real): int {
        return springPresets.findIndex(preset => Math.abs(preset.omega - omega) < 0.005 && Math.abs(preset.zeta - zeta) < 0.005);
    }

    // The name of a curve for a page: the preset, or "Custom".
    function label(curve: string): string {
        if (isSpring(curve)) {
            const spring = parseSpring(curve);
            return springPresets[findSpringPreset(spring.omega, spring.zeta)]?.text ?? qsTr("Custom");
        }
        const style = easingStyles[findStyle(curve).style];
        // An elastic curve or a bounce with numbers of the user.
        if (!style || (parseEasing(curve).family !== "bezier" && !["in", "out", "in-out"].some(direction => style[direction] === easingText(parseEasing(curve)))))
            return qsTr("Custom");
        return style.text;
    }

    // The value of an easing curve at `time` from 0 to 1.
    function easingAt(curve: string, time: real): real {
        return Easing.evaluate(time, parseEasing(curve));
    }

    // The value of a spring after `seconds`.
    function springAt(omega: real, zeta: real, seconds: real): real {
        return Spring.evaluate(seconds, omega * omega, zeta, 0);
    }

    // The seconds until a spring is at rest.
    function springSettleTime(omega: real, zeta: real): real {
        return Spring.estimateSettleTime(omega * omega, zeta, 0.005);
    }

    // The smallest peak of an elastic curve with this period.
    function minElasticPeak(period: real): real {
        return Easing.minElasticPeak(period);
    }

    // The text before the colon and after it, by the rules of PhosphorAnimation::CurveRegistry. Only a name with a
    // colon can have capital letters.
    function _split(curve: string): var {
        const colon = curve.indexOf(":");
        if (curve.length > 512)
            return ["", ""];
        if (colon >= 0)
            return [curve.substring(0, colon).trim().toLowerCase(), curve.substring(colon + 1).trim()];
        return curve.split(",").length === 4 ? ["bezier", curve] : [curve.trim(), ""];
    }

    function _readSpring(curve: string): var {
        const [name, text] = _split(curve);
        const numbers = text.split(",").map(part => _read(part));
        if (name !== "spring" || numbers.length !== 2 || !numbers.every(number => isFinite(number)))
            return null;
        return {
            "omega": _bound(0.1, numbers[0], 200),
            "zeta": _bound(0, numbers[1], 10)
        };
    }

    function _readEasing(curve: string): var {
        let [name, text] = _split(curve);
        // PhosphorAnimation also takes the name of a curve after "bezier:", without a change of its letters.
        const inner = /^(bezier|cubic-bezier)$/.test(name) ? /^((?:elastic|bounce)-[a-z-]+)\s*(?::(.*))?$/.exec(text) : null;
        if (inner)
            [name, text] = [inner[1], (inner[2] ?? "").trim()];
        const parts = text.split(",");
        const named = /^(elastic|bounce)-(in-out|in|out)$/.exec(name);
        if (named) {
            const isElastic = named[1] === "elastic";
            // Each number can be absent, but not wrong.
            const first = text === "" ? 1 : _read(parts[0]);
            const second = parts.length < 2 ? (isElastic ? 0.3 : 3) : isElastic ? _read(parts[1]) : _readInteger(parts[1]);
            if (parts.length > 2 || !isFinite(first) || !isFinite(second))
                return null;
            const period = isElastic ? _bound(0.1, second, 1) : 0.3;
            return {
                "family": named[1],
                "direction": named[2],
                "amplitude": Easing.clampAmplitude(isElastic, first, period),
                "period": period,
                "bounces": isElastic ? 3 : _bound(1, second, 8)
            };
        }
        const points = parts.map(part => _read(part));
        if ((name !== "bezier" && name !== "cubic-bezier") || points.length !== 4 || !points.every(point => isFinite(point)))
            return null;
        return {
            "family": "bezier",
            "x1": _bound(0, points[0], 1),
            "y1": _bound(-1, points[1], 2),
            "x2": _bound(0, points[2], 1),
            "y2": _bound(-1, points[3], 2)
        };
    }

    // A text that is not all a number gives NaN. parseFloat() takes "1.4abc".
    function _read(text: string): real {
        const trimmed = text.trim();
        const found = /^[+-]?(\d+\.?\d*|\.\d+)(e[+-]?\d+)?$/i.exec(trimmed);
        const number = found ? Number(trimmed) : NaN;
        // PhosphorAnimation refuses a number that is too small for a double, and Number() gives 0.
        return number === 0 && /[1-9]/.test(found[1]) ? NaN : number;
    }

    function _readInteger(text: string): real {
        const trimmed = text.trim();
        const number = /^[+-]?\d+$/.test(trimmed) ? Number(trimmed) : NaN;
        return number >= -2147483648 && number <= 2147483647 ? number : NaN;
    }

    function _bound(least: real, value: real, most: real): real {
        return Math.min(most, Math.max(least, value));
    }

    // Without the noise of a floating point number, and without a loss of digits that the user wrote.
    function _number(value: real): string {
        return String(Number(value.toFixed(6)));
    }
}

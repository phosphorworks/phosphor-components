// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
.pragma library

/**
 * @brief Shared easing curve evaluation matching C++ EasingCurve::evaluate().
 *
 * Curves.qml gives these formulas to the components.
 */

/**
 * Evaluate elastic-out at time t (0-1).
 * Matches C++ EasingCurve::evaluateElasticOut().
 */
// Elastic's decay rate: the envelope is 2^(-10t), i.e. e^(-Lambda t).
var ELASTIC_LAMBDA = 10 * Math.LN2;
var MAX_ELASTIC_PEAK = 2;

// Mirrors the C++ `Easing` elastic math in
// libs/phosphor-animation/src/easing.cpp. `amp` is the PEAK the curve reaches,
// not the classic Penner amplitude, and the internal gain that produces that
// peak is solved for. The preview has to run the same math the compositor does
// or it draws a curve the renderer will never produce.
function _elasticCrest(per) {
    var beta = ELASTIC_LAMBDA * per / (2 * Math.PI);
    var theta = Math.atan(1 / beta);
    return {
        beta: beta,
        theta: theta,
        coefficient: Math.exp(-beta * theta) * Math.sin(theta)
    };
}

function _elasticPeakForGain(g, c) {
    return 1 + g * Math.exp(-c.beta * Math.asin(1 / g)) * c.coefficient;
}

/// Gentlest peak elastic can reach at this period. This is the low end of the
/// range, and it MOVES with the period. Mirrors C++ Easing::minElasticPeak.
function minElasticPeak(per) {
    return _elasticPeakForGain(1, _elasticCrest(Math.max(0.1, Math.min(1, per))));
}

/// Invert a requested peak into the internal gain. Bisection, matching C++
/// Easing::solveElasticGain (24 steps over [1, 16]).
function _solveElasticGain(peak, per) {
    var c = _elasticCrest(per);
    var target = Math.min(Math.max(peak, minElasticPeak(per)), MAX_ELASTIC_PEAK);
    var lo = 1, hi = 16;
    for (var i = 0; i < 24; i++) {
        var mid = 0.5 * (lo + hi);
        if (_elasticPeakForGain(mid, c) < target)
            lo = mid;
        else
            hi = mid;
    }
    return 0.5 * (lo + hi);
}

function evaluateElasticOut(t, amp, per) {
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    per = Math.max(0.1, Math.min(1, per));
    var g = _solveElasticGain(amp, per);
    var s = per / (2 * Math.PI) * Math.asin(1 / g);
    return g * Math.exp(-ELASTIC_LAMBDA * t) * Math.sin((t - s) * 2 * Math.PI / per) + 1;
}

/// Clamp an amplitude the way C++ Easing::clampAmplitude does: elastic's range
/// is the curve's own reachable one and depends on the period, bounce's is a
/// height scale over [0.5, 3] with the period ignored.
function clampAmplitude(isElastic, amp, per) {
    if (isElastic)
        return Math.min(Math.max(amp, minElasticPeak(per)), MAX_ELASTIC_PEAK);
    return Math.min(Math.max(amp, 0.5), 3);
}

/**
 * Evaluate bounce-out at time t (0-1).
 * Matches C++ EasingCurve::evaluateBounceOut().
 */
function evaluateBounceOut(t, amp, bounces) {
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    var r = 0.5;
    var n = Math.max(1, Math.min(8, bounces));
    var S = (1 - Math.pow(r, n)) / (1 - r);
    var d = 1 / (1 + S);
    if (t < d) {
        var u = t / d;
        return u * u;
    }
    var tAcc = d;
    for (var k = 0; k < n; k++) {
        var dk = d * Math.pow(r, k);
        if (t < tAcc + dk || k === n - 1) {
            var u2 = (t - tAcc) / dk;
            var ht = Math.pow(r, 2 * (k + 1));
            var dip = 1 - 4 * (u2 - 0.5) * (u2 - 0.5);
            return 1 - ht * amp * dip;
        }
        tAcc += dk;
    }
    return 1;
}

/**
 * Evaluate an easing curve at time t (0-1). `curve` is what Curves.parseEasing() gives.
 * Matches C++ Easing::evaluate().
 */
function evaluate(t, curve) {
    if (t <= 0) return 0;
    if (t >= 1) return 1;

    if (curve.family !== "bezier") {
        var out = curve.family === "elastic"
            ? function (time) { return evaluateElasticOut(time, curve.amplitude, curve.period); }
            : function (time) { return evaluateBounceOut(time, curve.amplitude, curve.bounces); };
        if (curve.direction === "out")
            return out(t);
        if (curve.direction === "in")
            return 1 - out(1 - t);
        return t < 0.5 ? (1 - out(1 - 2 * t)) * 0.5 : out(2 * t - 1) * 0.5 + 0.5;
    }

    // Newton's method to solve bezier x(p) = t. Each step stays in [0, 1], as in C++: a curve that is steep
    // at its end gives another value without that.
    var p = t;
    for (var i = 0; i < 8; i++) {
        var mt = 1 - p;
        var bx = 3 * mt * mt * p * curve.x1 + 3 * mt * p * p * curve.x2 + p * p * p - t;
        var dbx = 3 * mt * mt * curve.x1 + 6 * mt * p * (curve.x2 - curve.x1) + 3 * p * p * (1 - curve.x2);
        if (Math.abs(dbx) < 1e-12)
            break;
        p = Math.max(0, Math.min(1, p - bx / dbx));
    }
    var mt2 = 1 - p;
    return 3 * mt2 * mt2 * p * curve.y1 + 3 * mt2 * p * p * curve.y2 + p * p * p;
}

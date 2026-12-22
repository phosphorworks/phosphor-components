// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
.pragma library

/**
 * Shared animation curve and damped spring math for CurveThumbnail and
 * CurveEditorPanel.
 *
 * Accepts cubic-bezier(x1, y1, x2, y2), bare "x1,y1,x2,y2", CSS easing
 * keywords, elastic/bounce named curves, and "spring:omega,zeta".
 */

var ELASTIC_LAMBDA = 10 * Math.LN2;
var MAX_ELASTIC_PEAK = 2;
var DEFAULT_SPRING_OMEGA = 12;
var DEFAULT_SPRING_ZETA = 0.8;
var DEFAULT_SETTLE_EPSILON = 0.005;

function _elasticCrest(per) {
    var beta = ELASTIC_LAMBDA * per / (2 * Math.PI);
    var theta = Math.atan(1 / beta);
    return {
        "beta": beta,
        "theta": theta,
        "coefficient": Math.exp(-beta * theta) * Math.sin(theta)
    };
}

function _elasticPeakForGain(g, c) {
    return 1 + g * Math.exp(-c.beta * Math.asin(1 / g)) * c.coefficient;
}

function minElasticPeak(per) {
    return _elasticPeakForGain(1, _elasticCrest(Math.max(0.1, Math.min(1, per))));
}

function _solveElasticGain(peak, per) {
    var c = _elasticCrest(per);
    var target = Math.min(Math.max(peak, minElasticPeak(per)), MAX_ELASTIC_PEAK);
    var lo = 1;
    var hi = 16;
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
    if (t <= 0)
        return 0;
    if (t >= 1)
        return 1;
    per = Math.max(0.1, Math.min(1, per || 0.3));
    var g = _solveElasticGain(amp, per);
    var s = per / (2 * Math.PI) * Math.asin(1 / g);
    return g * Math.exp(-ELASTIC_LAMBDA * t) * Math.sin((t - s) * 2 * Math.PI / per) + 1;
}

function evaluateBounceOut(t, amp, bounces) {
    if (t <= 0)
        return 0;
    if (t >= 1)
        return 1;
    var r = 0.5;
    var n = Math.max(1, Math.min(8, bounces));
    var total = (1 - Math.pow(r, n)) / (1 - r);
    var d = 1 / (1 + total);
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
 * Parse a cubic-bezier string, bare "x1,y1,x2,y2", or CSS easing keyword into
 * { x1, y1, x2, y2 }. Returns null for named non-bezier or invalid strings.
 */
function parseBezier(curveStr) {
    if (typeof curveStr !== "string")
        return null;
    var trimmed = curveStr.trim();
    if (trimmed.length === 0)
        return null;

    var lower = trimmed.toLowerCase();
    if (lower === "linear")
        return { "x1": 0, "y1": 0, "x2": 1, "y2": 1 };
    if (lower === "ease")
        return { "x1": 0.25, "y1": 0.1, "x2": 0.25, "y2": 1 };
    if (lower === "ease-in")
        return { "x1": 0.42, "y1": 0, "x2": 1, "y2": 1 };
    if (lower === "ease-out")
        return { "x1": 0, "y1": 0, "x2": 0.58, "y2": 1 };
    if (lower === "ease-in-out")
        return { "x1": 0.42, "y1": 0, "x2": 0.58, "y2": 1 };

    var body = trimmed;
    var match = /^cubic-bezier\s*\(([^)]+)\)$/i.exec(trimmed);
    if (match)
        body = match[1];
    else if (/[a-df-zA-DF-Z]/.test(trimmed))
        return null;

    var parts = body.split(",");
    if (parts.length !== 4)
        return null;

    var x1 = parseFloat(parts[0]);
    var y1 = parseFloat(parts[1]);
    var x2 = parseFloat(parts[2]);
    var y2 = parseFloat(parts[3]);
    if (!isFinite(x1) || !isFinite(y1) || !isFinite(x2) || !isFinite(y2))
        return null;

    return {
        "x1": Math.max(0, Math.min(1, x1)),
        "y1": y1,
        "x2": Math.max(0, Math.min(1, x2)),
        "y2": y2
    };
}

function formatCubicBezier(x1, y1, x2, y2) {
    return "cubic-bezier(" + Number(x1).toFixed(2) + ", " + Number(y1).toFixed(2) + ", " + Number(x2).toFixed(2) + ", " + Number(y2).toFixed(2) + ")";
}

/**
 * Parse a "spring:omega,zeta" wire string. Returns { omega, zeta } or null.
 */
function parseSpring(curveStr) {
    if (typeof curveStr !== "string")
        return null;
    var trimmed = curveStr.trim();
    if (trimmed.indexOf("spring:") !== 0)
        return null;
    var parts = trimmed.substring(7).split(",");
    if (parts.length < 2)
        return null;
    var omega = parseFloat(parts[0]);
    var zeta = parseFloat(parts[1]);
    if (!isFinite(omega) || !isFinite(zeta))
        return null;
    return { "omega": omega, "zeta": zeta };
}

/**
 * Parse a named elastic or bounce curve string. Returns { name, amp, per, bounces } or null.
 */
function parseNamedCurve(curveStr) {
    if (typeof curveStr !== "string")
        return null;
    if (curveStr.indexOf("elastic") < 0 && curveStr.indexOf("bounce") < 0)
        return null;
    var colonIdx = curveStr.indexOf(":");
    var name = colonIdx >= 0 ? curveStr.substring(0, colonIdx).trim() : curveStr.trim();
    var params = colonIdx >= 0 ? curveStr.substring(colonIdx + 1).trim() : "";
    var amp = 1.4;
    var per = 0.3;
    var bounces = 3;
    if (name.indexOf("bounce") >= 0)
        amp = 1.0;
    if (params) {
        var pp = params.split(",");
        if (pp.length >= 1) {
            var parsedAmp = parseFloat(pp[0]);
            if (isFinite(parsedAmp))
                amp = parsedAmp;
        }
        if (pp.length >= 2) {
            if (name.indexOf("elastic") >= 0) {
                var parsedPer = parseFloat(pp[1]);
                if (isFinite(parsedPer))
                    per = parsedPer;
            } else {
                var parsedBounces = parseInt(pp[1], 10);
                if (isFinite(parsedBounces))
                    bounces = parsedBounces;
            }
        }
    }
    return {
        "name": name,
        "amp": amp,
        "per": per,
        "bounces": bounces
    };
}

/**
 * Evaluate cubic-bezier(x1, y1, x2, y2) at normalized time t in [0, 1].
 * Uses Newton-Raphson safeguarded by a monotonic bisection bracket on [0, 1].
 */
function evaluateBezier(t, x1, y1, x2, y2) {
    if (t <= 0)
        return 0;
    if (t >= 1)
        return 1;
    var lo = 0;
    var hi = 1;
    var p = t;
    for (var i = 0; i < 16; i++) {
        var mt = 1 - p;
        var bx = 3 * mt * mt * p * x1 + 3 * mt * p * p * x2 + p * p * p - t;
        if (Math.abs(bx) < 1e-7)
            break;
        if (bx < 0)
            lo = p;
        else
            hi = p;
        var dbx = 3 * mt * mt * x1 + 6 * mt * p * (x2 - x1) + 3 * p * p * (1 - x2);
        var next = Math.abs(dbx) < 1e-12 ? (0.5 * (lo + hi)) : (p - bx / dbx);
        if (!(next > lo && next < hi))
            next = 0.5 * (lo + hi);
        p = next;
    }
    var mt2 = 1 - p;
    return 3 * mt2 * mt2 * p * y1 + 3 * mt2 * p * p * y2 + p * p * p;
}

/**
 * Evaluate any easing curve string at normalized time t in [0, 1].
 */
function evaluateEasing(t, curveStr) {
    if (t <= 0)
        return 0;
    if (t >= 1)
        return 1;

    var named = parseNamedCurve(curveStr);
    if (named) {
        if (named.name === "elastic-out")
            return evaluateElasticOut(t, named.amp, named.per);
        if (named.name === "elastic-in")
            return 1 - evaluateElasticOut(1 - t, named.amp, named.per);
        if (named.name === "elastic-in-out") {
            if (t < 0.5)
                return (1 - evaluateElasticOut(1 - 2 * t, named.amp, named.per)) * 0.5;
            return evaluateElasticOut(2 * t - 1, named.amp, named.per) * 0.5 + 0.5;
        }
        if (named.name === "bounce-out")
            return evaluateBounceOut(t, named.amp, named.bounces);
        if (named.name === "bounce-in")
            return 1 - evaluateBounceOut(1 - t, named.amp, named.bounces);
        if (named.name === "bounce-in-out") {
            if (t < 0.5)
                return (1 - evaluateBounceOut(1 - 2 * t, named.amp, named.bounces)) * 0.5;
            return evaluateBounceOut(2 * t - 1, named.amp, named.bounces) * 0.5 + 0.5;
        }
        return t;
    }

    var bez = parseBezier(curveStr);
    if (!bez)
        return t;
    return evaluateBezier(t, bez.x1, bez.y1, bez.x2, bez.y2);
}

/**
 * Evaluate a damped harmonic oscillator at time t in seconds.
 * omega is natural frequency (rad/s), zeta is damping ratio in [0, 10].
 */
function evaluateSpring(t, omegaInput, zetaInput, initialVelocity) {
    if (t <= 0)
        return 0;

    var omega = Math.max(0.001, isFinite(omegaInput) ? omegaInput : DEFAULT_SPRING_OMEGA);
    var zeta = Math.max(0, Math.min(10, isFinite(zetaInput) ? zetaInput : DEFAULT_SPRING_ZETA));
    var v0 = initialVelocity || 0;

    if (Math.abs(zeta - 1) < 1e-3) {
        var decayCrit = Math.exp(-omega * t);
        return 1 - decayCrit * (1 + (omega - v0) * t);
    }
    if (zeta < 1) {
        var omegaD = omega * Math.sqrt(1 - zeta * zeta);
        var decay = Math.exp(-zeta * omega * t);
        var sinTerm = (zeta * omega - v0) / omegaD;
        return 1 - decay * (Math.cos(omegaD * t) + sinTerm * Math.sin(omegaD * t));
    }
    var disc = Math.sqrt(zeta * zeta - 1);
    var s1 = -omega * (zeta + disc);
    var s2 = -omega * (zeta - disc);
    if (Math.abs(s2 - s1) < 1e-6) {
        var decayFb = Math.exp(-omega * t);
        return 1 - decayFb * (1 + (omega - v0) * t);
    }
    var c2 = (-v0 - s1) / (s2 - s1);
    var c1 = 1 - c2;
    return 1 - (c1 * Math.exp(s1 * t) + c2 * Math.exp(s2 * t));
}

/**
 * Analytical settle time in seconds for a damped spring (omega, zeta).
 */
function estimateSettleTime(omegaInput, zetaInput, epsilon) {
    var omega = Math.max(0.001, isFinite(omegaInput) ? omegaInput : DEFAULT_SPRING_OMEGA);
    var zeta = Math.max(0, Math.min(10, isFinite(zetaInput) ? zetaInput : DEFAULT_SPRING_ZETA));
    var eps = (epsilon !== undefined && epsilon > 0) ? epsilon : DEFAULT_SETTLE_EPSILON;
    var maxT = 30;
    var critBand = 1e-3;

    function criticalFactor(band) {
        var lo = 1;
        var hi = 60;
        for (var i = 0; i < 200; ++i) {
            var mid = 0.5 * (lo + hi);
            if ((1 + mid) * Math.exp(-mid) > band)
                lo = mid;
            else
                hi = mid;
        }
        return 0.5 * (lo + hi);
    }

    var t;
    if (Math.abs(zeta - 1) < critBand) {
        t = criticalFactor(eps) / omega;
    } else if (zeta < 1) {
        var oneMinusZetaSq = Math.max(1e-6, 1 - zeta * zeta);
        t = (-Math.log(eps) - 0.5 * Math.log(oneMinusZetaSq)) / (Math.max(1e-4, zeta) * omega);
    } else {
        var disc = Math.sqrt(zeta * zeta - 1);
        var c1 = (zeta + disc) / Math.max(1e-6, 2 * disc);
        t = (-Math.log(eps) + Math.log(Math.max(1, c1))) / (omega * (zeta - disc));
    }
    if (!isFinite(t) || t < 0)
        t = maxT;
    return Math.min(t, maxT);
}

/**
 * Sample a normalized spring function t in [0, 1] over the spring's settle window.
 */
function evaluateSpringNormalized(t, omegaInput, zetaInput, epsilon) {
    if (t <= 0)
        return 0;
    var settle = estimateSettleTime(omegaInput, zetaInput, epsilon);
    var maxTime = Math.max(settle * 1.15, 0.3);
    return evaluateSpring(t * maxTime, omegaInput, zetaInput, 0);
}

/**
 * Compute padded [low, high] bounds for CurveEditor from a sampling function.
 */
function sampleBounds(sampleFn, steps) {
    var n = steps || 48;
    var lo = 0;
    var hi = 1;
    for (var i = 0; i <= n; ++i) {
        var v = sampleFn(i / n);
        if (isFinite(v)) {
            if (v < lo)
                lo = v;
            if (v > hi)
                hi = v;
        }
    }
    var span = Math.max(hi - lo, 0.1);
    var pad = span * 0.1;
    return {
        "low": Math.min(-0.15, lo - pad),
        "high": Math.max(1.15, hi + pad)
    };
}

/**
 * Canonical string representation for preset matching.
 */
function normalizeCurve(curveStr) {
    if (typeof curveStr !== "string" || curveStr.trim() === "")
        return "";
    var bez = parseBezier(curveStr);
    if (bez)
        return bez.x1.toFixed(2) + "," + bez.y1.toFixed(2) + "," + bez.x2.toFixed(2) + "," + bez.y2.toFixed(2);
    return curveStr.trim();
}

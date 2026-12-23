// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Fails for each text of a QML file that sets no weight, or that names a weight
// that the type scale does not have. A text with no weight shows at 400, and the
// scale has only 500 (Metrics.weightBody) and 600 (Metrics.weightStrong).
//
// Fails also for each text that sets no font family. Such a text has the font of
// the application, so it does not follow the font that the user selected
// (Metrics.fontUi and Metrics.fontMono).
//
//   check_text_weight [--styled-controls] DIRECTORY...
//   check_text_weight --selftest
//
// A text sets its weight with `font.weight` and its family with `font.family`, or
// it takes the whole font of another item with `font: other.font`. When that item
// is a control of Qt Quick Controls in the same file, the control must set both.
// A control that draws a text of its own, such as a MenuItem, takes the font of its
// style, and the check does not ask it for one.
//
// Everywhere in a file, in a text or not, these fail:
//   - a binding or an assignment of `font.bold`
//   - a name such as Font.Bold in the value of a name that ends with "weight"
//   - a plain number that is not 500 or 600 as the result of `font.weight` or of a
//     name that ends with "fontWeight". Any other weight, such as `edge.weight`, can
//     be something else than the weight of a font.
// The check reads the whole value, also on more lines, but not the value of a
// property: `font.weight: root.labelWeight` passes. A comparison is no result. A
// name or a number in a list, a call or a block can fail although it is no result:
// move that code to a property.
//
// Give each id of a file one use: the check does not know the scope of an inline
// component. An emoji or a symbol has no weight and no family: put a comment that starts
// with "No weight:" in the item, and say why.
//
// With --styled-controls, the controls that Phosphor.Style gives a font are
// left out. Controls of QtQuick.Controls.Basic and of QtQuick.Templates never
// get that style, so they stay in.
//
// The check reads the source, because a font that is resolved does not tell
// where its weight comes from. TextWeightTest.cmake adds it to a repository.

#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

namespace {

// The place of a comment that starts with "No weight:".
constexpr QChar kExempt(0x01);

// @p source with spaces in place of each comment and of the text of each string and
// regular expression. These two show as a pair of quotes. The length and the lines stay.
QString withoutLiterals(const QString& source)
{
    QString out = source;
    const auto blank = [&out](qsizetype from, qsizetype to) {
        for (qsizetype i = from; i < to; ++i) {
            if (out.at(i) != QLatin1Char('\n'))
                out[i] = QLatin1Char(' ');
        }
    };
    const qsizetype size = source.size();
    QChar previous;
    for (qsizetype i = 0; i < size;) {
        const QChar c = source.at(i);
        const QStringView rest = QStringView(source).sliced(i);
        if (rest.startsWith(QLatin1String("//")) || rest.startsWith(QLatin1String("/*"))) {
            const bool line = rest.at(1) == QLatin1Char('/');
            qsizetype end = line ? source.indexOf(QLatin1Char('\n'), i) : source.indexOf(QLatin1String("*/"), i + 2);
            end = end < 0 ? size : (line ? end : end + 2);
            blank(i, end);
            if (rest.sliced(2).trimmed().startsWith(QLatin1String("No weight:")))
                out[i] = kExempt;
            i = end;
            continue;
        }
        const bool quote = c == QLatin1Char('"') || c == QLatin1Char('\'') || c == QLatin1Char('`');
        // A slash after an operator or after `return` starts a regular expression.
        const bool expression = c == QLatin1Char('/')
            && (previous.isNull() || QStringLiteral("(,=:[!&|?{};>").contains(previous)
                || QStringView(source).first(i).trimmed().endsWith(QLatin1String("return")));
        if (quote || expression) {
            bool inClass = false;
            qsizetype end = i + 1;
            for (; end < size && (inClass || source.at(end) != c); ++end) {
                if (source.at(end) == QLatin1Char('\\'))
                    ++end;
                else if (expression && source.at(end) == QLatin1Char('['))
                    inClass = true;
                else if (expression && source.at(end) == QLatin1Char(']'))
                    inClass = false;
            }
            end = qMin(end + 1, size);
            blank(i, end);
            // The ends stay, so that the value before them is not empty.
            out[i] = QLatin1Char('"');
            out[end - 1] = QLatin1Char('"');
            previous = QLatin1Char('"');
            i = end;
            continue;
        }
        if (!c.isSpace())
            previous = c;
        ++i;
    }
    return out;
}

// The code of one object: its own bindings, and these with the groups in it.
struct Body
{
    QString direct;
    QString groups;
};

// The body of the object in @p code that starts at @p from, after its brace.
Body bodyFrom(const QString& code, qsizetype from)
{
    Body body;
    int depth = 1;
    for (qsizetype i = from; i < code.size() && depth > 0; ++i) {
        const QChar c = code.at(i);
        if (c == QLatin1Char('}'))
            --depth;
        if (depth == 1)
            body.direct += c;
        if (depth > 0 && depth <= 2)
            body.groups += c;
        if (c == QLatin1Char('{'))
            ++depth;
    }
    return body;
}

// The lines of the texts with no weight and with no family, and the lines of the
// bindings with a weight that is not in the scale.
struct Findings
{
    QList<int> noWeight;
    QList<int> noFamily;
    QList<int> offScale;
};

// The last character of @p code before @p end that is no space.
QChar lastBefore(QStringView code, qsizetype end)
{
    const QStringView before = code.first(end).trimmed();
    return before.isEmpty() ? QChar() : before.back();
}

// The value that starts at @p from, after the `:` or the `=`. It goes on to the next
// line inside brackets, after an operator and before one.
QStringView valueFrom(QStringView code, qsizetype from)
{
    static const QString operators = QStringLiteral("?:&|+-*/%<>=!");
    int depth = 0;
    qsizetype i = from;
    for (; i < code.size(); ++i) {
        const QChar c = code.at(i);
        if (QStringLiteral("([{").contains(c)) {
            ++depth;
        } else if (QStringLiteral(")]}").contains(c)) {
            if (depth == 0)
                break;
            --depth;
        } else if (depth == 0 && (c == QLatin1Char(';') || c == QLatin1Char(','))) {
            break;
        } else if (depth == 0 && c == QLatin1Char('\n')) {
            const QChar last = lastBefore(code.sliced(from), i - from);
            qsizetype next = i;
            while (next < code.size() && code.at(next).isSpace())
                ++next;
            const bool goesOn =
                last.isNull() || operators.contains(last) || (next < code.size() && operators.contains(code.at(next)));
            if (!goesOn)
                break;
            // Not once more for each empty line.
            i = next - 1;
        }
    }
    return code.sliced(from, i - from);
}

// If a comparison or a `case` has the operand of @p value from @p start to @p end.
bool isCompared(QStringView value, qsizetype start, qsizetype end)
{
    static const QRegularExpression before(QStringLiteral("(?:[=!<>]=|(?<!=)>|<|\\bcase)\\s*$"));
    static const QRegularExpression after(QStringLiteral("^\\s*(?:[=!]=|[<>])"));
    // The longest is `case`, with the character before it.
    const QStringView left = value.first(start).trimmed();
    return before.matchView(left.last(qMin<qsizetype>(left.size(), 5))).hasMatch()
        || after.matchView(value.sliced(end)).hasMatch();
}

// If the result of @p value can be a weight that is not in the scale. A plain number
// counts only with @p numbers.
bool isOffScale(QStringView value, bool numbers)
{
    static const QRegularExpression name(
        QStringLiteral("(?<![\\w.])(?:\\w+\\.)?Font\\.(?:Thin|ExtraLight|Light|Normal|Bold|ExtraBold|Black)\\b"));
    static const QRegularExpression number(
        QStringLiteral("(?:^|[?:|&]|\\breturn\\b)[\\s(]*(?!(?:500|600)\\b)(\\d+)\\b"));
    for (const auto& match : name.globalMatchView(value)) {
        if (!isCompared(value, match.capturedStart(), match.capturedEnd()))
            return true;
    }
    if (!numbers)
        return false;
    for (const auto& match : number.globalMatchView(value)) {
        if (!isCompared(value, match.capturedStart(1), match.capturedEnd(1)))
            return true;
    }
    return false;
}

// If @p at is in `font { }` or in `Qt.font({ })`.
bool isInFontGroup(QStringView code, qsizetype at)
{
    static const QRegularExpression opening(QStringLiteral("(?<!\\w)font\\s*(?:\\(\\s*)?$"));
    int depth = 0;
    for (qsizetype i = at - 1; i >= 0; --i) {
        if (code.at(i) == QLatin1Char('}'))
            ++depth;
        else if (code.at(i) == QLatin1Char('{') && depth-- == 0)
            return opening.matchView(code.sliced(qMax<qsizetype>(0, i - 40), qMin<qsizetype>(i, 40))).hasMatch();
    }
    return false;
}

// The lines of @p code that name a weight that is not in the scale, in a text or not.
QList<int> offScaleLines(const QString& code)
{
    static const QRegularExpression binding(
        QStringLiteral("(?:(?<=[)\\]])\\.|(?<![\\w.]))((?:\\w+\\.)*)(\\w*[wW]eight|bold)\\s*(?::|=(?!=))"));
    QList<int> lines;
    for (const auto& match : binding.globalMatch(code)) {
        // A binding never starts at a call or an index: `a ? f(0).font.bold : b` reads the value.
        if (match.capturedView().startsWith(QLatin1Char('.')) && match.capturedView().endsWith(QLatin1Char(':')))
            continue;
        // `a ? label.font.bold : b` reads it too.
        const QChar last = lastBefore(code, match.capturedStart());
        if (!last.isNull() && QStringLiteral("?&|!=<>").contains(last))
            continue;
        const QStringView path = match.capturedView(1);
        const QStringView name = match.capturedView(2);
        const bool isBold = name == QLatin1String("bold");
        const bool ofFont = (isBold || name == QLatin1String("weight"))
            && (path == QLatin1String("font.") || path.endsWith(QLatin1String(".font."))
                || (path.isEmpty() && isInFontGroup(code, match.capturedStart())));
        const bool found = isBold
            ? ofFont
            : isOffScale(valueFrom(code, match.capturedEnd()), ofFont || name.endsWith(QLatin1String("ontWeight")));
        if (found)
            lines.append(int(QStringView(code).first(match.capturedStart(2)).count(QLatin1Char('\n'))) + 1);
    }
    return lines;
}

Findings checkTexts(const QString& source, bool styledControls)
{
    static const QRegularExpression inlineType(QStringLiteral("\\bcomponent\\s+(\\w+)\\s*:"));
    static const QRegularExpression text(
        QStringLiteral("(?<![\\w.])((?:[A-Z]\\w*\\.)?)(Text|TextInput|TextEdit|TextMetrics|FontMetrics|Label|"
                       "TextField|TextArea|PlaceholderText)\\s*\\{"));
    // At the start of a binding, so that `a ? font : b` is no weight.
    static const QRegularExpression weight(
        QStringLiteral("(?:^|[{};\\n])\\s*font(?:\\.weight\\s*:|\\s*:\\s*(?:\\w+\\.)+font\\b(?!\\s*\\())"));
    static const QRegularExpression family(
        QStringLiteral("(?:^|[{};\\n])\\s*font(?:\\.family\\s*:|\\s*:\\s*(?:\\w+\\.)+font\\b(?!\\s*\\())"));
    static const QRegularExpression familyGroup(QStringLiteral("(?<![\\w.])font\\s*\\{[^{}]*(?<![\\w.])family\\s*:"));
    static const QRegularExpression control(
        QStringLiteral("(?<![\\w.])((?:[A-Z]\\w*\\.)?)(AbstractButton|Button|CheckBox|CheckDelegate|ComboBox|Control|"
                       "DelayButton|Dialog|Frame|GroupBox|"
                       "ItemDelegate|Menu|MenuBarItem|MenuItem|Page|Pane|Popup|RadioButton|RadioDelegate|RoundButton|"
                       "Slider|SpinBox|Switch|"
                       "SwipeDelegate|SwitchDelegate|TabButton|ToolButton|ToolTip|Tumbler)\\s*\\{"));
    static const QRegularExpression plainImport(
        QStringLiteral("\\bimport\\s+QtQuick\\.(?:Controls\\.Basic|Templates)\\b(?:[ \\t]+as[ \\t]+(\\w+))?"));
    static const QRegularExpression id(QStringLiteral("(?<![\\w.])id\\s*:\\s*(\\w+)"));
    static const QRegularExpression taken(QStringLiteral("(?:^|[{};\\n])\\s*font\\s*:\\s*(\\w+)\\.font\\b"));
    static const QRegularExpression group(QStringLiteral("(?<![\\w.])font\\s*\\{[^{}]*(?<![\\w.])weight\\s*:"));

    const QString code = withoutLiterals(source);
    QSet<QString> own;
    for (const auto& match : inlineType.globalMatch(code))
        own.insert(match.captured(1));

    // The prefixes of the controls that the style of the program never reaches.
    QSet<QString> plain;
    for (const auto& match : plainImport.globalMatch(code))
        plain.insert(match.hasCaptured(1) ? match.captured(1) + QLatin1Char('.') : QString());
    const auto styled = [&plain, styledControls](const QString& prefix) {
        return styledControls && !plain.contains(prefix);
    };
    const auto setsWeight = [](const Body& body) {
        return body.direct.contains(weight) || body.groups.contains(group);
    };
    const auto setsFamily = [](const Body& body) {
        return body.direct.contains(family) || body.groups.contains(familyGroup);
    };
    // The controls that Phosphor.Style gives a font.
    static const QSet<QString> styledTypes{
        QStringLiteral("Button"),       QStringLiteral("CheckBox"),   QStringLiteral("ComboBox"),
        QStringLiteral("ItemDelegate"), QStringLiteral("MenuItem"),   QStringLiteral("RadioButton"),
        QStringLiteral("Slider"),       QStringLiteral("SpinBox"),    QStringLiteral("Switch"),
        QStringLiteral("TabButton"),    QStringLiteral("ToolButton"), QStringLiteral("ToolTip"),
    };
    // The controls that set no weight in the font that a text can take.
    QSet<QString> bare;
    QSet<QString> bareFamily;
    for (const auto& match : control.globalMatch(code)) {
        const Body body = bodyFrom(code, match.capturedEnd());
        const auto name = id.match(body.direct);
        const bool fromStyle = styled(match.captured(1)) && styledTypes.contains(match.captured(2));
        if (name.hasMatch() && !fromStyle && !setsWeight(body))
            bare.insert(name.captured(1));
        if (name.hasMatch() && !fromStyle && !setsFamily(body))
            bareFamily.insert(name.captured(1));
    }

    Findings findings;
    findings.offScale = offScaleLines(code);
    for (const auto& match : text.globalMatch(code)) {
        const QString prefix = match.captured(1);
        const QString type = match.captured(2);
        // An inline component of the file has its own Text, which counts.
        if (prefix.isEmpty() && own.contains(type))
            continue;
        const bool isControl = type == QLatin1String("Label") || type == QLatin1String("TextField");
        const Body body = bodyFrom(code, match.capturedEnd());
        if (body.direct.contains(kExempt))
            continue;
        // The style gives the font.
        const bool fromStyle = isControl && styled(prefix);
        const auto owner = taken.match(body.direct);
        const auto takesFrom = [&owner](const QSet<QString>& controls) {
            return owner.hasMatch() && controls.contains(owner.captured(1));
        };
        const int line = int(QStringView(code).first(match.capturedStart()).count(QLatin1Char('\n'))) + 1;
        if (!fromStyle && (!setsWeight(body) || takesFrom(bare)))
            findings.noWeight.append(line);
        if (!fromStyle && (!setsFamily(body) || takesFrom(bareFamily)))
            findings.noFamily.append(line);
    }
    return findings;
}

int selftest()
{
    struct Case
    {
        const char* source;
        int found;
        bool styledControls = false;
    };
    const Case cases[] = {
        {"Text { text: \"a\" }", 1},
        {"Text { font.weight: Metrics.weightBody }", 0},
        {"Text { font: root.font }", 0},
        {"Text { font { family: \"a\"; weight: 500 } }", 0},
        {"Text { font { family: \"a\" } }", 1},
        // No weight, and a bold font.
        {"Text { font.bold: true }", 2},
        // The weight of an item inside is not the weight of the text.
        {"Text { Item { property int weight: 1; font.weight: 500 } }", 1},
        {"Text { Text { font.weight: 500 } }", 1},
        {"component Mine: Text { font.family: \"a\" }", 1},
        // Text in a string or a comment is no code.
        {"Item { property string a: \"Text {\" } // Text {", 0},
        {"Text { text: \"font.weight: 500\" }", 1},
        {"Text { text: a.replace(/[/\"{]/g, \"\"); font.weight: 500 }", 0},
        {"Text { text: a / b; font.weight: 500 }", 0},
        // Names that only look like a text or a weight.
        {"MyText { } Text.AlignLeft", 0},
        {"Text { other.font.weight: 500 }", 1},
        {"Text { /* No weight: an emoji */ }", 0},
        {"Text {\n // No weight: a symbol\n }", 0},
        {"Text { Item { /* No weight: an emoji */ } }", 1},
        {"Label { } T.TextField { } QQC.TextArea { } TextMetrics { }", 4},
        {"import QtQuick.Templates as T\nLabel { } QQC.Label { } T.TextField { } TextArea { }", 2, true},
        {"import QtQuick.Controls.Basic as Basic\nBasic.Label { } Label { }", 1, true},
        {"import QtQuick.Controls.Basic\nLabel { }", 1, true},
        {"PlaceholderText { }", 1},
        {"component Label: Text { font.weight: 500 } Label { }", 0},
        // A quote in a regular expression starts no string.
        {"Item { function f(s) { return /[\"]/.test(s) }\n Text { }\n }", 1},
        {"Item { property var f: s => /[\"]/.test(s)\n Text { }\n }", 1},
        // A value named font, and a font with no weight.
        {"Text { text: a ? font : b }", 1},
        {"Text { font: Qt.font({ family: \"a\" }) }", 1},
        // The scale does not have these weights.
        {"Text { font.weight: a ? Font.Bold : Font.DemiBold }", 1},
        {"Text { font.weight: Font.Normal }", 1},
        {"Text { font.weight: 400 }", 1},
        {"Text { font.weight: a ? Font.Bold : Font.Normal }", 1},
        // A text that takes the font of a control with no weight.
        {"ComboBox { id: root; contentItem: Text { font: root.font } }", 1},
        {"ComboBox { id: root; contentItem: Text { font: root.font } }", 0, true},
        {"import QtQuick.Templates as T\nT.Button { id: root; contentItem: Text { font: root.font } }", 1, true},
        {"T.Button { id: root; font.weight: 600; contentItem: Text { font: root.font } }", 0},
        {"T.Button { id: root; font.weight: 400; contentItem: Text { font: root.font } }", 1},
        // The style has no AbstractButton, so it gives it no weight.
        {"AbstractButton { id: root; contentItem: Text { font: root.font } }", 1, true},
        // The style gives no weight to a control that names another one.
        {"Label { font.weight: Font.Normal }", 1, true},
        {"Label { font.weight: 600 }", 0, true},
        {"Label { font.bold: true }", 1, true},
        {"ComboBox { id: root; font.weight: 400; contentItem: Text { font: root.font } }", 1, true},
        {"T.GroupBox { id: root; label: Text { font: root.font } }", 1},
        // The other forms of a weight that is not in the scale.
        {"Text { font.weight: 350 }", 1},
        {"Text { font.weight: 700 }", 1},
        {"Text { font.weight: 1000 }", 1},
        {"Text { font.weight: 75 }", 1},
        {"Text { font.weight: (700) }", 1},
        {"Text { font.weight: a ? (700) : 600 }", 1},
        {"Text { font.weight: 500; font.bold: true }", 1},
        {"Text { font { weight: 500; bold: true } }", 1},
        {"Text { font.weight: a ?\n Font.Normal : Font.DemiBold }", 1},
        {"Text { font.weight: width > 400 ? 600 : 500 }", 0},
        {"Text { font { weight: 400 } }", 1},
        {"Text { font { weight: 600; pixelSize: 400 } }", 0},
        {"Text { font.weight: a\n ? Font.DemiBold : Font.Normal }", 1},
        {"Text { font.weight: 600\n font.pixelSize: 400 }", 0},
    };
    int failed = 0;
    for (const Case& c : cases) {
        const Findings findings = checkTexts(QString::fromLatin1(c.source), c.styledControls);
        const auto found = findings.noWeight.size() + findings.offScale.size();
        if (found != c.found) {
            QTextStream(stderr) << c.source << ": found " << found << ", not " << c.found << '\n';
            ++failed;
        }
    }
    const Case families[] = {
        {"Text { font.weight: 500 }", 1},
        {"Text { font.family: Metrics.fontUi }", 0},
        {"Text { font { family: \"a\" } }", 0},
        {"Text { font { weight: 500 } }", 1},
        {"Text { font: root.font }", 0},
        {"Text { Item { font.family: \"a\" } }", 1},
        {"Text { text: \"font.family: a\" }", 1},
        {"Text { /* No weight: an emoji */ }", 0},
        {"component Mine: Text { font.family: \"a\" } Mine { }", 0},
        {"Label { }", 1},
        {"Label { }", 0, true},
        {"T.Button { id: root; font.weight: 600; contentItem: Text { font: root.font } }", 1},
        {"T.Button { id: root; font.family: \"a\"; contentItem: Text { font: root.font } }", 0},
        {"ComboBox { id: root; contentItem: Text { font: root.font } }", 0, true},
    };
    for (const Case& c : families) {
        const auto found = checkTexts(QString::fromLatin1(c.source), c.styledControls).noFamily.size();
        if (found != c.found) {
            QTextStream(stderr) << c.source << ": found " << found << " with no family, not " << c.found << '\n';
            ++failed;
        }
    }
    const Case names[] = {
        {"Text { font.bold: true }", 1},
        {"Button { font.bold: true }", 1},
        {"MyLabel { font.bold: root.active }", 1},
        {"PropertyChanges { label.font.bold: true }", 1},
        {"Item { font { pixelSize: 12; bold: true } }", 1},
        {"Item { property font f: Qt.font({ pixelSize: 12, bold: true }) }", 1},
        {"Item { function f() { label.font.bold = true } }", 1},
        {"Item { property int fontWeight: Font.Bold }", 1},
        {"Item { property int fontWeight: root.set ? root.weight : Font.Black }", 1},
        {"Text { font.weight: { return Font.Bold } }", 1},
        {"Text { font.weight: root.weight || QtQuick.Font.Normal }", 1},
        {"Item { property int fontWeight: Font.DemiBold; property bool bold: true }", 0},
        {"Item { property bool same: label.font.bold === true }", 0},
        {"Item { property string s: \"font.bold: true\" } // font.bold: true", 0},
        {"Item { property real weight: 700 }", 0},
        // A value on more lines.
        {"Item { property int fontWeight: root.w ?\n Font.Bold : Font.DemiBold }", 1},
        {"Item { property int fontWeight: root.w ||\n Font.Bold }", 1},
        {"Item { property int fontWeight:\n Font.Bold }", 1},
        {"Item { property int fontWeight: Math.max(\n Font.Bold, 3) }", 1},
        {"Text { font.weight: {\n if (x)\n return Font.Bold;\n return 600; } }", 1},
        {"Item { property int fontWeight: 600\n property int cap: Font.Bold }", 0},
        // A number.
        {"Button { font.weight: 700 }", 1},
        {"PropertyChanges { target: t; font.weight: 700 }", 1},
        {"Item { function f() { t.font.weight = 700 } }", 1},
        {"Item { property int fontWeight: 700 }", 1},
        {"Item { property font f: Qt.font({ family: \"a\", weight: 700 }) }", 1},
        {"Text { font.weight: root.w || 700 }", 1},
        {"Text { font.weight: { return 400 } }", 1},
        {"Text { font.weight: on &&\n sel ? 600 : 400 }", 1},
        {"Text { font.weight: a ? w[0] : 600.0 }", 0},
        // A comparison is no result, and neither is a read.
        {"Item { property int fontWeight: w >= Font.Bold ? 600 : 500 }", 0},
        {"Text { font.weight: root.w === Font.Bold ? 600 : 500 }", 0},
        {"Text { font.weight: Font.Bold <= root.w ? 600 : 500 }", 0},
        {"Text { font.weight: 2 > x ? 600 : 500 }", 0},
        {"Text { font.weight: b ? 700 > x ? 600 : 500 : 500 }", 0},
        {"Item { property var fontWeight: () => Font.Bold }", 1},
        {"Item { function f(weight: int): bool { return weight === Font.Bold } }", 0},
        {"Item { property bool b: on ? label.font.bold : false }", 0},
        {"Item { property bool b: on\n ? label.font.bold : false }", 0},
        {"Item { property bool b: on ? r.itemAt(0).font.bold : false }", 0},
        {"Item { property int c: on ? list[0].font.weight : 400 }", 0},
        {"Item { property var v: ({ weight: 1, cap: Font.Bold }) }", 0},
        {"Text { font.weight: { switch (w) { case Font.Bold: return 600 } return 500 } }", 0},
        {"Text { font.weight: a && 700 }", 1},
        // A string ends the line before, or it is the value.
        {"Text { text: root.title || \"\"\n font.bold: true }", 1},
        {"Text { visible: t !== ''\n font.weight: Font.Bold }", 1},
        {"Text { visible: /a/.test(t) && `b`\n font.weight: 700 }", 1},
        {"Item { property string fontWeight: \"\"\n property int size: 12 }", 0},
        // A path that starts at a call or an index.
        {"Item { function f() { r.itemAt(0).font.bold = true; a[0].font.weight = 700 } }", 2},
        // Only the weight of a font has the scale.
        {"Item { edge.weight: 3; edge.bold: true }", 0},
        {"Item { font { Item { } bold: true } }", 1},
    };
    for (const Case& c : names) {
        const auto found = checkTexts(QString::fromLatin1(c.source), c.styledControls).offScale.size();
        if (found != c.found) {
            QTextStream(stderr) << c.source << ": found " << found << " not in the scale, not " << c.found << '\n';
            ++failed;
        }
    }
    // The line is the one of the name.
    const QList<int> lines =
        checkTexts(QStringLiteral("Text {\n font.weight:\n 700\n\n font.bold: true\n}"), false).offScale;
    if (lines != QList<int>{2, 5}) {
        QTextStream(stderr) << "a wrong line\n";
        ++failed;
    }
    // A value of any length.
    const QString large = QStringLiteral("Text { font.weight: f(") + QStringLiteral("1, ").repeated(20000)
        + QStringLiteral("Font.Bold) }");
    if (checkTexts(large, false).offScale.size() != 1) {
        QTextStream(stderr) << "a large value: not found\n";
        ++failed;
    }
    return failed;
}

} // namespace

int main(int argc, char* argv[])
{
    QStringList arguments;
    for (int i = 1; i < argc; ++i)
        arguments.append(QString::fromLocal8Bit(argv[i]));
    if (arguments.removeAll(QStringLiteral("--selftest")) > 0)
        return selftest() > 0 ? 1 : 0;
    const bool styledControls = arguments.removeAll(QStringLiteral("--styled-controls")) > 0;

    QTextStream out(stdout);
    if (arguments.isEmpty()) {
        out << "no directory\n";
        return 1;
    }
    int files = 0;
    int found = 0;
    for (const QString& directory : std::as_const(arguments)) {
        const int before = files;
        QDirIterator it(directory, {QStringLiteral("*.qml")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QFile file(it.next());
            if (!file.open(QIODevice::ReadOnly)) {
                out << file.fileName() << ": " << file.errorString() << '\n';
                return 1;
            }
            ++files;
            const Findings findings = checkTexts(QString::fromUtf8(file.readAll()), styledControls);
            for (const int line : findings.noWeight) {
                out << file.fileName() << ':' << line
                    << ": this text has no weight: set Metrics.weightBody or weightStrong\n";
            }
            for (const int line : findings.noFamily) {
                out << file.fileName() << ':' << line
                    << ": this text has no font family: set Metrics.fontUi or Metrics.fontMono\n";
            }
            for (const int line : findings.offScale) {
                out << file.fileName() << ':' << line
                    << ": this weight is not in the scale: use Metrics.weightBody or weightStrong\n";
            }
            found += int(findings.noWeight.size() + findings.noFamily.size() + findings.offScale.size());
        }
        // A wrong directory must not pass.
        if (files == before) {
            out << "no QML file in: " << directory << '\n';
            return 1;
        }
    }
    out << files << " files, " << found << " problems with the font of a text\n";
    return found > 0 ? 1 : 0;
}

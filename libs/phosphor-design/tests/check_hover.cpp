// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Fails for each control of a QML file that a user can press and that does not use
// the pointer. Such a control does not show that it can be pressed.
//
//   check_hover DIRECTORY...
//   check_hover --selftest
//
// The check reads the controls of QtQuick.Templates and of QtQuick.Controls.Basic, because
// they have no look, or no look of the design. It also reads the AbstractButton of
// QtQuick.Controls, which no style draws. Phosphor.Style shows the pointer itself. A
// control passes when one of these is true:
//   - Its code, with the items in it, names `hovered`, or has a HoverHandler.
//   - Other code of the file reads `hovered` of its id, for example an item below it.
//   - It has `hoverEnabled: false`, because it has nothing to show.
//
// The check does not know what the control does with `hovered`. A control that uses it for a
// tooltip only passes. It also does not find an item with a TapHandler or a MouseArea, because
// many of these are no control. It does not read a MenuItem, because a menu shows the pointer with
// `highlighted`, and it does not read a ScrollBar. A Connections with the control as its target
// does not count. HoverTest.cmake adds the check to a repository.

#include "QmlSource.h"

#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

namespace {

// The object in @p code that starts at @p from, after its brace, with the items in it.
QStringView objectFrom(QStringView code, qsizetype from)
{
    int depth = 1;
    qsizetype i = from;
    for (; i < code.size() && depth > 0; ++i) {
        if (code.at(i) == QLatin1Char('{'))
            ++depth;
        else if (code.at(i) == QLatin1Char('}'))
            --depth;
    }
    return code.sliced(from, i - from);
}

// The id of @p object, but not the one of an item in it.
QString idOf(QStringView object)
{
    static const QRegularExpression id(QStringLiteral("(?<![\\w.])id\\s*:\\s*(\\w+)"));
    for (const auto& match : id.globalMatchView(object)) {
        const QStringView before = object.first(match.capturedStart());
        if (before.count(QLatin1Char('{')) == before.count(QLatin1Char('}')))
            return match.captured(1);
    }
    return {};
}

// The lines of the controls that do not use the pointer.
QList<int> controlsWithoutHover(const QString& source)
{
    static const QRegularExpression import(
        QStringLiteral("\\bimport\\s+QtQuick\\.(Controls(?:\\.Basic)?|Templates)\\b(?!\\.)(?:[ \\t]+[\\d.]+)?"
                       "(?:[ \\t]+as[ \\t]+(\\w+))?"));
    static const QRegularExpression control(
        QStringLiteral("(?<![\\w.])((?:[A-Z]\\w*\\.)?)(AbstractButton|Button|CheckBox|CheckDelegate|ComboBox|"
                       "DelayButton|Dial|ItemDelegate|RadioButton|RadioDelegate|RangeSlider|RoundButton|Slider|"
                       "SpinBox|SwipeDelegate|Switch|SwitchDelegate|TabButton|TextArea|TextField|ToolButton)\\s*\\{"));
    static const QRegularExpression pointer(
        QStringLiteral("\\b(?:hovered|onHoveredChanged)\\b|\\bHoverHandler\\b|\\bhoverEnabled\\s*:\\s*false\\b"));

    const QString code = withoutLiterals(source);
    QSet<QString> prefixes;
    // The style gives a look to each control of QtQuick.Controls, but not to an AbstractButton.
    QSet<QString> styled;
    for (const auto& match : import.globalMatch(code)) {
        const QString prefix = match.hasCaptured(2) ? match.captured(2) + QLatin1Char('.') : QString();
        (match.captured(1) == QLatin1String("Controls") ? styled : prefixes).insert(prefix);
    }

    QList<int> lines;
    for (const auto& match : control.globalMatch(code)) {
        if (!prefixes.contains(match.captured(1))
            && !(styled.contains(match.captured(1)) && match.captured(2) == QLatin1String("AbstractButton")))
            continue;
        const QStringView object = objectFrom(code, match.capturedEnd());
        if (object.contains(pointer))
            continue;
        const QString id = idOf(object);
        if (!id.isEmpty()
            && code.contains(QRegularExpression(QStringLiteral("(?<![\\w.])%1\\??\\.hovered\\b").arg(id))))
            continue;
        lines.append(int(QStringView(code).first(match.capturedStart()).count(QLatin1Char('\n'))) + 1);
    }
    return lines;
}

int selftest()
{
    struct Case
    {
        const char* source;
        QList<int> lines;
    };
    const Case cases[] = {
        {"import QtQuick.Templates as T\nT.Button { }", {2}},
        {"import QtQuick.Templates as T\nItem {\n T.Slider { id: a }\n T.TextField { } }", {3, 4}},
        {"import QtQuick.Templates\nButton { }", {2}},
        {"import QtQuick.Controls.Basic as Basic\nBasic.Button { }", {2}},
        {"import QtQuick.Templates as T\nT.Button { background: Rectangle { color: hovered ? a : b } }", {}},
        {"import QtQuick.Templates as T\nT.Button { HoverHandler { } }", {}},
        {"import QtQuick.Templates as T\nT.Button { onHoveredChanged: a() }", {}},
        {"import QtQuick.Templates as T\nT.Button { hoverEnabled: false }", {}},
        {"import QtQuick.Templates as T\nT.Button { hoverEnabled: true }", {2}},
        // Another item reads the id of the control.
        {"import QtQuick.Templates as T\nItem { A { on: b.hovered } T.Button { id: b } }", {}},
        {"import QtQuick.Templates as T\nItem { A { on: b?.hovered ?? false } T.Button { id: b } }", {}},
        {"import QtQuick.Templates as T\nItem { A { on: c.hovered } T.Button { id: b } }", {2}},
        {"import QtQuick.Templates as T\nItem { A { on: x.b.hovered } T.Button { id: b } }", {2}},
        // The id of an item in the control is not the id of the control.
        {"import QtQuick.Templates as T\nItem { A { on: c.hovered } T.Button { C { id: c } } }", {2}},
        {"import QtQuick.Templates as T\nItem { A { on: b.hovered } T.Button { C { id: c } id: b } }", {}},
        // The pointer of the control before is not the one of the next control.
        {"import QtQuick.Templates as T\nItem { T.Button { on: hovered }\n T.Button { } }", {3}},
        // Text in a string or a comment is no code.
        {"import QtQuick.Templates as T\nT.Button { text: \"hovered\" } // hovered", {2}},
        {"import QtQuick.Templates as T\nItem { property string a: \"T.Button {\" } // T.Button {", {}},
        // These have a look, or are no control.
        {"import QtQuick.Controls\nButton { }", {}},
        {"import QtQuick.Controls\nAbstractButton { }", {2}},
        {"import QtQuick.Controls.Material as M\nItem { AbstractButton { } }", {}},
        {"import QtQuick.Controls as C\nItem { C.AbstractButton { }\n AbstractButton { } }", {2}},
        {"import QtQuick.Controls\nAbstractButton { HoverCover { shown: hovered } }", {}},
        {"import QtQuick.Templates as T\nimport Phosphor.Style as Style\nStyle.Button { } Button { }", {}},
        {"import QtQuick.Templates as T\nT.Popup { } T.Control { } T.ButtonGroup { } MyButton { }", {}},
    };
    int failed = 0;
    for (const Case& c : cases) {
        if (controlsWithoutHover(QString::fromLatin1(c.source)) != c.lines) {
            QTextStream(stderr) << c.source << ": a wrong result\n";
            ++failed;
        }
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
            const QList<int> lines = controlsWithoutHover(QString::fromUtf8(file.readAll()));
            for (const int line : lines) {
                out << file.fileName() << ':' << line
                    << ": this control does not show the pointer: use its `hovered`, for example with Theme.hover\n";
            }
            found += int(lines.size());
        }
        // A wrong directory must not pass.
        if (files == before) {
            out << "no QML file in: " << directory << '\n';
            return 1;
        }
    }
    out << files << " files, " << found << " controls that do not show the pointer\n";
    return found > 0 ? 1 : 0;
}

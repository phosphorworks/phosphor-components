// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// What the checks of the QML source share.

#pragma once

#include <QString>

// @p source with spaces in place of each comment and of the text of each string and
// regular expression. These two show as a pair of quotes. The length and the lines stay.
// A comment that starts with @p marker has @p mark in its first place.
inline QString withoutLiterals(const QString& source, QLatin1String marker = {}, QChar mark = {})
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
            if (!marker.isEmpty() && rest.sliced(2).trimmed().startsWith(marker))
                out[i] = mark;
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

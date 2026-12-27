// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Palette puts the items in groups while the field is empty: a heading is
// above the first item of each group, and the list is higher by the height of
// the headings. While the user types, the list has no headings. The tone of an
// item colors its text. The marker shows the current item, and the marks of an
// item underline the characters that matched. The field takes the name that
// the owner gives it for a screen reader.

#include "QmlScene.h"

#include <QtCore/QSet>
#include <QtGui/QAccessible>
#include <QtGui/QColor>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestPalette : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void groups()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Palette {
        objectName: "palette"
        width: 520
        rows: 12
        model: [
            { text: "New tab", group: "Tabs" },
            { text: "Close the tab", group: "Tabs" },
            { text: "Split to the right", group: "Panes" },
            { text: "Split down", group: "Panes" },
            { text: "Find", group: "Text" }
        ]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QVERIFY(palette);
        s.settle();
        auto headings = [&] {
            QStringList out;
            for (QQuickItem* item : QmlScene::descendants(palette)) {
                if (item->objectName() == QLatin1String("heading") && item->isVisible()) {
                    out << item->property("text").toString();
                }
            }
            return out;
        };
        QCOMPARE(headings(), (QStringList{QStringLiteral("Tabs"), QStringLiteral("Panes"), QStringLiteral("Text")}));
        const qreal grouped = palette->implicitHeight();

        // While the user types, the list is in the order of the rank.
        palette->setProperty("query", QStringLiteral("t"));
        s.settle();
        QVERIFY(headings().isEmpty());
        QVERIFY(palette->implicitHeight() < grouped);

        // A list with no groups has no headings.
        palette->setProperty("query", QString());
        palette->setProperty("model", QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Find")}}});
        s.settle();
        QVERIFY(headings().isEmpty());
    }

    void tones()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Item {
        objectName: "theme"
        property color text: Theme.text
        property color muted: Theme.muted
        property color accent: Theme.accent
        property color success: Theme.success
        property color warning: Theme.warning
        property color danger: Theme.danger
    }
    Palette {
        objectName: "palette"
        width: 520
        rows: 12
        model: [
            { text: "plain" },
            { text: "muted", tone: "muted" },
            { text: "accent", tone: "accent" },
            { text: "success", tone: "success" },
            { text: "warning", tone: "warning" },
            { text: "danger", tone: "danger" },
            { text: "loud", tone: "loud" }
        ]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QQuickItem* theme = s.item(QStringLiteral("theme"));
        QVERIFY(palette && theme);
        s.settle();
        QMap<QString, QColor> colors;
        for (QQuickItem* item : QmlScene::descendants(palette))
            if (item->objectName() == QLatin1String("itemText"))
                colors.insert(item->property("text").toString(), item->property("color").value<QColor>());
        QCOMPARE(colors.size(), 7);
        // The six colors differ, so a swapped tone cannot pass.
        QSet<QRgb> distinct;
        for (const char* name : {"text", "muted", "accent", "success", "warning", "danger"})
            distinct.insert(theme->property(name).value<QColor>().rgba());
        QCOMPARE(distinct.size(), 6);
        const auto themed = [&](const char* name) {
            return theme->property(name).value<QColor>();
        };
        QCOMPARE(colors.value(QStringLiteral("plain")), themed("text"));
        QCOMPARE(colors.value(QStringLiteral("loud")), themed("text"));
        for (const char* tone : {"muted", "accent", "success", "warning", "danger"})
            QCOMPARE(colors.value(QString::fromLatin1(tone)), themed(tone));
    }

    // The description of the current item is one line below the list. The line
    // keeps its place for an item with none, and it is gone when no item has one.
    void description()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    readonly property real line: Metrics.gap + Metrics.lineLabel

    Palette {
        objectName: "palette"
        width: 320
        model: [
            { text: "Deploy", description: "Sends the build to the server" },
            { text: "Clean" },
            { text: "Stop", description: "Ends it\nand its logs" },
            { text: "Logs", description: "Opens the <b>logs</b> of each server, the oldest first, in a split below\nand follows them until you close it" }
        ]
        footerHints: [{ keys: ["Esc"], label: "Close" }]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QVERIFY(palette);
        s.settle();
        QQuickItem* line = s.item(QStringLiteral("description"));
        QVERIFY(line);
        QQuickItem* list = nullptr;
        for (QQuickItem* item : QmlScene::descendants(palette))
            if (item->inherits("QQuickListView"))
                list = item;
        QVERIFY(list);
        QQuickItem* footer = s.item(QStringLiteral("paletteFooter"));
        const qreal height = palette->implicitHeight();
        const auto shown = [&] {
            return line->property("text").toString();
        };
        QVERIFY(line->isVisible());
        QCOMPARE(shown(), QStringLiteral("Sends the build to the server"));
        QVERIFY(line->y() >= list->y() + list->height());
        QVERIFY(line->y() + line->height() <= footer->y());
        palette->setProperty("current", 1);
        QCOMPARE(shown(), QString());
        QCOMPARE(palette->implicitHeight(), height);
        QVERIFY(line->isVisible());
        palette->setProperty("current", 2);
        QCOMPARE(shown(), QStringLiteral("Ends it and its logs"));
        palette->setProperty("current", 3);
        s.settle();
        QVERIFY(shown().contains(QLatin1String("<b>")));
        QVERIFY(line->property("truncated").toBool());
        QCOMPARE(line->property("lineCount").toInt(), 1);
        QCOMPARE(palette->implicitHeight(), height);

        // A screen reader gets it with the item.
        QStringList described;
        for (QQuickItem* row : QmlScene::withProperty(palette, "isCurrent")) {
            QAccessibleInterface* reader = QAccessible::queryAccessibleInterface(row);
            QVERIFY(reader);
            described << reader->text(QAccessible::Description).section(u' ', 0, 0);
        }
        QCOMPARE(described,
                 (QStringList{QStringLiteral("Sends"), QString(), QStringLiteral("Ends"), QStringLiteral("Opens")}));

        // A lower palette has a shorter list, and the line stays in it.
        palette->setHeight(height - 40);
        QVERIFY(line->y() >= list->y() + list->height());
        QVERIFY(footer->y() + footer->height() <= palette->height());
        // With no room for a row, the footer keeps its place and the line goes.
        palette->setHeight(100);
        s.settle();
        QCOMPARE(list->height(), 0.0);
        QVERIFY(!line->isVisible());
        QVERIFY(footer->y() + footer->height() <= palette->height());
        palette->setHeight(height);
        s.settle();
        QVERIFY(line->isVisible());

        // No item matches: the search icon and the footer, and no line.
        const QVariant model = palette->property("model");
        palette->setProperty("query", QStringLiteral("zed"));
        palette->setProperty("model", QVariantList{});
        s.settle();
        QVERIFY(!line->isVisible());
        QVERIFY(palette->implicitHeight() < height);
        palette->setProperty("query", QString());
        palette->setProperty("model", model);
        s.settle();
        QVERIFY(line->isVisible());

        palette->setProperty("model", QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Clean")}}});
        s.settle();
        QVERIFY(!line->isVisible());
        const qreal none = palette->implicitHeight();
        palette->setProperty("model",
                             QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Clean")},
                                                      {QStringLiteral("description"), QStringLiteral("Removes it")}}});
        s.settle();
        QCOMPARE(palette->implicitHeight(), none + s.value("line").toReal());
    }

    // An owner that makes the palette lower than its implicit height gets a shorter list, and the text of an
    // item is plain text.
    void lowerThanImplicit()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Palette {
        objectName: "palette"
        width: 520
        height: 200
        rows: 12
        model: [
            { text: "<b>one</b>" }, { text: "two" }, { text: "three" }, { text: "four" }, { text: "five" },
            { text: "six" }, { text: "seven" }, { text: "eight" }, { text: "nine" }, { text: "ten" }
        ]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QVERIFY(palette);
        s.settle();
        QVERIFY(palette->implicitHeight() > 200);
        QQuickItem* list = nullptr;
        for (QQuickItem* item : QmlScene::descendants(palette))
            if (item->inherits("QQuickListView"))
                list = item;
        QVERIFY(list);
        QCOMPARE(list->y() + list->height(), 200.0);
        for (QQuickItem* item : QmlScene::descendants(palette))
            if (item->objectName() == QLatin1String("itemText") && item->property("text").toString().startsWith(u'<'))
                QCOMPARE(item->property("textFormat").toInt(), 0); // Text.PlainText
    }

    // The field has the placeholder as its name for a screen reader, or the
    // accessibleName that the owner gives.
    void accessibleName()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 400

    Palette {
        id: plain
        width: 520
        placeholderText: "Type to filter"
    }
    Palette {
        id: named
        width: 520
        placeholderText: "Type to filter"
        accessibleName: "Tasks: active"
    }
}
)"));
        s.settle();
        // The name of each field, as the accessible attached object has it.
        QStringList names;
        for (QQuickItem* item : QmlScene::descendants(s.window()->contentItem()))
            if (item->objectName() == QLatin1String("paletteField"))
                names << QQmlProperty::read(item, QStringLiteral("Accessible.name"), qmlContext(item)).toString();
        QCOMPARE(names, (QStringList{QStringLiteral("Type to filter"), QStringLiteral("Tasks: active")}));
    }

    // With marker, only the current item has the bar. The marks of an item underline those characters,
    // and every other character stays as it is: a mark never makes markup of the text.
    void markerAndMarks()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Palette {
        objectName: "palette"
        width: 520
        marker: true
        current: 1
        model: [
            { text: "Free slot 1" },
            { text: "<b>slots</b> & more", marks: [3, 4, 5, 6] },
            { text: "plain", marks: [] },
            { text: "out", marks: [9, -1, 1.5] },
            { text: "  a  b", marks: [3] },
            { text: "a\u{1F600}b", marks: [2] },
            { text: "a\u00A0\u00A0b", marks: [0] }
        ]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QVERIFY(palette);
        s.settle();
        int markers = 0;
        QStringList texts;
        QList<int> formats;
        for (QQuickItem* item : QmlScene::descendants(palette)) {
            if (item->objectName() == QLatin1String("marker") && item->isVisible())
                ++markers;
            if (item->objectName() == QLatin1String("itemText")) {
                texts << item->property("text").toString();
                formats << item->property("textFormat").toInt();
            }
        }
        QCOMPARE(markers, 1);
        QCOMPARE(texts.size(), 7);
        // Text.StyledText is 4, Text.PlainText is 0.
        QCOMPARE(formats.at(1), 4);
        QVERIFY(texts.at(1).startsWith(QLatin1String("&lt;b&gt;<u><font color=")));
        // One run of marks is one range.
        QCOMPARE(texts.at(1).count(QLatin1String("<u>")), 1);
        QVERIFY(texts.at(1).endsWith(QLatin1String("&lt;/b&gt;&nbsp;&amp;&nbsp;more")));
        QCOMPARE(texts.at(0), QStringLiteral("Free slot 1"));
        QCOMPARE(formats.at(0), 0);
        QCOMPARE(formats.at(2), 0);
        // Marks outside the text, or not whole numbers, are no marks.
        QCOMPARE(texts.at(3), QStringLiteral("out"));
        QCOMPARE(formats.at(3), 0);
        // White space stays as the plain text has it.
        QVERIFY(texts.at(4).startsWith(QLatin1String("&nbsp;&nbsp;a<u>")));
        QVERIFY(texts.at(4).endsWith(QLatin1String("&nbsp;</font></u>&nbsp;b")));
        // A mark on half of a surrogate pair marks the whole character.
        QVERIFY(texts.at(5).contains(QStringLiteral("\U0001F600</font></u>")));
        // Other white space is an entity, which StyledText does not join.
        QVERIFY(texts.at(6).endsWith(QLatin1String("</font></u>&#160;&#160;b")));

        palette->setProperty("marker", false);
        s.settle();
        markers = 0;
        for (QQuickItem* item : QmlScene::descendants(palette))
            if (item->objectName() == QLatin1String("marker") && item->isVisible())
                ++markers;
        QCOMPARE(markers, 0);
    }

    // highlightQuery underlines contiguous and fuzzy query matches safely with
    // HTML escaping, matchRanges underlines explicit ranges, and highlightQuery
    // defaults to false for backward compatibility.
    void highlightQueryAndMatchRanges()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Palette {
        objectName: "palette"
        width: 520
        query: "<b>"
        model: [
            { text: "Run <b> & test" },
            { text: "Split to right" },
            { text: "Range <one> & two", matchRanges: [[6, 11]] },
            { text: "Object range", matchRanges: [{ start: 0, length: 6 }, { start: 7, end: 12 }] },
            { text: "Explicit marks win", marks: [0], matchRanges: [[9, 14]] },
            { text: "Invalid range", matchRanges: [[-5, 3], [50, 60], { start: 99, length: 2 }] }
        ]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QVERIFY(palette);
        s.settle();

        auto readRows = [&] {
            QList<QPair<QString, int>> out;
            for (QQuickItem* item : QmlScene::descendants(palette)) {
                if (item->objectName() == QLatin1String("itemText")) {
                    out << qMakePair(item->property("text").toString(), item->property("textFormat").toInt());
                }
            }
            return out;
        };

        // Default highlightQuery is false: row 0 stays PlainText, while explicit matchRanges / marks work.
        auto rows = readRows();
        QCOMPARE(rows.size(), 6);
        QCOMPARE(rows[0].first, QStringLiteral("Run <b> & test"));
        QCOMPARE(rows[0].second, 0); // Text.PlainText
        QCOMPARE(rows[1].second, 0);
        // Row 2: matchRanges [[6, 11]] underlines "<one>" with HTML escaping.
        QCOMPARE(rows[2].second, 4); // Text.StyledText
        QVERIFY(rows[2].first.contains(QLatin1String("&lt;one&gt;</font></u>")));
        QVERIFY(rows[2].first.endsWith(QLatin1String("&nbsp;&amp;&nbsp;two")));
        // Row 3: { start, length } and { start, end } produce two underlined runs.
        QCOMPARE(rows[3].second, 4);
        QCOMPARE(rows[3].first.count(QLatin1String("<u>")), 2);
        // Row 4: explicit marks take precedence over matchRanges (only index 0 marked).
        QCOMPARE(rows[4].second, 4);
        QVERIFY(rows[4].first.startsWith(QLatin1String("<u><font color=")));
        QVERIFY(rows[4].first.contains(QLatin1String("E</font></u>xplicit")));
        // Row 5: negative start clamped to 0, out-of-range ignored.
        QCOMPARE(rows[5].second, 4);
        QVERIFY(rows[5].first.contains(QLatin1String("Inv</font></u>alid")));

        // Turn on highlightQuery: row 0 now highlights "<b>" safely escaped.
        palette->setProperty("highlightQuery", true);
        s.settle();
        rows = readRows();
        QCOMPARE(rows.size(), 6);
        QCOMPARE(rows[0].second, 4);
        QVERIFY(rows[0].first.contains(QLatin1String("&lt;b&gt;</font></u>")));
        QVERIFY(rows[0].first.endsWith(QLatin1String("&nbsp;&amp;&nbsp;test")));
        // Row 1 does not match "<b>", stays PlainText.
        QCOMPARE(rows[1].second, 0);

        // Fuzzy subsequence query "str" highlights S, t, r in "Split to right".
        palette->setProperty("query", QStringLiteral("str"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows.size(), 6);
        QCOMPARE(rows[1].second, 4);
        QCOMPARE(rows[1].first.count(QLatin1String("<u>")), 3);

        // Overlapping ranges merge into one run, and C++ QVariantList ranges work.
        const QVariantList cppRanges{QVariantList{0, 4}, QVariantList{2, 6}};
        palette->setProperty("model",
                             QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Overlap")},
                                                      {QStringLiteral("matchRanges"), cppRanges}}});
        s.settle();
        rows = readRows();
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows[0].second, 4);
        QCOMPARE(rows[0].first.count(QLatin1String("<u>")), 1);
        QVERIFY(rows[0].first.contains(QLatin1String("Overla</font></u>p")));
    }

    // footerHints stays hidden with zero height when empty. When populated, it
    // renders keycaps and plain-text labels without overlapping the list.
    void footerHints()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Palette {
        objectName: "palette"
        width: 520
        rows: 8
        model: [
            { text: "One" }, { text: "Two" }, { text: "Three" },
            { text: "Four" }, { text: "Five" }, { text: "Six" }
        ]
    }
}
)"));
        QQuickItem* palette = s.item(QStringLiteral("palette"));
        QQuickItem* footer = s.item(QStringLiteral("paletteFooter"));
        QVERIFY(palette && footer);
        s.settle();

        const qreal heightWithoutFooter = palette->implicitHeight();
        QVERIFY(!footer->isVisible());
        QCOMPARE(footer->implicitHeight(), 0.0);

        palette->setProperty("footerHints",
                             QVariantList{QVariantMap{{QStringLiteral("keys"),
                                                       QStringList{QStringLiteral("Up"), QStringLiteral("Down")}},
                                                      {QStringLiteral("label"), QStringLiteral("Navigate")}},
                                          QVariantMap{{QStringLiteral("keys"), QStringList{QStringLiteral("Enter")}},
                                                      {QStringLiteral("label"), QStringLiteral("<b>Run</b>")}}});
        s.settle();

        QVERIFY(footer->isVisible());
        QVERIFY(footer->implicitHeight() > 0.0);
        QVERIFY(palette->implicitHeight() > heightWithoutFooter);

        QStringList labels;
        for (QQuickItem* child : QmlScene::descendants(footer)) {
            if (child->objectName() == QLatin1String("paletteFooterLabel")) {
                labels << child->property("text").toString();
                QCOMPARE(child->property("textFormat").toInt(), 0); // Text.PlainText
            }
        }
        QCOMPARE(labels, (QStringList{QStringLiteral("Navigate"), QStringLiteral("<b>Run</b>")}));
        QCOMPARE(QmlScene::withProperty(footer, "lit").size(), 3);

        // Constrain height below implicitHeight: list shrinks so it never overlaps footer.
        QVERIFY(palette->implicitHeight() > 220.0);
        palette->setProperty("height", 220);
        s.settle();
        QQuickItem* list = nullptr;
        for (QQuickItem* child : QmlScene::descendants(palette)) {
            if (child->inherits("QQuickListView")) {
                list = child;
                break;
            }
        }
        QVERIFY(list);
        QVERIFY(list->y() + list->height() <= footer->y());
        QVERIFY(footer->y() + footer->height() <= 220.0);

        // Clearing footerHints hides the footer and restores original implicitHeight.
        palette->setProperty("footerHints", QVariantList{});
        s.settle();
        QVERIFY(!footer->isVisible());
        QCOMPARE(palette->implicitHeight(), heightWithoutFooter);
    }
};

QTEST_MAIN(TestPalette)
#include "test_palette.moc"

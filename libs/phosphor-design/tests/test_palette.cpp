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
#include <QtGui/QInputMethodEvent>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>
#include <QtTest/QSignalSpy>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

/// A palette with 20 items, of which 4 show, and with the focus on its field.
struct PointedList
{
    QmlScene scene;
    QQuickItem* palette = nullptr;
    QQuickItem* list = nullptr;

    bool load()
    {
        if (!scene.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 800

    Palette {
        property int start: 0
        property bool needsText: false
        objectName: "palette"
        width: 520
        rows: 4
        model: needsText && query === "" ? [] : Array.from({ length: 20 }, (_, i) => ({ text: "Item " + (start + i) + query }))
    }
}
)")) {
            return false;
        }
        palette = scene.item(QStringLiteral("palette"));
        if (!palette) {
            return false;
        }
        scene.settle();
        for (QQuickItem* item : QmlScene::descendants(palette)) {
            if (item->inherits("QQuickListView")) {
                list = item;
            }
        }
        QMetaObject::invokeMethod(palette, "takeFocus");
        frames();
        return list && list->height() == 4 * 44;
    }

    /// The place of a row that shows, in the window.
    QPoint at(int row) const
    {
        return palette->mapToScene(QPointF(100, list->y() + row * 44 + 20)).toPoint();
    }

    /// Moves the pointer over a row, in two steps as a mouse does.
    void moveTo(int row) const
    {
        QTest::mouseMove(scene.window(), at(row) + QPoint(5, 0));
        QTest::mouseMove(scene.window(), at(row));
    }

    int current() const
    {
        return palette->property("current").toInt();
    }

    /// The scene gives the hover again with a frame, and the list can scroll after that.
    void frames() const
    {
        QQuickWindow* window = scene.window();
        for (int i = 0; i < 3; ++i) {
            QSignalSpy swapped(window, &QQuickWindow::frameSwapped);
            window->update();
            QVERIFY(swapped.wait());
        }
    }
};

} // namespace

class TestPalette : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // A row that moves under a pointer at rest gets the hover with a frame, but at most one time in 100 ms. With 0,
        // each frame in which an item changed gives it. A test can then wait for frames and does not depend on the
        // speed of the computer.
        qputenv("QT_QUICK_FRAME_SYNCHRONOUS_HOVER_INTERVAL", "0");
    }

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

    // By default, highlightQuery is true and underlines matching query text with HTML escaping.
    // Explicit marks or matchRanges take precedence, and setting highlightQuery to false disables automatic highlights.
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
            { text: "Invalid range", matchRanges: [[-5, 3], [50, 60], { start: 99, length: 2 }] },
            { text: "Suppressed <b>", marks: [] },
            { text: "Suppressed range <b>", matchRanges: [] }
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

        // Default highlightQuery is true. Row 0 highlights "<b>" safely escaped, while row 1 stays PlainText.
        QCOMPARE(palette->property("highlightQuery").toBool(), true);
        auto rows = readRows();
        QCOMPARE(rows.size(), 8);
        QCOMPARE(rows[0].second, 4); // Text.StyledText
        QVERIFY(rows[0].first.contains(QLatin1String("&lt;b&gt;</font></u>")));
        QVERIFY(rows[0].first.endsWith(QLatin1String("&nbsp;&amp;&nbsp;test")));
        // Row 1 does not match "<b>", stays PlainText.
        QCOMPARE(rows[1].second, 0); // Text.PlainText
        // Row 2: matchRanges [[6, 11]] underlines "<one>" with HTML escaping.
        QCOMPARE(rows[2].second, 4);
        QVERIFY(rows[2].first.contains(QLatin1String("&lt;one&gt;</font></u>")));
        QVERIFY(rows[2].first.endsWith(QLatin1String("&nbsp;&amp;&nbsp;two")));
        // Row 3: { start, length } and { start, end } produce two underlined runs.
        QCOMPARE(rows[3].second, 4);
        QCOMPARE(rows[3].first.count(QLatin1String("<u>")), 2);
        // Row 4: explicit marks take precedence over matchRanges and query (only index 0 marked).
        QCOMPARE(rows[4].second, 4);
        QVERIFY(rows[4].first.startsWith(QLatin1String("<u><font color=")));
        QVERIFY(rows[4].first.contains(QLatin1String("E</font></u>xplicit")));
        // Row 5: negative start clamped to 0, out-of-range ignored.
        QCOMPARE(rows[5].second, 4);
        QVERIFY(rows[5].first.contains(QLatin1String("Inv</font></u>alid")));
        // Row 6: explicit empty marks suppresses automatic query highlighting.
        QCOMPARE(rows[6].first, QStringLiteral("Suppressed <b>"));
        QCOMPARE(rows[6].second, 0);
        // Explicit empty matchRanges suppresses automatic query highlighting consistently with empty marks.
        QCOMPARE(rows[7].first, QStringLiteral("Suppressed range <b>"));
        QCOMPARE(rows[7].second, 0);

        // Disable automatic highlights with highlightQuery set to false. Row 0 stays PlainText while explicit ranges
        // stay active.
        palette->setProperty("highlightQuery", false);
        s.settle();
        rows = readRows();
        QCOMPARE(rows.size(), 8);
        QCOMPARE(rows[0].first, QStringLiteral("Run <b> & test"));
        QCOMPARE(rows[0].second, 0);
        QCOMPARE(rows[1].second, 0);
        QCOMPARE(rows[2].second, 4);
        QVERIFY(rows[2].first.contains(QLatin1String("&lt;one&gt;</font></u>")));
        QCOMPARE(rows[4].second, 4);

        // Turn highlightQuery back on and verify single-word fuzzy subsequence fallback.
        palette->setProperty("highlightQuery", true);
        palette->setProperty("query", QStringLiteral("str"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows.size(), 8);
        QCOMPARE(rows[1].second, 4);
        QCOMPARE(rows[1].first.count(QLatin1String("<u>")), 3);
        // Explicit marks / matchRanges still win over the new query.
        QCOMPARE(rows[2].second, 4);
        QVERIFY(rows[2].first.contains(QLatin1String("&lt;one&gt;</font></u>")));
        QCOMPARE(rows[4].second, 4);
        QVERIFY(rows[4].first.contains(QLatin1String("E</font></u>xplicit")));

        // Empty and whitespace-only queries produce no automatic marks.
        palette->setProperty("query", QString());
        s.settle();
        rows = readRows();
        QCOMPARE(rows[0].first, QStringLiteral("Run <b> & test"));
        QCOMPARE(rows[0].second, 0);
        QCOMPARE(rows[1].second, 0);
        palette->setProperty("query", QStringLiteral("   \t  "));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[0].first, QStringLiteral("Run <b> & test"));
        QCOMPARE(rows[0].second, 0);
        QCOMPARE(rows[1].second, 0);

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

    // Multi-word queries highlight each whitespace-separated word independently in any order and merge overlapping
    // matches. Index mapping stays accurate across Unicode case folds, combining marks, Greek sigma, and surrogate
    // pairs.
    void multiWordAndUnicodeHighlight()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 600
    height: 900

    Palette {
        objectName: "palette"
        width: 520
        rows: 12
        model: [
            { text: "Copy Tab" },
            { text: "Copy Current Tab" },
            { text: "Split to right" },
            { text: "\u0130stanbul tab" },
            { text: "STRA\u1E9EE tab" },
            { text: "\u0130\u00DF tab" },
            { text: "\u{1F600} Copy Tab" },
            { text: "\u{1F600} \u{1F601} b" },
            { text: "\u{1F500}\u{10200}" },
            { text: "\u03BF\u03C2 tab" },
            { text: "Cafe\u0301 tab" }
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

        // Multi-word in-order query highlights both words in adjacent and spaced titles.
        palette->setProperty("query", QStringLiteral("copy tab"));
        s.settle();
        auto rows = readRows();
        QCOMPARE(rows.size(), 11);
        QCOMPARE(rows[0].second, 4);
        QCOMPARE(rows[0].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[0].first.contains(QLatin1String("Copy</font></u>&nbsp;<u>")));
        QVERIFY(rows[0].first.endsWith(QLatin1String("Tab</font></u>")));
        QCOMPARE(rows[1].second, 4);
        QCOMPARE(rows[1].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[1].first.contains(QLatin1String("Copy</font></u>&nbsp;Current&nbsp;<u>")));
        QVERIFY(rows[1].first.endsWith(QLatin1String("Tab</font></u>")));
        // Non-matching item stays PlainText.
        QCOMPARE(rows[2].second, 0);
        // Unicode length-changing prefix ("İ" -> "i\u0307") does not shift the index of "tab".
        QCOMPARE(rows[3].second, 4);
        QCOMPARE(rows[3].first.count(QLatin1String("<u>")), 1);
        QVERIFY(rows[3].first.startsWith(QStringLiteral("\u0130stanbul&nbsp;<u>")));
        QVERIFY(rows[3].first.endsWith(QLatin1String("tab</font></u>")));
        // Surrogate pair prefix does not shift word indices.
        QCOMPARE(rows[6].second, 4);
        QCOMPARE(rows[6].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[6].first.startsWith(QStringLiteral("\U0001F600&nbsp;<u>")));
        QVERIFY(rows[6].first.contains(QLatin1String("Copy</font></u>&nbsp;<u>")));
        QVERIFY(rows[6].first.endsWith(QLatin1String("Tab</font></u>")));

        // Multi-word out-of-order query produces the same highlights for both words.
        palette->setProperty("query", QStringLiteral("  TAB   copy  "));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[0].second, 4);
        QCOMPARE(rows[0].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[0].first.contains(QLatin1String("Copy</font></u>&nbsp;<u>")));
        QVERIFY(rows[0].first.endsWith(QLatin1String("Tab</font></u>")));
        QCOMPARE(rows[1].second, 4);
        QCOMPARE(rows[1].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[1].first.contains(QLatin1String("Copy</font></u>&nbsp;Current&nbsp;<u>")));
        QVERIFY(rows[1].first.endsWith(QLatin1String("Tab</font></u>")));

        // Duplicate words deduplicate cleanly into one highlighted span.
        palette->setProperty("query", QStringLiteral("tab tab"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[0].second, 4);
        QCOMPARE(rows[0].first.count(QLatin1String("<u>")), 1);
        QVERIFY(rows[0].first.startsWith(QLatin1String("Copy&nbsp;<u>")));
        QVERIFY(rows[0].first.endsWith(QLatin1String("Tab</font></u>")));

        // Overlapping word matches merge into a single underlined run.
        palette->setProperty("query", QStringLiteral("copy co"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[0].second, 4);
        QCOMPARE(rows[0].first.count(QLatin1String("<u>")), 1);
        QVERIFY(rows[0].first.contains(QLatin1String("Copy</font></u>&nbsp;Tab")));

        palette->setProperty("query", QStringLiteral("cop opy"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[0].second, 4);
        QCOMPARE(rows[0].first.count(QLatin1String("<u>")), 1);
        QVERIFY(rows[0].first.contains(QLatin1String("Copy</font></u>&nbsp;Tab")));

        // Unicode length-changing word ("İ") and multi-word out-of-order match together.
        palette->setProperty("query", QStringLiteral("tab \u0130stanbul"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[3].second, 4);
        QCOMPARE(rows[3].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[3].first.contains(QStringLiteral("\u0130stanbul</font></u>&nbsp;<u>")));
        QVERIFY(rows[3].first.endsWith(QLatin1String("tab</font></u>")));

        // Single-word subsequence fallback remains index-safe after "İ".
        palette->setProperty("query", QStringLiteral("tb"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[3].second, 4);
        QCOMPARE(rows[3].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[3].first.startsWith(QStringLiteral("\u0130s<u>")));
        QVERIFY(rows[3].first.contains(QLatin1String("t</font></u>an<u>")));
        QVERIFY(rows[3].first.contains(QLatin1String("b</font></u>ul")));

        // Capital sharp S ("ẞ") folds to "ß" and highlights alongside another word.
        palette->setProperty("query", QStringLiteral("tab stra\u00DFe"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[4].second, 4);
        QCOMPARE(rows[4].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[4].first.contains(QStringLiteral("STRA\u1E9EE</font></u>&nbsp;<u>")));
        QVERIFY(rows[4].first.endsWith(QLatin1String("tab</font></u>")));

        // Combined "İ" and "ß" preserves indices for both "ß" and "tab".
        palette->setProperty("query", QStringLiteral("\u00DF tab"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[5].second, 4);
        QCOMPARE(rows[5].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[5].first.startsWith(QStringLiteral("\u0130<u>")));
        QVERIFY(rows[5].first.contains(QStringLiteral("\u00DF</font></u>&nbsp;<u>")));
        QVERIFY(rows[5].first.endsWith(QLatin1String("tab</font></u>")));

        // Multi-word subsequence fallback highlights matched characters across word boundaries.
        palette->setProperty("query", QStringLiteral("cp tb"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[0].second, 4);
        QCOMPARE(rows[0].first.count(QLatin1String("<u>")), 4);
        QVERIFY(rows[0].first.startsWith(QLatin1String("<u><font color=")));
        QVERIFY(rows[0].first.contains(QLatin1String("C</font></u>o<u>")));
        QVERIFY(rows[0].first.contains(QLatin1String("p</font></u>y&nbsp;<u>")));
        QVERIFY(rows[0].first.contains(QLatin1String("T</font></u>a<u>")));
        QVERIFY(rows[0].first.endsWith(QLatin1String("b</font></u>")));

        // Queries containing a surrogate pair highlight both the emoji and later words.
        palette->setProperty("query", QStringLiteral("\U0001F600 tab"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[6].second, 4);
        QCOMPARE(rows[6].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[6].first.startsWith(QLatin1String("<u><font color=")));
        QVERIFY(rows[6].first.contains(QStringLiteral("\U0001F600</font></u>&nbsp;Copy&nbsp;<u>")));
        QVERIFY(rows[6].first.endsWith(QLatin1String("Tab</font></u>")));

        // Subsequence fallback steps by code point so a later emoji does not highlight an earlier one.
        palette->setProperty("query", QStringLiteral("\U0001F601b"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[7].second, 4);
        QCOMPARE(rows[7].first.count(QLatin1String("<u>")), 2);
        QVERIFY(rows[7].first.startsWith(QStringLiteral("\U0001F600&nbsp;<u>")));
        QVERIFY(rows[7].first.contains(QStringLiteral("\U0001F601</font></u>&nbsp;<u>")));
        QVERIFY(rows[7].first.endsWith(QLatin1String("b</font></u>")));

        // Subsequence fallback does not splice halves from separate surrogate pairs.
        palette->setProperty("query", QStringLiteral("\U0001F600"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[8].second, 0);
        QCOMPARE(rows[8].first, QStringLiteral("\U0001F500\U00010200"));

        // Greek final sigma folds to medial sigma so uppercase "ΟΣ" matches "ος".
        palette->setProperty("query", QStringLiteral("\u039F\u03A3"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[9].second, 4);
        QCOMPARE(rows[9].first.count(QLatin1String("<u>")), 1);
        QVERIFY(rows[9].first.startsWith(QLatin1String("<u><font color=")));
        QVERIFY(rows[9].first.contains(QStringLiteral("\u03BF\u03C2</font></u>&nbsp;tab")));

        // NFD combining marks stay attached to their base character inside the underline tag.
        palette->setProperty("query", QStringLiteral("cafe"));
        s.settle();
        rows = readRows();
        QCOMPARE(rows[10].second, 4);
        QCOMPARE(rows[10].first.count(QLatin1String("<u>")), 1);
        QVERIFY(rows[10].first.startsWith(QLatin1String("<u><font color=")));
        QVERIFY(rows[10].first.contains(QStringLiteral("Cafe\u0301</font></u>&nbsp;tab")));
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

    /// The list keeps its order, and the item that the owner names is the current one after each key.
    void bestMatch()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    id: window
    width: 600
    height: 800
    readonly property var names: ["Detach a tab", "Close a tab", "Move a tab", "New window", "Far", "Tab color", "Tabs"]

    component Ranked: Palette {
        property int taken: -1
        width: 520
        rows: 2
        bestMatch: query === "far" ? 99 : model.findIndex(item => item.text.toLowerCase().startsWith(query))
        onActivated: index => taken = index
    }
    // The first one is the best match.
    Palette {
        objectName: "plain"
        width: 520
        rows: 2
        model: window.names.filter(name => name.toLowerCase().includes(query)).map(name => ({ text: name }))
    }
    Ranked {
        objectName: "fixed"
        y: 250
        model: window.names.map(name => ({ text: name }))
    }
    Ranked {
        objectName: "filtered"
        y: 500
        model: window.names.filter(name => name.toLowerCase().includes(query)).map(name => ({ text: name }))
    }
}
)"));
        QQuickItem* plain = s.item(QStringLiteral("plain"));
        QQuickItem* fixed = s.item(QStringLiteral("fixed"));
        QQuickItem* filtered = s.item(QStringLiteral("filtered"));
        QVERIFY(plain && fixed && filtered);
        const auto current = [](QQuickItem* palette) {
            return palette->property("current").toInt();
        };
        const auto type = [&](QQuickItem* palette, char key) {
            QMetaObject::invokeMethod(palette, "takeFocus");
            QTest::keyClick(s.window(), key);
            const int now = current(palette);
            s.settle();
            // Enter can come before the next frame.
            return current(palette) == now ? now : -1;
        };
        const auto child = [](QQuickItem* palette, const char* type) -> QQuickItem* {
            for (QQuickItem* item : QmlScene::descendants(palette)) {
                if (item->inherits(type)) {
                    return item;
                }
            }
            return nullptr;
        };
        // The current item is in the part of the list that shows.
        const auto shows = [&](QQuickItem* palette) {
            QCoreApplication::processEvents();
            s.settle();
            QQuickItem* list = child(palette, "QQuickListView");
            const qreal row = list->height() / 2;
            const qreal top = list->property("contentY").toReal();
            return top <= current(palette) * row + 1 && top + list->height() >= (current(palette) + 1) * row - 1;
        };

        // With no best match it is the first item, also after the user moved.
        QCOMPARE(type(plain, 't'), 0);
        s.key(Qt::Key_Down);
        QCOMPARE(current(plain), 1);
        s.key(Qt::Key_Down);
        QCOMPARE(current(plain), 2);
        QVERIFY(shows(plain));
        QCOMPARE(type(plain, 'a'), 0);
        QVERIFY(shows(plain));

        // Each key gives the match for the text with that key.
        QCOMPARE(type(fixed, 't'), 5);
        QVERIFY(shows(fixed));
        QCOMPARE(type(fixed, 'a'), 5);
        QVERIFY(shows(fixed));
        s.key(Qt::Key_Backspace);
        s.key(Qt::Key_Backspace);
        QCOMPARE(current(fixed), 0);
        QVERIFY(shows(fixed));
        // The same match again, after the user moved away from it.
        QCOMPARE(type(fixed, 't'), 5);
        for (int i = 0; i < 4; ++i) {
            s.key(Qt::Key_Up);
        }
        QCOMPARE(current(fixed), 1);
        QVERIFY(shows(fixed));
        QCOMPARE(type(fixed, 'a'), 5);
        QVERIFY(shows(fixed));
        s.key(Qt::Key_Backspace);
        s.key(Qt::Key_Backspace);
        // The owner opens it again: no text and the first item.
        for (int i = 0; i < 4; ++i) {
            s.key(Qt::Key_Down);
        }
        QVERIFY(shows(fixed));
        fixed->setProperty("query", QString());
        fixed->setProperty("current", 0);
        QVERIFY(shows(fixed));
        // A new list from the owner, after the arrow keys.
        for (int i = 0; i < 4; ++i) {
            s.key(Qt::Key_Down);
        }
        QVERIFY(shows(fixed));
        QVariantList names;
        for (int i = 0; i < 7; ++i) {
            names << QVariantMap{{QStringLiteral("text"), QStringLiteral("tab %1").arg(i)}};
        }
        const QVariant before = fixed->property("model");
        fixed->setProperty("model", names);
        QCOMPARE(current(fixed), 4);
        QVERIFY(shows(fixed));
        fixed->setProperty("model", before);
        fixed->setProperty("current", 0);
        QCOMPARE(type(fixed, 'f'), 4);
        QCOMPARE(type(fixed, 'a'), 4);
        QCOMPARE(type(fixed, 'r'), 6); // the last one, for a number after the list
        QVERIFY(shows(fixed));
        QCOMPARE(type(fixed, 'x'), 0); // the first one, for -1
        QVERIFY(shows(fixed));

        // The list changes with the text: "Detach a tab", "Close a tab", "Move a tab", "Tab color", "Tabs".
        QCOMPARE(type(filtered, 't'), 3);
        QCOMPARE(type(filtered, 'a'), 3);
        QCOMPARE(type(filtered, 'b'), 3);
        QVERIFY(shows(filtered));
        // The arrow keys start there, and Enter takes the item.
        s.key(Qt::Key_Down);
        QCOMPARE(current(filtered), 4);
        QVERIFY(shows(filtered));
        s.key(Qt::Key_Up);
        s.key(Qt::Key_Return);
        QCOMPARE(filtered->property("taken").toInt(), 3);
        // The user selected an item, so a new list does not go back to the best match.
        s.key(Qt::Key_Up);
        filtered->setProperty("bestMatch", 1);
        QCOMPARE(current(filtered), 2);

        // The clear button makes the first item the current one, also after the user moved.
        QMetaObject::invokeMethod(plain, "takeFocus");
        s.key(Qt::Key_Down);
        QCOMPARE(current(plain), 1);
        QMetaObject::invokeMethod(child(plain, "QQuickTextField"), "clear");
        QCOMPARE(plain->property("query").toString(), QString());
        QCOMPARE(current(plain), 0);
        QMetaObject::invokeMethod(child(fixed, "QQuickTextField"), "clear");

        // An input method gives more than one letter at a time.
        QMetaObject::invokeMethod(fixed, "takeFocus");
        QInputMethodEvent commit;
        commit.setCommitString(QStringLiteral("tab"));
        QCoreApplication::sendEvent(s.window()->activeFocusItem(), &commit);
        QCOMPARE(current(fixed), 5);
    }

    /// The keys keep the mark while the pointer rests on the list.
    void keysWithThePointerAtRest()
    {
        PointedList l;
        QVERIFY(l.load());
        l.moveTo(2);
        QTRY_COMPARE(l.current(), 2);
        for (const char key : {'t', 'a', 'b'}) {
            QTest::keyClick(l.scene.window(), key);
            l.frames();
            QCOMPARE(l.current(), 0);
        }
        // Also where the list scrolls below the pointer.
        for (int i = 1; i <= 8; ++i) {
            l.scene.key(Qt::Key_Down);
            l.frames();
            QCOMPARE(l.current(), i);
        }
        l.moveTo(1);
        QTRY_COMPARE(l.current(), 6);
        // The owner gives a new list and selects its first item, with no key.
        l.palette->setProperty("start", 100);
        l.palette->setProperty("current", 0);
        l.frames();
        l.frames();
        QCOMPARE(l.current(), 0);
    }

    /// The list opens under the pointer when the user types, as in a launcher.
    void listOpensUnderThePointer()
    {
        PointedList l;
        QVERIFY(l.load());
        l.palette->setProperty("needsText", true);
        l.scene.settle();
        QTest::mouseMove(l.scene.window(), l.at(1));
        QTest::mouseMove(l.scene.window(), l.at(2));
        l.frames();
        for (const char key : {'t', 'a'}) {
            QTest::keyClick(l.scene.window(), key);
            l.frames();
            QCOMPARE(l.current(), 0);
        }
        l.moveTo(3);
        QTRY_COMPARE(l.current(), 3);
    }

    /// The palette opens again under the pointer.
    void paletteOpensUnderThePointer()
    {
        PointedList l;
        QVERIFY(l.load());
        l.moveTo(1);
        QTRY_COMPARE(l.current(), 1);
        l.palette->setVisible(false);
        l.palette->setProperty("current", 0);
        QTest::mouseMove(l.scene.window(), l.at(3));
        l.frames();
        l.palette->setVisible(true);
        l.frames();
        l.palette->setProperty("placeholderText", QStringLiteral("Command"));
        l.frames();
        QCOMPARE(l.current(), 0);
    }

    /// The user scrolls the list, and the row that comes under the pointer is the current one until the next key.
    void scrollUnderThePointer()
    {
        PointedList l;
        QVERIFY(l.load());
        const auto underPointer = [&](int y) {
            return int((l.list->property("contentY").toReal() - l.list->property("originY").toReal() + y) / 44);
        };
        const auto atRest = [&] {
            QTRY_VERIFY(!l.list->property("moving").toBool());
            l.frames();
        };
        const auto point = [&](int y) {
            const QPoint to = l.palette->mapToScene(QPointF(100, l.list->y() + y)).toPoint();
            QTest::mouseMove(l.scene.window(), to + QPoint(1, 0));
            QTest::mouseMove(l.scene.window(), to);
            return to;
        };
        // With the pointer 16 pixels below the top, the last step of the wheel brings another row.
        const QPoint at = point(16);
        QTest::wheelEvent(l.scene.window(), at, QPoint(0, -120));
        QTRY_VERIFY(l.list->property("contentY").toReal() > 0);
        atRest();
        QCOMPARE(l.current(), underPointer(16));
        const auto touchpad = [&](const QPoint& to, int step, int count, int key = 0) {
            const auto send = [&](int by, Qt::ScrollPhase phase) {
                if (by == 0) {
                    QTest::ignoreMessage(QtWarningMsg, "No angle or pixel delta specified.");
                }
                QTest::wheelEvent(l.scene.window(), to, QPoint(0, by), QPoint(0, by), Qt::NoModifier, phase);
            };
            send(0, Qt::ScrollBegin);
            for (int i = 0; i < count; ++i) {
                if (key != 0 && i == count / 4) {
                    l.scene.key(key);
                    l.frames();
                }
                send(step, Qt::ScrollUpdate);
                QTest::qWait(10);
            }
            send(0, Qt::ScrollEnd);
        };
        for (int y = 5; y < 170; y += 12) {
            touchpad(point(y), -7, 9);
            atRest();
            QCOMPARE(l.current(), underPointer(y));
        }
        // A key in the middle of the scroll, with the fingers still on the touchpad.
        touchpad(point(60), 7, 40, Qt::Key_Down);
        atRest();
        QCOMPARE(l.current(), underPointer(60));
        // The best match is the item that has the mark already. The new list scrolls to it, so another row
        // comes under the pointer.
        const QPoint top = point(5);
        for (int i = 0; i < 4; ++i) {
            QTest::wheelEvent(l.scene.window(), top, QPoint(0, -120));
            atRest();
        }
        const int marked = l.current();
        QCOMPARE(marked, underPointer(5));
        QVERIFY2(marked > 4, qPrintable(QString::number(marked)));
        l.palette->setProperty("bestMatch", marked);
        QTest::keyClick(l.scene.window(), 'a');
        l.frames();
        l.frames();
        QCOMPARE(l.current(), marked);
        QVERIFY(underPointer(5) != marked);
    }

    /// The user drags the list with the pointer outside it at the end. Enter takes an item that shows.
    void dragThatEndsOutside()
    {
        PointedList l;
        QVERIFY(l.load());
        QPoint at = l.at(3);
        QTest::mousePress(l.scene.window(), Qt::LeftButton, {}, at);
        while (at.y() > 4) {
            at.ry() -= 12;
            QTest::mouseMove(l.scene.window(), at);
            QTest::qWait(10);
        }
        at.setX(590);
        QTest::mouseMove(l.scene.window(), at);
        QTest::mouseRelease(l.scene.window(), Qt::LeftButton, {}, at);
        QTRY_VERIFY(!l.list->property("moving").toBool());
        l.frames();
        const qreal top = l.list->property("contentY").toReal() - l.list->property("originY").toReal();
        QVERIFY(top > 44);
        QVERIFY((l.current() + 1) * 44 > top);
        QVERIFY(l.current() * 44 < top + l.list->height());
    }

    /// A press on the list that becomes a drag leaves the focus on the field.
    void focusAfterAPress()
    {
        PointedList l;
        QVERIFY(l.load());
        QQuickItem* const field = l.scene.window()->activeFocusItem();
        QVERIFY(field);
        QTest::mousePress(l.scene.window(), Qt::LeftButton, {}, l.at(1));
        QTest::mouseRelease(l.scene.window(), Qt::LeftButton, {}, QPoint(5, 700));
        QCOMPARE(l.scene.window()->activeFocusItem(), field);
    }
};

QTEST_MAIN(TestPalette)
#include "test_palette.moc"

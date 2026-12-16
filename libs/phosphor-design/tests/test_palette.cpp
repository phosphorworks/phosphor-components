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
};

QTEST_MAIN(TestPalette)
#include "test_palette.moc"

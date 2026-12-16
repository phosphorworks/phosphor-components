// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Palette puts the items in groups while the field is empty: a heading is
// above the first item of each group, and the list is higher by the height of
// the headings. While the user types, the list has no headings. The tone of an
// item colors its text.

#include "QmlScene.h"

#include <QtCore/QSet>
#include <QtGui/QColor>
#include <QtQml/QQmlExtensionPlugin>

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
};

QTEST_MAIN(TestPalette)
#include "test_palette.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// NavList: two groups can have the same text. Each one opens its own list and
// closes alone when it has a key or an id of its own.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

// The texts of the rows that show, from the top down.
QStringList rowTexts(QQuickItem* list)
{
    QStringList out;
    for (QQuickItem* row : QmlScene::withProperty(list, "isDrill")) {
        // The delegate of an entry has `isDrill` too, but no text.
        if (row->property("text").isValid()) {
            out << row->property("text").toString();
        }
    }
    return out;
}

QQuickItem* rowAt(QQuickItem* list, int index)
{
    QList<QQuickItem*> rows = QmlScene::withProperty(list, "isDrill");
    rows.removeIf([](QQuickItem* row) {
        return !row->property("text").isValid();
    });
    return rows.value(index);
}

} // namespace

class TestNavList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aDrillParentOpensItsOwnList()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 300
    height: 400

    NavList {
        objectName: "list"
        width: 220
        model: [
            { key: "first", text: "Zones", drill: true, children: [{ id: "a", text: "A" }] },
            { text: "More", drill: true, children: [
                { key: "second", text: "Zones", drill: true, children: [{ id: "b", text: "B" }] },
                { id: "c", text: "C" }
            ] }
        ]
    }
}
)"));
        QQuickItem* const list = s.item(QStringLiteral("list"));
        QVERIFY(list);
        s.click(rowAt(list, 1));
        QTRY_COMPARE(rowTexts(list),
                     (QStringList{QStringLiteral("More"), QStringLiteral("Zones"), QStringLiteral("C")}));
        s.click(rowAt(list, 1));
        QTRY_COMPARE(rowTexts(list), (QStringList{QStringLiteral("Zones"), QStringLiteral("B")}));
        QCOMPARE(list->property("scope").toString(), QStringLiteral("second"));

        // The first row goes back to the list that contains the group.
        s.click(rowAt(list, 0));
        QTRY_COMPARE(list->property("shownScope").toString(), QStringLiteral("More"));

        // The list goes to the group of the current page.
        QVERIFY(list->setProperty("current", QStringLiteral("a")));
        QTRY_COMPARE(list->property("shownScope").toString(), QStringLiteral("first"));
        QVERIFY(list->setProperty("current", QStringLiteral("b")));
        QTRY_COMPARE(list->property("shownScope").toString(), QStringLiteral("second"));
    }

    void aCategoryClosesAlone_data()
    {
        QTest::addColumn<QByteArray>("name");
        QTest::newRow("key") << QByteArray("key");
        QTest::newRow("id") << QByteArray("id");
    }
    void aCategoryClosesAlone()
    {
        QFETCH(const QByteArray, name);
        QmlScene s;
        QVERIFY(s.load(QByteArray(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 300
    height: 400

    NavList {
        objectName: "list"
        width: 220
        model: [
            { NAME: "first", text: "Zones", children: [{ id: "a", text: "A" }] },
            { NAME: "second", text: "Zones", children: [{ id: "b", text: "B" }] }
        ]
    }
}
)")
                           .replace("NAME", name)));
        QQuickItem* const list = s.item(QStringLiteral("list"));
        QVERIFY(list);
        const QString zones = QStringLiteral("Zones");
        QCOMPARE(rowTexts(list), (QStringList{zones, QStringLiteral("A"), zones, QStringLiteral("B")}));
        s.click(rowAt(list, 2));
        QTRY_COMPARE(rowTexts(list), (QStringList{zones, QStringLiteral("A"), zones}));
        QCOMPARE(list->property("collapsed").toStringList(), QStringList{QStringLiteral("second")});
        s.click(rowAt(list, 2));
        QTRY_COMPARE(rowTexts(list), (QStringList{zones, QStringLiteral("A"), zones, QStringLiteral("B")}));
    }

    // The sidebar becomes compact in a narrow window. The badge has its size and its place again after that.
    void theBadgeKeepsItsSizeAfterTheCompactList()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 300
    height: 400

    NavList {
        objectName: "list"
        width: 220
        model: [{ id: "a", text: "A", icon: "info", count: 1 }]
    }
}
)"));
        QQuickItem* const list = s.item(QStringLiteral("list"));
        QVERIFY(list);
        QQuickItem* const badge = QmlScene::withProperty(rowAt(list, 0), "shown").value(0);
        QVERIFY(badge);
        const auto geometry = [badge] {
            return QRectF(badge->position(), badge->size());
        };
        const QRectF wide = geometry();
        QCOMPARE(wide.height(), wide.width());
        QVERIFY(list->setProperty("compact", true));
        const QRectF compact = geometry();
        QCOMPARE(compact.height(), compact.width());
        for (int i = 0; i < 2; ++i) {
            QVERIFY(list->setProperty("compact", false));
            QCOMPARE(geometry(), wide);
            QVERIFY(list->setProperty("compact", true));
            QCOMPARE(geometry(), compact);
        }
    }
};

QTEST_MAIN(TestNavList)
#include "test_nav_list.moc"

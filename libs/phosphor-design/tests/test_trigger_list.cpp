// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The lines of a TriggerList: one or two triggers and the add button are on
// one line, in a SettingRow of normal height. A longer list goes on below.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 700
    height: 400

    LayoutMirroring.enabled: mirrored
    LayoutMirroring.childrenInherit: true

    property var triggers: [["Alt"]]
    property int adds: 0
    property bool mirrored: false
    property real groupWidth: 640
    readonly property int rowHeight: Metrics.rowHeight

    SettingGroup {
        width: window.groupWidth

        SettingRow {
            objectName: "row"
            text: "Drag a window"

            TriggerList {
                objectName: "list"
                label: "Drag a window"
                triggers: window.triggers
                onAddRequested: window.adds++
            }
        }
    }
}
)QML";

// The buttons that the user sees, in the order of the lines.
QList<QQuickItem*> buttons(QQuickItem* list)
{
    return QmlScene::withProperty(list, "pressed");
}

qreal centerY(const QQuickItem* item)
{
    return item->mapToScene(QPointF(0, item->height() / 2)).y();
}

qreal right(const QQuickItem* item)
{
    return item->mapToScene(QPointF(item->width(), 0)).x();
}
} // namespace

class TestTriggerList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void oneLine_data()
    {
        QTest::addColumn<QVariantList>("triggers");
        QTest::addColumn<int>("count");
        QTest::newRow("one") << QVariantList{QStringList{QStringLiteral("Alt")}} << 2;
        // A remove button is at each of the two.
        QTest::newRow("two") << QVariantList{QStringList{QStringLiteral("Meta"), QStringLiteral("Shift")},
                                             QStringList{QStringLiteral("Alt"), QStringLiteral("Middle")}}
                             << 5;
    }

    void oneLine()
    {
        QFETCH(QVariantList, triggers);
        QFETCH(int, count);

        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("triggers", triggers);
        s.settle();
        QQuickItem* row = s.item(QStringLiteral("row"));
        QQuickItem* list = s.item(QStringLiteral("list"));
        const QList<QQuickItem*> found = buttons(list);
        QCOMPARE(found.size(), count);

        QCOMPARE(row->height(), s.value("rowHeight").toReal());
        for (int i = 0; i < found.size(); ++i) {
            QCOMPARE(centerY(found[i]), centerY(row));
            if (i > 0) {
                QVERIFY(found[i]->mapToScene({}).x() >= right(found[i - 1]));
            }
        }
        // The add button is last, at the edge of the row.
        QCOMPARE(right(found.last()), right(row));
        s.click(found.last());
        QCOMPARE(s.value("adds").toInt(), 1);
    }

    void aLongListGoesOnBelow()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        const QStringList wide{QStringLiteral("Meta"), QStringLiteral("Ctrl"), QStringLiteral("Shift")};
        s.root()->setProperty("triggers", QVariantList{wide, wide, wide});
        s.settle();
        QQuickItem* row = s.item(QStringLiteral("row"));
        QQuickItem* list = s.item(QStringLiteral("list"));
        const QList<QQuickItem*> found = buttons(list);
        QCOMPARE(found.size(), 7);

        QVERIFY(row->height() > s.value("rowHeight").toReal());
        QVERIFY(centerY(found.last()) > centerY(found.first()));
        QVERIFY(list->width() <= list->property("maximumWidth").toReal());
        for (QQuickItem* button : found) {
            QVERIFY(right(button) <= right(row));
            QVERIFY(button->mapToItem(row, QPointF(0, button->height())).y() <= row->height());
        }
    }

    // The name keeps its room in a narrow row, and the buttons stay in the row.
    void aNarrowRowKeepsItsName()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("groupWidth", 320);
        s.root()->setProperty("triggers",
                              QVariantList{QStringList{QStringLiteral("Meta"), QStringLiteral("Shift")},
                                           QStringList{QStringLiteral("Alt"), QStringLiteral("Middle")}});
        s.settle();
        QQuickItem* row = s.item(QStringLiteral("row"));
        QQuickItem* list = s.item(QStringLiteral("list"));
        QVERIFY(list->mapToItem(row, QPointF()).x() >= row->width() * 0.4 - 0.5);
        for (QQuickItem* button : buttons(list)) {
            QVERIFY(right(button) <= right(row));
        }
    }

    // From right to left, the list is at the left edge and the buttons are in it.
    void aMirroredListKeepsItsButtons()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("mirrored", true);
        s.settle();
        QQuickItem* row = s.item(QStringLiteral("row"));
        QQuickItem* list = s.item(QStringLiteral("list"));
        const QList<QQuickItem*> found = buttons(list);
        QCOMPARE(found.size(), 2);
        QCOMPARE(list->mapToItem(row, QPointF()).x(), 0.0);
        QCOMPARE(right(found.first()), right(list));
        QCOMPARE(found.last()->mapToItem(list, QPointF()).x(), 0.0);
    }

    // The add button takes no room when the list is full.
    void aFullListHasNoAddButton()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* list = s.item(QStringLiteral("list"));
        list->setProperty("maximum", 1);
        s.settle();
        const QList<QQuickItem*> found = buttons(list);
        QCOMPARE(found.size(), 1);
        QCOMPARE(right(found.first()), right(s.item(QStringLiteral("row"))));
    }
};

QTEST_MAIN(TestTriggerList)

#include "test_trigger_list.moc"

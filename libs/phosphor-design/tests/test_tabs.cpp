// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The tabs of a window. A tab shows its lock, and a tab that cannot close has
// no button that closes it. The tabs of a panel without the keyboard are dim.
// A drag moves a tab in its strip and to the other strip of the same group,
// with a line at the place that the tab gets. A strip of a different group
// does not take the tab. A new model during a drag keeps the drag, and a
// model without the dragged tab ends the drag with no move. WindowRow puts the strips above their panels, also the
// strips of a Repeater, and the controls at its right end.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kRow = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 900
    height: 200

    property var moves: []
    readonly property color selected: Theme.selected
    property var receipts: []
    property int added: 0

    WindowRow {
        objectName: "row"
        width: parent.width
        split: 460
        addVisible: true
        onAdded: win.added++

        TabStrip {
            objectName: "left"
            addVisible: false
            model: [{ text: "Projects", locked: true }, { text: "Downloads" }, { text: "Music", closable: false }]
            current: 2
            onMoved: (from, to) => win.moves = win.moves.concat([[from, to]])
            onReceived: (source, from, to) => win.receipts = win.receipts.concat([["left", source.objectName, from, to]])
        }

        TabStrip {
            objectName: "right"
            addVisible: false
            active: false
            model: [{ text: "Backup" }, { text: "Photos" }]
            onReceived: (source, from, to) => win.receipts = win.receipts.concat([["right", source.objectName, from, to]])
        }

        tools: IconButton {
            objectName: "commands"
            iconName: "commands"
            text: "Commands"
        }
    }
}
)";

// The tabs of a strip, in their order.
QList<QQuickItem*> tabsOf(QQuickItem* strip)
{
    QList<QQuickItem*> tabs;
    for (QQuickItem* item : QmlScene::descendants(strip)) {
        if (item->isVisible() && item->property("closable").isValid() && item->property("enabled").toBool()) {
            tabs << item;
        }
    }
    return tabs;
}

// A press on `from`, a move in small steps to `to`, and a release there.
// `beforeRelease` runs while the line shows. It records what it sees, and the
// test checks that after the drag.
void drag(QmlScene& s, QPoint from, QPoint to, const std::function<void()>& beforeRelease = {})
{
    QQuickWindow* window = s.window();
    QTest::mousePress(window, Qt::LeftButton, {}, from);
    const int steps = 20;
    for (int i = 1; i <= steps; ++i) {
        QTest::mouseMove(window, from + (to - from) * i / steps);
    }
    s.settle();
    if (beforeRelease) {
        beforeRelease();
    }
    QTest::mouseRelease(window, Qt::LeftButton, {}, to);
}

// The drop line of a strip.
QQuickItem* lineOf(QQuickItem* strip)
{
    return strip->findChild<QQuickItem*>(QStringLiteral("dropLine"));
}

} // namespace

class TestTabs : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void lockAndClose()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        const auto tabs = tabsOf(s.item(QStringLiteral("left")));
        QCOMPARE(tabs.size(), 3);
        QVERIFY(tabs[0]->property("locked").toBool());
        for (QQuickItem* tab : tabs) {
            QVERIFY(tab->findChild<QQuickItem*>(QStringLiteral("lock")));
            QVERIFY(tab->findChild<QQuickItem*>(QStringLiteral("close")));
        }
        QCOMPARE(tabs[0]->findChild<QQuickItem*>(QStringLiteral("lock"))->isVisible(), true);
        QCOMPARE(tabs[1]->findChild<QQuickItem*>(QStringLiteral("lock"))->isVisible(), false);
        // The current tab shows its close button, unless it cannot close.
        QVERIFY(tabs[2]->property("current").toBool());
        QVERIFY(!tabs[2]->findChild<QQuickItem*>(QStringLiteral("close"))->isVisible());
        s.item(QStringLiteral("left"))->setProperty("current", 1);
        QVERIFY(tabs[1]->findChild<QQuickItem*>(QStringLiteral("close"))->isVisible());
    }

    void dimWithoutTheKeyboard()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        const auto right = tabsOf(s.item(QStringLiteral("right")));
        const auto left = tabsOf(s.item(QStringLiteral("left")));
        QCOMPARE(right.size(), 2);
        QCOMPARE(left.size(), 3);
        for (QQuickItem* tab : right) {
            QVERIFY(tab->property("dim").toBool());
        }
        for (QQuickItem* tab : left) {
            QVERIFY(!tab->property("dim").toBool());
        }
        // The current tab of a dim strip keeps the plate of a selected tab, so
        // the pointer plate cannot look the same.
        QQuickItem* plate = right[0]->property("background").value<QQuickItem*>();
        QVERIFY(plate);
        QTRY_COMPARE(plate->property("color").value<QColor>(), s.value("selected").value<QColor>());
    }

    void rowLayout()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        QQuickItem* row = s.item(QStringLiteral("row"));
        QQuickItem* left = s.item(QStringLiteral("left"));
        QQuickItem* right = s.item(QStringLiteral("right"));
        // The second strip starts at the split, above its panel.
        QCOMPARE(right->mapToItem(row, QPointF()).x(), 460.0);
        QVERIFY(left->mapToItem(row, QPointF(left->width(), 0)).x() < 460.0);
        // The controls are at the right end, after the button for a new tab.
        QQuickItem* add = s.item(QStringLiteral("add"));
        QQuickItem* commands = s.item(QStringLiteral("commands"));
        QVERIFY(commands->mapToItem(row, QPointF()).x() > add->mapToItem(row, QPointF()).x());
        QVERIFY(right->mapToItem(row, QPointF(right->width(), 0)).x() <= add->mapToItem(row, QPointF()).x());
        s.click(add);
        QCOMPARE(s.value("added").toInt(), 1);

        // With no split, the one strip takes the row.
        row->setProperty("split", -1);
        s.settle();
        QVERIFY(left->width() > 700);
    }

    void moveInTheStrip()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        const auto tabs = tabsOf(s.item(QStringLiteral("left")));
        // From the first tab to the place after the third tab.
        const QPoint from = s.center(tabs[0]);
        const QPoint to = tabs[2]->mapToScene(QPointF(tabs[2]->width() - 4, tabs[2]->height() / 2)).toPoint();
        QQuickItem* left = s.item(QStringLiteral("left"));
        QQuickItem* line = lineOf(left);
        QVERIFY(line);
        int place = -2;
        bool shown = false;
        drag(s, from, to, [&] {
            place = left->property("dropIndex").toInt();
            shown = line->isVisible();
        });
        QCOMPARE(place, 3);
        QVERIFY(shown);
        // The strip tells the owner after the drag.
        QTRY_COMPARE(s.value("moves").toList().size(), 1);
        const QVariantList moves = s.value("moves").toList();
        QCOMPARE(moves[0].toList(), (QVariantList{0, 2}));
        QCOMPARE(s.item(QStringLiteral("left"))->property("dropIndex").toInt(), -1);
    }

    void moveToTheOtherStrip()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        QQuickItem* right = s.item(QStringLiteral("right"));
        const auto leftTabs = tabsOf(s.item(QStringLiteral("left")));
        const auto rightTabs = tabsOf(right);
        // From the second tab of the left strip to the place between the two
        // tabs at the right.
        const QPoint from = s.center(leftTabs[1]);
        const QPoint to = rightTabs[1]->mapToScene(QPointF(6, rightTabs[1]->height() / 2)).toPoint();
        int rightPlace = -2;
        int leftPlace = -2;
        drag(s, from, to, [&] {
            rightPlace = right->property("dropIndex").toInt();
            leftPlace = s.item(QStringLiteral("left"))->property("dropIndex").toInt();
        });
        QCOMPARE(rightPlace, 1);
        QCOMPARE(leftPlace, -1);
        QTRY_COMPARE(s.value("receipts").toList().size(), 1);
        const QVariantList receipts = s.value("receipts").toList();
        QCOMPARE(receipts[0].toList(), (QVariantList{QStringLiteral("right"), QStringLiteral("left"), 1, 1}));
        QVERIFY(s.value("moves").toList().isEmpty());
    }

    void otherGroupRefuses()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        QQuickItem* right = s.item(QStringLiteral("right"));
        QVERIFY(right);
        right->setProperty("group", QStringLiteral("other"));
        s.settle();
        auto leftTabs = tabsOf(s.item(QStringLiteral("left")));
        auto rightTabs = tabsOf(right);
        QCOMPARE(leftTabs.size(), 3);
        QCOMPARE(rightTabs.size(), 2);
        int place = -2;
        drag(s, s.center(leftTabs[1]), s.center(rightTabs[1]), [&] {
            place = right->property("dropIndex").toInt();
        });
        QCOMPARE(place, -1);

        // With the same group again, the same drag gets there. The owner hears of it on a later
        // turn, so this also shows that the wait above was long enough.
        right->setProperty("group", QStringLiteral("tabs"));
        drag(s, s.center(leftTabs[1]), s.center(rightTabs[1]));
        QTRY_COMPARE(s.value("receipts").toList().size(), 1);
        QVERIFY(s.value("moves").toList().isEmpty());
    }

    void newModelDuringADrag()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        QQuickItem* left = s.item(QStringLiteral("left"));
        QVERIFY(left);
        const auto tabs = tabsOf(left);
        QCOMPARE(tabs.size(), 3);
        const QPoint from = s.center(tabs[0]);
        const QPoint to = tabs[2]->mapToScene(QPointF(tabs[2]->width() - 4, tabs[2]->height() / 2)).toPoint();
        bool ghostShown = false;
        drag(s, from, to, [&] {
            QQuickItem* ghost = s.item(QStringLiteral("ghost"));
            ghostShown = ghost && ghost->isVisible();
            // The owner gives a new list with the same tabs, for example for the state of a task.
            left->setProperty("model",
                              QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Projects")}},
                                           QVariantMap{{QStringLiteral("text"), QStringLiteral("Downloads")},
                                                       {QStringLiteral("status"), QStringLiteral("working")}},
                                           QVariantMap{{QStringLiteral("text"), QStringLiteral("Music")}}});
        });
        QVERIFY(ghostShown);
        // The drag continues, and the tab moves.
        QTRY_COMPARE(s.value("moves").toList().size(), 1);
        QCOMPARE(s.value("moves").toList()[0].toList(), (QVariantList{0, 2}));
    }

    void tabRemovedDuringItsDrag()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        QQuickItem* left = s.item(QStringLiteral("left"));
        QVERIFY(left);
        const auto tabs = tabsOf(left);
        QCOMPARE(tabs.size(), 3);
        // The last tab, which the owner removes during the drag.
        const QPoint from = s.center(tabs[2]);
        const QPoint to = tabs[0]->mapToScene(QPointF(4, tabs[0]->height() / 2)).toPoint();
        drag(s, from, to, [&] {
            left->setProperty("model",
                              QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Projects")}},
                                           QVariantMap{{QStringLiteral("text"), QStringLiteral("Downloads")}}});
        });
        QQuickItem* ghost = s.item(QStringLiteral("ghost"));
        QVERIFY(ghost);
        QVERIFY(!ghost->isVisible());
        QCOMPARE(left->property("_from").toInt(), -1);
        QCOMPARE(left->property("dropIndex").toInt(), -1);

        // A drag after it moves a tab, which shows that the strip works and that the wait was
        // long enough.
        s.settle();
        const auto now = tabsOf(left);
        QCOMPARE(now.size(), 2);
        drag(s, s.center(now[0]), now[1]->mapToScene(QPointF(now[1]->width() - 4, now[1]->height() / 2)).toPoint());
        QTRY_COMPARE(s.value("moves").toList().size(), 1);
        QCOMPARE(s.value("moves").toList()[0].toList(), (QVariantList{0, 1}));
        QVERIFY(s.value("receipts").toList().isEmpty());
    }

    void tabBeforeRemovedDuringADrag()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        s.settle();
        QQuickItem* left = s.item(QStringLiteral("left"));
        QVERIFY(left);
        const auto tabs = tabsOf(left);
        QCOMPARE(tabs.size(), 3);
        // The owner removes the first tab while the user drags the second tab. With no ids, the
        // strip cannot find the dragged tab again, so no tab moves.
        drag(s, s.center(tabs[1]), tabs[2]->mapToScene(QPointF(tabs[2]->width() - 4, tabs[2]->height() / 2)).toPoint(),
             [&] {
                 left->setProperty("model",
                                   QVariantList{QVariantMap{{QStringLiteral("text"), QStringLiteral("Downloads")}},
                                                QVariantMap{{QStringLiteral("text"), QStringLiteral("Music")}}});
             });
        QCOMPARE(left->property("_from").toInt(), -1);
        QCoreApplication::processEvents();
        QVERIFY(s.value("moves").toList().isEmpty());
    }

    void dragFollowsItsTabById()
    {
        QmlScene s;
        QVERIFY(s.load(kRow));
        QQuickItem* left = s.item(QStringLiteral("left"));
        QVERIFY(left);
        auto entry = [](int id, const char* text) {
            return QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("text"), QString::fromLatin1(text)}};
        };
        left->setProperty("model", QVariantList{entry(1, "Projects"), entry(2, "Downloads"), entry(3, "Music")});
        s.settle();
        const auto tabs = tabsOf(left);
        QCOMPARE(tabs.size(), 3);
        // The owner removes the first tab while the user drags "Downloads" after "Music".
        drag(s, s.center(tabs[1]), tabs[2]->mapToScene(QPointF(tabs[2]->width() - 4, tabs[2]->height() / 2)).toPoint(),
             [&] {
                 left->setProperty("model", QVariantList{entry(2, "Downloads"), entry(3, "Music")});
             });
        // "Downloads" is now at 0. The line was at the place after "Music", 3 in the old list.
        QTRY_COMPARE(s.value("moves").toList().size(), 1);
        QCOMPARE(s.value("moves").toList()[0].toList().first().toInt(), 0);
    }

    void stripsOfARepeater()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 900
    height: 100

    WindowRow {
        objectName: "row"
        width: parent.width
        split: 460

        Repeater {
            model: 2

            TabStrip {
                required property int index

                objectName: "strip" + index
                model: [{ text: "one" }]
            }
        }
    }
}
)"));
        s.settle();
        QTRY_VERIFY(s.item(QStringLiteral("strip1")));
        QQuickItem* row = s.item(QStringLiteral("row"));
        QQuickItem* first = s.item(QStringLiteral("strip0"));
        QQuickItem* second = s.item(QStringLiteral("strip1"));
        QVERIFY(row && first && second);
        QTRY_COMPARE(second->mapToItem(row, QPointF()).x(), 460.0);
        QVERIFY(first->mapToItem(row, QPointF(first->width(), 0)).x() < 460.0);
    }
};

QTEST_MAIN(TestTabs)
#include "test_tabs.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The rows of ReorderList when the list changes. The user moves a row with the keyboard or the pointer, and another
// program can change the list at any time, also while the user has the focus in a row or holds one.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

using namespace Qt::StringLiterals;

class TestReorderList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        m_scene = std::make_unique<QmlScene>();
        QVERIFY(m_scene->load(R"(
import QtQuick
import Phosphor.Design

Window {
    id: window

    property string moves: ""

    function show(ids, suffix) {
        list.model = ids.map(id => ({ id: id, text: id + (suffix ?? "") }));
    }

    width: 400
    height: 400

    ReorderList {
        id: list
        objectName: "list"
        width: 300
        onMoved: (from, to) => window.moves += from + ">" + to + " "
    }
    Component.onCompleted: show(["a", "b", "c", "d"])
}
)"));
        m_scene->window()->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_scene->window()));
        QCOMPARE(texts(), QStringList({u"a"_s, u"b"_s, u"c"_s, u"d"_s}));
    }

    void cleanup()
    {
        m_scene.reset();
    }

    void aChangeLeavesTheFocusAtItsEntry()
    {
        QQuickItem* const b = focus(u"b"_s);
        show({u"new"_s, u"d"_s, u"a"_s, u"b"_s, u"c"_s}, u" 2"_s);
        QCOMPARE(texts(), QStringList({u"new 2"_s, u"d 2"_s, u"a 2"_s, u"b 2"_s, u"c 2"_s}));
        QCOMPARE(m_scene->window()->activeFocusItem(), b);
        QVERIFY(b->property("visualFocus").toBool());
        QCOMPARE(b->property("index").toInt(), 3);
        // The next key moves this entry, and not the one that has its old place.
        m_scene->key(Qt::Key_Up, Qt::AltModifier);
        QCOMPARE(texts(), QStringList({u"new 2"_s, u"d 2"_s, u"b 2"_s, u"a 2"_s, u"c 2"_s}));
        QCOMPARE(m_scene->value("moves").toString(), u"3>2 "_s);
    }

    void theNextRowTakesTheFocusOfALostOne_data()
    {
        QTest::addColumn<QString>("focused");
        QTest::addColumn<QStringList>("ids");
        QTest::addColumn<QString>("next");
        QTest::newRow("in the middle") << u"b"_s << QStringList{u"a"_s, u"c"_s, u"d"_s} << u"c"_s;
        QTest::newRow("with the next one") << u"b"_s << QStringList{u"a"_s, u"d"_s} << u"d"_s;
        QTest::newRow("the last one") << u"d"_s << QStringList{u"a"_s, u"b"_s, u"c"_s} << u"c"_s;
    }

    void theNextRowTakesTheFocusOfALostOne()
    {
        QFETCH(const QString, focused);
        QFETCH(const QStringList, ids);
        QFETCH(const QString, next);
        QVERIFY(focus(focused));
        show(ids);
        QCOMPARE(focusText(), next);
        QVERIFY(m_scene->window()->activeFocusItem()->property("visualFocus").toBool());
    }

    void theFocusOfThePointerShowsNoRing()
    {
        row(u"b"_s)->forceActiveFocus(Qt::MouseFocusReason);
        show({u"a"_s, u"c"_s, u"d"_s});
        QCOMPARE(focusText(), u"c"_s);
        QVERIFY(!m_scene->window()->activeFocusItem()->property("visualFocus").toBool());
    }

    void theKeysMoveARow()
    {
        QVERIFY(focus(u"b"_s));
        m_scene->key(Qt::Key_Down, Qt::AltModifier);
        m_scene->key(Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(texts(), QStringList({u"a"_s, u"c"_s, u"d"_s, u"b"_s}));
        QCOMPARE(focusText(), u"b"_s);
        // At the end, there is no place to go.
        m_scene->key(Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(m_scene->value("moves").toString(), u"1>2 2>3 "_s);
    }

    void thePointerMovesARow()
    {
        const QPoint end = hold(u"a"_s, 2);
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, end);
        QCOMPARE(texts(), QStringList({u"b"_s, u"c"_s, u"a"_s, u"d"_s}));
        QCOMPARE(m_scene->value("moves").toString(), u"0>2 "_s);
        QVERIFY(isInOrder());
    }

    void aChangeDuringADragMovesTheHeldEntry()
    {
        const QPoint end = hold(u"a"_s, 2);
        show({u"new"_s, u"a"_s, u"b"_s, u"c"_s, u"d"_s});
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, end);
        QCOMPARE(texts(), QStringList({u"new"_s, u"b"_s, u"a"_s, u"c"_s, u"d"_s}));
        QCOMPARE(m_scene->value("moves").toString(), u"1>2 "_s);
        QVERIFY(isInOrder());
    }

    // The row stays below the pointer, and the next step of the pointer starts from there.
    void aHeldRowStaysAtThePointer()
    {
        const QPoint end = hold(u"a"_s, 2);
        const QQuickItem* const held = row(u"a"_s);
        const qreal y = held->y();
        show({u"v"_s, u"w"_s, u"x"_s, u"y"_s, u"a"_s, u"b"_s, u"c"_s, u"d"_s});
        QCOMPARE(held->y(), y);
        const QPoint last = end + QPoint(0, 1);
        QTest::mouseMove(m_scene->window(), last);
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, last);
        QCOMPARE(m_scene->value("moves").toString(), u"4>2 "_s);
        QCOMPARE(texts(), QStringList({u"v"_s, u"w"_s, u"a"_s, u"x"_s, u"y"_s, u"b"_s, u"c"_s, u"d"_s}));
        QVERIFY(isInOrder());
    }

    void aShorterListKeepsTheDrag()
    {
        const QPoint end = hold(u"a"_s, 3);
        show({u"a"_s, u"b"_s, u"c"_s});
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, end);
        QCOMPARE(m_scene->value("moves").toString(), u"0>2 "_s);
        QVERIFY(isInOrder());
    }

    void aListThatIsShortForAMomentKeepsTheDrag()
    {
        const QPoint end = hold(u"a"_s, 3);
        show({u"a"_s, u"b"_s});
        show({u"a"_s, u"b"_s, u"c"_s, u"d"_s});
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, end);
        QCOMPARE(m_scene->value("moves").toString(), u"0>3 "_s);
        QVERIFY(isInOrder());
    }

    void aSmallDragPutsTheRowBack()
    {
        m_scene->settle();
        const QQuickItem* const held = row(u"b"_s);
        const qreal y = held->y();
        const QPoint start = m_scene->center(row(u"b"_s));
        const int distance = qRound(held->height() * 0.45);
        QTest::mousePress(m_scene->window(), Qt::LeftButton, {}, start);
        for (int step = 1; step <= distance; ++step) {
            QTest::mouseMove(m_scene->window(), start + QPoint(0, step));
        }
        QVERIFY(held->property("held").toBool());
        QVERIFY(held->y() > y);
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, start + QPoint(0, distance));
        QCOMPARE(m_scene->value("moves").toString(), QString());
        QVERIFY(isInOrder());
    }

    void theFocusOfAnInactiveWindowGoesToTheNextRow()
    {
        QVERIFY(focus(u"b"_s));
        QQuickWindow other;
        other.show();
        other.requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(&other));
        QTRY_VERIFY(!row(u"b"_s)->hasActiveFocus());
        show({u"a"_s, u"c"_s, u"d"_s});
        QVERIFY(!m_scene->window()->isActive());
        m_scene->window()->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_scene->window()));
        QTRY_COMPARE(focusText(), u"c"_s);
    }

    void theHeldEntryGoesAway()
    {
        const QPoint end = hold(u"a"_s, 2);
        show({u"b"_s, u"c"_s, u"d"_s});
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, end);
        QCOMPARE(texts(), QStringList({u"b"_s, u"c"_s, u"d"_s}));
        QCOMPARE(m_scene->value("moves").toString(), QString());
        QVERIFY(isInOrder());
        // The next drag works.
        const QPoint again = hold(u"b"_s, 1);
        QTest::mouseRelease(m_scene->window(), Qt::LeftButton, {}, again);
        QCOMPARE(texts(), QStringList({u"c"_s, u"b"_s, u"d"_s}));
    }

    void entriesWithOneIdAreRowsOfTheirOwn()
    {
        show({u"a"_s, u"a"_s, u"b"_s});
        QCOMPARE(texts(), QStringList({u"a"_s, u"a"_s, u"b"_s}));
        show({u"b"_s, u"a"_s, u"a"_s});
        QCOMPARE(texts(), QStringList({u"b"_s, u"a"_s, u"a"_s}));
        // The first one passes the second one, and the focus goes with it.
        QQuickItem* const first = rows().at(1);
        first->forceActiveFocus(Qt::TabFocusReason);
        m_scene->key(Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(m_scene->window()->activeFocusItem(), first);
        QCOMPARE(first->property("index").toInt(), 2);
    }

private:
    void show(const QStringList& ids, const QString& suffix = {})
    {
        QVERIFY(QMetaObject::invokeMethod(m_scene->root(), "show", Q_ARG(QVariant, ids), Q_ARG(QVariant, suffix)));
    }

    // The rows in the order of their index.
    QList<QQuickItem*> rows() const
    {
        QList<QQuickItem*> out = QmlScene::withProperty(m_scene->item(u"list"_s), "held");
        std::ranges::sort(out, {}, [](const QQuickItem* row) {
            return row->property("index").toInt();
        });
        return out;
    }

    static QString text(const QQuickItem* row)
    {
        return row->property("modelData").toMap().value(u"text"_s).toString();
    }

    QStringList texts() const
    {
        QStringList out;
        for (const QQuickItem* const row : rows()) {
            out << text(row);
        }
        return out;
    }

    QQuickItem* row(const QString& name) const
    {
        for (QQuickItem* const row : rows()) {
            if (text(row) == name) {
                return row;
            }
        }
        return nullptr;
    }

    // The row with the focus, as after a key.
    QQuickItem* focus(const QString& name) const
    {
        QQuickItem* const item = row(name);
        item->forceActiveFocus(Qt::TabFocusReason);
        return item->hasActiveFocus() ? item : nullptr;
    }

    QString focusText() const
    {
        const QQuickItem* const item = m_scene->window()->activeFocusItem();
        return item ? text(item) : QString();
    }

    // Presses a row and moves the pointer `places` down. Returns where the pointer is.
    QPoint hold(const QString& name, int places) const
    {
        m_scene->settle();
        QQuickItem* const item = row(name);
        const QPoint start = m_scene->center(item);
        const int height = qRound(item->height());
        QTest::mousePress(m_scene->window(), Qt::LeftButton, {}, start);
        // The first steps only pass the distance that starts a drag.
        for (int step = 1; step <= 8; ++step) {
            QTest::mouseMove(m_scene->window(), start + QPoint(0, places * height * step / 8));
        }
        if (!item->property("held").toBool()) {
            qWarning("the row is not held");
        }
        return start + QPoint(0, places * height);
    }

    // True when each row comes to rest at the place of its index.
    bool isInOrder() const
    {
        return QTest::qWaitFor([this] {
            const QList<QQuickItem*> all = rows();
            return std::ranges::all_of(all, [](const QQuickItem* row) {
                return qFuzzyCompare(1 + row->y(), 1 + row->property("index").toInt() * row->height());
            });
        });
    }

    std::unique_ptr<QmlScene> m_scene;
};

QTEST_MAIN(TestReorderList)
#include "test_reorder_list.moc"

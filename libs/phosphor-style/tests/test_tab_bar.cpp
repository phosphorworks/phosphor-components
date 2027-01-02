// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The mark of the selected tab is at its tab, also after a label changed and after the bar scrolled. The selected tab
// and the tab with the keyboard are in view, and nothing of a tab shows outside the bar.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import QtQuick.Controls
import Phosphor.Style as Style

Window {
    id: window

    property var labels: ["Windows", "Dragging", "Scrolling", "Side panels", "Controls", "Editor"]

    width: 800
    height: 200

    Style.TabBar {
        id: bar

        objectName: "bar"
        width: 700

        Repeater {
            model: 6

            Style.TabButton {
                required property int index

                text: window.labels[index]
                width: implicitWidth
            }
        }
    }
}
)QML";

struct TabBar
{
    QmlScene scene;
    QQuickItem* bar = nullptr;
    QQuickItem* pill = nullptr;
    QQuickItem* mark = nullptr; // the part of the background that cuts the mark

    bool load(const QByteArray& qml = ::scene)
    {
        if (!scene.load(qml)) {
            return false;
        }
        bar = scene.item(QStringLiteral("bar"));
        for (QQuickItem* item : QmlScene::descendants(bar->property("background").value<QQuickItem*>())) {
            if (QByteArray(item->metaObject()->className()).startsWith("StretchIndicator_")) {
                pill = item->childItems().constFirst();
                mark = item->parentItem();
            }
        }
        return pill != nullptr;
    }

    QQuickItem* tab() const
    {
        return bar->property("currentItem").value<QQuickItem*>();
    }

    QQuickItem* list() const
    {
        return bar->property("contentItem").value<QQuickItem*>();
    }

    /// The place of @p item on the axis of the bar, in half pixels: the spring ends near its target.
    QPair<int, int> place(const QQuickItem* item) const
    {
        const QRectF area = item->mapRectToItem(bar, QRectF(0, 0, item->width(), item->height()));
        return {qRound(area.left() * 2), qRound(area.right() * 2)};
    }

    void select(int index) const
    {
        bar->setProperty("currentIndex", index);
    }

    qreal contentX() const
    {
        return list()->property("contentX").toReal();
    }

    /// The ring around a tab, or null when no tab shows one.
    QQuickItem* ring() const
    {
        for (QQuickItem* item : QmlScene::descendants(bar)) {
            if (QByteArray(item->metaObject()->className()).startsWith("FocusRing") && item->isVisible()) {
                return item;
            }
        }
        return nullptr;
    }

    void setLabel(int index, const QString& text) const
    {
        QVariantList labels = scene.window()->property("labels").toList();
        labels[index] = text;
        scene.window()->setProperty("labels", labels);
    }
};
} // namespace

class TestTabBar : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theMarkFollowsTheLabels()
    {
        TabBar t;
        QVERIFY(t.load());
        t.select(5);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));

        // The label of the selected tab gets longer, for example when the name of a program arrives.
        const qreal width = t.tab()->width();
        t.setLabel(5, QStringLiteral("Editor with a long name"));
        QTRY_VERIFY(t.tab()->width() > width + 50);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));

        // A tab before it gets longer.
        const qreal x = t.tab()->x();
        t.setLabel(0, QStringLiteral("Windows of all kinds"));
        QTRY_VERIFY(t.tab()->x() > x + 30);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
    }

    void theMarkMovesWithTheTabsThatScroll()
    {
        TabBar t;
        QVERIFY(t.load());
        QVERIFY(!t.mark->clip());
        QVERIFY(!t.list()->clip());
        t.bar->setProperty("width", 200);
        t.select(4);
        QTRY_VERIFY(t.list()->property("contentX").toReal() > 0);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));

        // The user scrolls: the mark moves with its tab at once.
        const auto before = t.place(t.tab());
        t.list()->setProperty("contentX", 0);
        QVERIFY(t.place(t.tab()) != before);
        QCOMPARE(t.place(t.pill), t.place(t.tab()));
        // The tab is outside the bar now, and its mark does not show there.
        QVERIFY(t.place(t.tab()).first > 2 * t.bar->width());
        QVERIFY(t.mark->clip());
        QVERIFY(t.list()->clip());

        t.select(0);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
        t.bar->setProperty("width", 700);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
        QVERIFY(!t.mark->clip());
        QVERIFY(!t.list()->clip());
    }

    void theSelectedTabStaysInViewInANarrowBar_data()
    {
        QTest::addColumn<int>("index");
        QTest::addColumn<int>("width");
        for (const int index : {0, 1, 3, 5}) {
            for (const int width : {440, 400, 200}) {
                QTest::addRow("tab %d, %d px", index, width) << index << width;
            }
        }
    }

    void theSelectedTabStaysInViewInANarrowBar()
    {
        QFETCH(int, index);
        QFETCH(int, width);
        TabBar t;
        QVERIFY(t.load());
        t.select(index);
        t.scene.settle();
        QCOMPARE(t.contentX(), 0.0);

        // The steps are a window that the user makes smaller and larger again.
        for (const int step : {width, width - 7, width + 5, width}) {
            t.bar->setProperty("width", step);
            t.scene.settle();
            const qreal left = t.tab()->mapToItem(t.bar, QPointF(0, 0)).x();
            QVERIFY2(left >= -0.01 && left + t.tab()->width() <= step + 0.01, qPrintable(QString::number(left)));
            if (index == 0) {
                QCOMPARE(t.contentX(), 0.0);
            }
            QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
        }

        t.bar->setProperty("width", 700);
        t.scene.settle();
        QCOMPARE(t.contentX(), 0.0);
    }

    void nothingOfATabIsOutsideTheBar()
    {
        TabBar t;
        QVERIFY(t.load());
        t.bar->setProperty("x", 100);
        t.bar->setProperty("y", 50);
        t.bar->setProperty("width", 200);
        t.select(3);
        QTRY_VERIFY(t.contentX() > 50);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
        QTest::qWait(300);

        const QImage image = t.scene.window()->grabWindow();
        const qreal scale = image.devicePixelRatio();
        const QRgb ground = image.pixel(0, 0);
        int inside = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (image.pixel(x, y) == ground) {
                    continue;
                }
                QVERIFY2(x >= 100 * scale && x < 300 * scale, qPrintable(QStringLiteral("%1, %2").arg(x).arg(y)));
                ++inside;
            }
        }
        QVERIFY(inside > 100);

        // A click beside the bar selects no tab.
        QTest::mouseClick(t.scene.window(), Qt::LeftButton, {}, QPoint(95, 60));
        QTest::mouseClick(t.scene.window(), Qt::LeftButton, {}, QPoint(305, 60));
        QCOMPARE(t.bar->property("currentIndex").toInt(), 3);
    }

    void theRingIsAroundTheTabWithTheKeyboard()
    {
        TabBar t;
        QVERIFY(t.load());
        QVERIFY(!t.ring());
        const auto atTab = [&t](const QQuickItem* tab) {
            QQuickItem* const ring = t.ring();
            if (!ring || ring->width() != tab->width() + 8) {
                return false;
            }
            // The ring is 4 px outside the tab on each side, and no item above it cuts it.
            for (QQuickItem* item = ring; item != t.bar; item = item->parentItem()) {
                if (item->clip()) {
                    return false;
                }
            }
            return qAbs(ring->mapToItem(t.bar, QPointF(4, 4)).x() - tab->mapToItem(t.bar, QPointF(0, 0)).x()) < 0.01;
        };
        for (const int width : {700, 200}) {
            t.bar->setProperty("width", width);
            t.select(0);
            t.scene.settle();
            t.tab()->forceActiveFocus(Qt::TabFocusReason);
            QTRY_VERIFY(atTab(t.tab()));
            // The Tab key goes through all tabs, and the bar scrolls with it.
            for (int i = 1; i < 6; ++i) {
                QTest::keyClick(t.scene.window(), Qt::Key_Tab);
                QTRY_VERIFY(atTab(t.scene.window()->activeFocusItem()));
                const qreal left = t.ring()->mapToItem(t.bar, QPointF(4, 4)).x();
                QVERIFY(left >= 0 && left + t.scene.window()->activeFocusItem()->width() <= width + 0.01);
            }
        }
        // A click shows no ring.
        t.bar->setProperty("width", 700);
        t.scene.settle();
        t.scene.click(t.tab());
        QCOMPARE(t.scene.window()->activeFocusItem(), t.tab());
        QVERIFY(!t.ring());
    }

    void aTabWithTheKeyboardScrollsIntoView()
    {
        TabBar t;
        QVERIFY(t.load());
        const QList<QQuickItem*> tabs = QmlScene::withProperty(t.list(), "checked");
        QCOMPARE(tabs.size(), 6);
        QQuickItem* const last = *std::ranges::max_element(tabs, {}, &QQuickItem::x);
        t.bar->setProperty("width", 200);
        t.scene.settle();
        QCOMPARE(t.contentX(), 0.0);
        last->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(t.contentX() > 0);
        QVERIFY(last->mapToItem(t.bar, QPointF(last->width(), 0)).x() <= 200.01);
        QCOMPARE(t.bar->property("currentIndex").toInt(), 0);
        QVERIFY(t.ring());
    }

    /// A press gives the focus. The bar does not move below the pointer then, so the release is on the tab too.
    void aClickOnATabAtTheEdgeSelectsIt()
    {
        TabBar t;
        QVERIFY(t.load());
        t.bar->setProperty("width", 200);
        for (const qreal x : {195.0, 5.0}) {
            // Tab 2 is partly outside at the end, then tab 2 or the one before it at the start.
            t.select(x > 100 ? 0 : 4);
            t.scene.settle();
            QQuickItem* target = nullptr;
            int index = -1;
            for (int i = 0; i < 6; ++i) {
                QQuickItem* tab = nullptr;
                QMetaObject::invokeMethod(t.bar, "itemAt", Q_RETURN_ARG(QQuickItem*, tab), Q_ARG(int, i));
                if (tab && tab->contains(t.bar->mapToItem(tab, QPointF(x, 10)))) {
                    target = tab;
                    index = i;
                }
            }
            QVERIFY(target);
            const qreal left = target->mapToItem(t.bar, QPointF(0, 0)).x();
            QVERIFY(left < 0 || left + target->width() > 200);
            const QPoint point = t.bar->mapToScene(QPointF(x, 10)).toPoint();
            QTest::mousePress(t.scene.window(), Qt::LeftButton, {}, point);
            QTest::mouseMove(t.scene.window(), point + QPoint(0, 1));
            QTest::mouseRelease(t.scene.window(), Qt::LeftButton, {}, point + QPoint(0, 1));
            QCOMPARE(t.bar->property("currentIndex").toInt(), index);
        }
    }

    void aNewNameKeepsTheSelectedTabInView()
    {
        TabBar t;
        QVERIFY(t.load());
        t.select(5);
        t.bar->setProperty("width", 200);
        t.scene.settle();
        t.setLabel(0, QStringLiteral("Windows of all kinds"));
        t.setLabel(4, QStringLiteral("Controls of all kinds"));
        const auto right = [&t] {
            return t.tab()->mapToItem(t.bar, QPointF(t.tab()->width(), 0)).x();
        };
        t.scene.settle();
        QTRY_VERIFY(qAbs(right() - 200) < 0.01);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
    }

    void aTabWithoutAPlaceScrollsIntoView()
    {
        TabBar t;
        QByteArray qml = scene;
        qml.replace("width: 700", "width: 200")
            .replace("model: 6", "model: 20")
            .replace("labels[index]", "labels[index % 6]");
        QVERIFY(t.load(qml));
        t.scene.settle();
        QQuickItem* last = nullptr;
        QMetaObject::invokeMethod(t.bar, "itemAt", Q_RETURN_ARG(QQuickItem*, last), Q_ARG(int, 19));
        QVERIFY(last);
        last->forceActiveFocus(Qt::TabFocusReason);
        t.scene.settle();
        QTRY_VERIFY(t.contentX() > 1000);
        QVERIFY(last->x() > 1000);
        const qreal left = last->mapToItem(t.bar, QPointF(0, 0)).x();
        QVERIFY(left >= 0 && left + last->width() <= 200.01);
        QVERIFY(t.ring());
        QCOMPARE(t.ring()->mapToItem(t.bar, QPointF(4, 4)).x(), left);

        // The bar does not go back to the selected tab, which is far outside the view now.
        QTest::qWait(100);
        QCOMPARE(last->mapToItem(t.bar, QPointF(0, 0)).x(), left);
    }

    void aBarThatTheUserScrolledStaysThere()
    {
        TabBar t;
        QByteArray qml = scene;
        qml.replace("width: 700", "width: 200")
            .replace("model: 6", "model: 20")
            .replace("labels[index]", "labels[index % 6]");
        QVERIFY(t.load(qml));
        t.scene.settle();
        QCOMPARE(t.contentX(), 0);
        // In steps, as a wheel does it: the list places new tabs at each one.
        for (int x = 100; x <= 1000; x += 100) {
            t.list()->setProperty("contentX", x);
            QTest::qWait(20);
            QCOMPARE(t.contentX(), x);
        }
    }

    void aMirroredBarStaysAtItsStart()
    {
        TabBar t;
        QByteArray qml = scene;
        qml.replace("width: 700",
                    "width: 700\n        LayoutMirroring.enabled: true\n        LayoutMirroring.childrenInherit: true");
        QVERIFY(t.load(qml));
        t.scene.settle();
        const auto right = [&t] {
            return t.tab()->mapToItem(t.bar, QPointF(t.tab()->width(), 0)).x();
        };
        // The first tab is at the right edge, at each width, and the focus does not move it.
        for (const int width : {700, 400, 200, 700}) {
            t.bar->setProperty("width", width);
            t.scene.settle();
            QVERIFY2(qAbs(right() - width) < 0.01, qPrintable(QString::number(right())));
            t.scene.window()->contentItem()->forceActiveFocus();
            t.tab()->forceActiveFocus(Qt::TabFocusReason);
            t.scene.settle();
            QVERIFY2(qAbs(right() - width) < 0.01, qPrintable(QString::number(right())));
            QTRY_VERIFY(t.ring());
            QVERIFY(qAbs(t.ring()->mapToItem(t.bar, QPointF(t.ring()->width() - 4, 0)).x() - width) < 0.01);
        }
        t.bar->setProperty("width", 200);
        t.select(5);
        t.scene.settle();
        t.bar->setProperty("width", 220);
        t.scene.settle();
        QVERIFY(t.tab()->mapToItem(t.bar, QPointF(0, 0)).x() >= -0.01);
    }

    void thePaddingOfTheBarMovesTheRingAndTheMark()
    {
        TabBar t;
        QVERIFY(t.load());
        t.bar->setProperty("padding", 6);
        t.scene.settle();
        t.tab()->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(t.ring());
        QCOMPARE(t.ring()->mapToItem(t.bar, QPointF(4, 4)), t.tab()->mapToItem(t.bar, QPointF(0, 0)));
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
    }
};

QTEST_MAIN(TestTabBar)
#include "test_tab_bar.moc"

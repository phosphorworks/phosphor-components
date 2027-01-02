// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The mark of the selected tab is at its tab, also after a label changed and after the bar scrolled.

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

    bool load()
    {
        if (!scene.load(::scene)) {
            return false;
        }
        bar = scene.item(QStringLiteral("bar"));
        for (QQuickItem* item : QmlScene::descendants(bar->property("background").value<QQuickItem*>())) {
            if (QByteArray(item->metaObject()->className()).startsWith("StretchIndicator_")) {
                pill = item->childItems().constFirst();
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
        QQuickItem* const background = t.bar->property("background").value<QQuickItem*>();
        QVERIFY(!background->clip());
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
        QVERIFY(background->clip());

        t.select(0);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
        t.bar->setProperty("width", 700);
        QTRY_COMPARE(t.place(t.pill), t.place(t.tab()));
        QVERIFY(!background->clip());
    }
};

QTEST_MAIN(TestTabBar)
#include "test_tab_bar.moc"

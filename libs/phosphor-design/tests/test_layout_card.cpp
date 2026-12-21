// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// LayoutCard keeps the cursor of the arrow keys apart from hover and from the
// chosen layout. The cursor is keyboard focus, so it shows one focus ring
// outside the card. Hover and the chosen layout show no focus ring.

#include "QmlScene.h"

#include <QColor>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 900
    height: 240

    readonly property color focusColor: Theme.focus
    readonly property color accentColor: Theme.accent
    readonly property color hoverColor: Theme.hover
    readonly property real focusOffset: Metrics.focusOffset
    readonly property real focusWidth: Metrics.focusWidth

    Row {
        anchors.centerIn: parent
        spacing: 24

        LayoutCard {
            objectName: "cursor"
            text: "Cursor"
            cursor: true
        }

        LayoutCard {
            objectName: "hovered"
            text: "Hovered"
        }

        LayoutCard {
            objectName: "chosen"
            text: "Chosen"
            selected: true
        }

        LayoutCard {
            objectName: "chosenCursor"
            text: "Chosen with the cursor"
            selected: true
            cursor: true
        }
    }
}
)QML";

struct Ring
{
    QQuickItem* item = nullptr;
    QRectF rect;
};

// The visible rings below `card` whose edge is `color`: a transparent fill
// with a border.
QList<Ring> rings(QQuickItem* card, const QColor& color)
{
    QList<Ring> out;
    for (QQuickItem* item : QmlScene::descendants(card)) {
        QObject* border = item->property("border").value<QObject*>();
        if (!item->isVisible() || !border || border->property("width").toReal() <= 0) {
            continue;
        }
        if (item->property("color").value<QColor>().alpha() != 0
            || border->property("color").value<QColor>() != color) {
            continue;
        }
        out << Ring{item, item->mapRectToScene(QRectF(0, 0, item->width(), item->height()))};
    }
    return out;
}

QRectF sceneRect(QQuickItem* item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}
} // namespace

class TestLayoutCard : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theCursorShowsOneFocusRingOutsideTheCard()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* card = s.item(QStringLiteral("cursor"));
        QVERIFY(card);
        QVERIFY(!card->property("visualFocus").toBool());
        s.settle();

        const QList<Ring> focusRings = rings(card, s.value("focusColor").value<QColor>());
        QCOMPARE(focusRings.size(), 1);
        QObject* edge = focusRings.first().item->property("border").value<QObject*>();
        QVERIFY(edge);
        QCOMPARE(edge->property("width").toReal(), s.value("focusWidth").toReal());

        // The ring stands a focus offset outside the card, with a gap of the ground.
        const qreal offset = s.value("focusOffset").toReal();
        QCOMPARE(focusRings.first().rect, sceneRect(card).adjusted(-offset, -offset, offset, offset));
    }

    void hoverShowsNoFocusRing()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* card = s.item(QStringLiteral("hovered"));
        QVERIFY(card);
        s.settle();
        QTest::mouseMove(s.window(), s.center(card));
        QTRY_VERIFY(card->property("hovered").toBool());
        s.settle();

        QVERIFY2(rings(card, s.value("focusColor").value<QColor>()).isEmpty(), "hover shows a focus ring");
        // Hover keeps the hover fill and no edge.
        QQuickItem* ground = card->property("background").value<QQuickItem*>();
        QVERIFY(ground);
        QTRY_COMPARE(ground->property("color").value<QColor>(), s.value("hoverColor").value<QColor>());
        QObject* edge = ground->property("border").value<QObject*>();
        QVERIFY(edge);
        QCOMPARE(edge->property("width").toReal(), 0.0);
    }

    void theChosenLayoutShowsNoFocusRing()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* card = s.item(QStringLiteral("chosen"));
        QVERIFY(card);
        s.settle();

        QVERIFY2(rings(card, s.value("focusColor").value<QColor>()).isEmpty(), "the chosen layout shows a focus ring");
        QQuickItem* face = card->property("background").value<QQuickItem*>();
        QVERIFY(face);
        QObject* border = face->property("border").value<QObject*>();
        QVERIFY(border);
        QCOMPARE(border->property("color").value<QColor>(), s.value("accentColor").value<QColor>());
    }

    // The chosen layout keeps its edge of the accent when it has the cursor,
    // and the focus ring goes outside it.
    void theCursorOnTheChosenLayoutKeepsTheAccentEdge()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* card = s.item(QStringLiteral("chosenCursor"));
        QVERIFY(card);
        s.settle();

        const QList<Ring> focusRings = rings(card, s.value("focusColor").value<QColor>());
        QCOMPARE(focusRings.size(), 1);
        QQuickItem* face = card->property("background").value<QQuickItem*>();
        QVERIFY(face);
        QObject* border = face->property("border").value<QObject*>();
        QVERIFY(border);
        QCOMPARE(border->property("color").value<QColor>(), s.value("accentColor").value<QColor>());
        QVERIFY(border->property("width").toReal() > 0);
        const qreal offset = s.value("focusOffset").toReal();
        QCOMPARE(focusRings.first().rect, sceneRect(face).adjusted(-offset, -offset, offset, offset));
    }
};

QTEST_MAIN(TestLayoutCard)
#include "test_layout_card.moc"

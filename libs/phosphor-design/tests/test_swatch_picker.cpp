// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// SwatchPicker keeps selection and keyboard focus apart. The ring in the text
// color shows the chosen swatch only. The focus ring shows keyboard
// focus, and it stands outside the ring of the selection.

#include "QmlScene.h"

#include <QColor>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 320
    height: 160

    readonly property color focusColor: Theme.focus
    readonly property color textColor: Theme.text
    readonly property real focusOffset: Metrics.focusOffset
    readonly property real focusWidth: Metrics.focusWidth

    Column {
        anchors.centerIn: parent
        spacing: 16

        ShortcutField {
            objectName: "before"
            label: "Before"
            focus: true
        }

        SwatchPicker {
            objectName: "picker"
            value: "blue"
        }
    }
}
)QML";

struct Ring
{
    QQuickItem* item = nullptr;
    QRectF rect;
};

// The visible rings below `swatch` whose edge is `color`: a transparent fill
// with a border.
QList<Ring> rings(QQuickItem* swatch, const QColor& color)
{
    QList<Ring> out;
    for (QQuickItem* item : QmlScene::descendants(swatch)) {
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

// The swatches of the picker, in their order.
QList<QQuickItem*> swatches(QQuickItem* picker)
{
    QList<QQuickItem*> out;
    for (QQuickItem* child : picker->childItems()) {
        if (child->property("on").isValid()) {
            out << child;
        }
    }
    return out;
}

QColor swatchColor(QQuickItem* swatch)
{
    QQuickItem* face = swatch->property("background").value<QQuickItem*>();
    return face ? face->property("color").value<QColor>() : QColor();
}
} // namespace

class TestSwatchPicker : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void focusOnAnUnselectedSwatchShowsOnlyTheFocusRing()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        const QList<QQuickItem*> all = swatches(picker);
        QCOMPARE(all.size(), 4);
        // The purple swatch: the focus color starts from cyan, so the cyan swatch could share its color.
        QQuickItem* purple = all.at(2);
        QVERIFY(!purple->property("on").toBool());
        QVERIFY(swatchColor(purple) != s.value("focusColor").value<QColor>());

        purple->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(purple->property("visualFocus").toBool());
        s.settle();

        const QColor focus = s.value("focusColor").value<QColor>();
        QVERIFY2(rings(purple, s.value("textColor").value<QColor>()).isEmpty(),
                 "keyboard focus shows the ring of the selection");
        const QList<Ring> focusRings = rings(purple, focus);
        QCOMPARE(focusRings.size(), 1);
        QObject* edge = focusRings.first().item->property("border").value<QObject*>();
        QVERIFY(edge);
        QCOMPARE(edge->property("width").toReal(), s.value("focusWidth").toReal());

        // The focus ring keeps the place that it has around a chosen swatch: outside the place of the
        // ring of the selection. So the ring does not move when the selection changes.
        QQuickItem* face = purple->property("background").value<QQuickItem*>();
        QVERIFY(face);
        const qreal offset = s.value("focusOffset").toReal();
        const QRectF faceRect = face->mapRectToScene(QRectF(0, 0, face->width(), face->height()));
        QCOMPARE(focusRings.first().rect, faceRect.adjusted(-2 * offset, -2 * offset, 2 * offset, 2 * offset));
    }

    // The swatches stand far enough apart that the focus ring of a swatch does
    // not touch the ring of the selection on the swatch next to it.
    void theFocusRingOfANeighborDoesNotTouchTheSelection()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        const QList<QQuickItem*> all = swatches(picker);
        QCOMPARE(all.size(), 4);
        QQuickItem* chosen = all.at(0);
        QQuickItem* neighbor = all.at(1);
        QVERIFY(chosen->property("on").toBool());
        QVERIFY(!neighbor->property("on").toBool());

        neighbor->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(neighbor->property("visualFocus").toBool());
        s.settle();

        const QList<Ring> selection = rings(chosen, s.value("textColor").value<QColor>());
        const QList<Ring> focusRings = rings(neighbor, s.value("focusColor").value<QColor>());
        QCOMPARE(selection.size(), 1);
        QCOMPARE(focusRings.size(), 1);
        QVERIFY2(!focusRings.first().rect.intersects(selection.first().rect),
                 "the focus ring of a swatch touches the ring of the selection next to it");
    }

    // The ring of the selection is in the text color, not in the color of
    // the swatch. So on the cyan swatch, which shares its color with the
    // focus, a ring in the focus color still means focus only.
    void theRingOfTheSelectionIsNeverInTheFocusColor()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        const QList<QQuickItem*> all = swatches(picker);
        QCOMPARE(all.size(), 4);
        QQuickItem* cyan = all.at(1);
        QVERIFY(cyan->property("activeFocusOnTab").toBool());
        picker->setProperty("value", QStringLiteral("cyan"));
        QTRY_VERIFY(cyan->property("on").toBool());
        s.settle();
        QCOMPARE(rings(cyan, s.value("textColor").value<QColor>()).size(), 1);
        QVERIFY2(rings(cyan, s.value("focusColor").value<QColor>()).isEmpty(),
                 "the selection shows a ring in the focus color");
    }

    void focusOnTheSelectedSwatchShowsTheFocusRingOutsideTheSelection()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        QQuickItem* first = swatches(picker).value(0);
        QVERIFY(first && first->property("on").toBool());
        QVERIFY(swatchColor(first) != s.value("focusColor").value<QColor>());

        const QList<Ring> before = rings(first, s.value("textColor").value<QColor>());
        QCOMPARE(before.size(), 1);
        QVERIFY2(rings(first, s.value("focusColor").value<QColor>()).isEmpty(), "the focus ring shows without focus");

        first->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(first->property("visualFocus").toBool());
        s.settle();

        const QList<Ring> selection = rings(first, s.value("textColor").value<QColor>());
        const QList<Ring> focusRings = rings(first, s.value("focusColor").value<QColor>());
        QCOMPARE(selection.size(), 1);
        QCOMPARE(focusRings.size(), 1);

        // The focus ring stands a focus offset outside the ring of the selection.
        const qreal offset = s.value("focusOffset").toReal();
        QCOMPARE(focusRings.first().rect, selection.first().rect.adjusted(-offset, -offset, offset, offset));
    }
};

QTEST_MAIN(TestSwatchPicker)
#include "test_swatch_picker.moc"

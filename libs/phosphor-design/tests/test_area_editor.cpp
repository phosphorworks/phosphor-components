// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The user moves and resizes the area of an AreaEditor with the pointer, the
// keyboard and the actions of a screen reader. The area stays on the surface,
// and a value of the app stays as it is until the user changes it.

#include "QmlScene.h"

#include <QAccessible>
#include <QPointingDevice>
#include <QRectF>
#include <QtQml/QQmlExtensionPlugin>

#include <cmath>
#include <memory>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

// The editor is 200 by 100, so 2 pixels across and 1 pixel down are 1%. The
// page below it scrolls, as a settings page does.
const QByteArray kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    id: root

    property rect area: Qt.rect(0.2, 0.2, 0.5, 0.5)
    property int edits: 0
    property alias scrolled: page.contentY

    width: 400
    height: 300

    Flickable {
        id: page

        anchors.fill: parent
        contentHeight: 900

        AreaEditor {
            objectName: "editor"
            x: 50
            y: 50
            width: 200
            height: 100
            label: "Active area"
            area: root.area
            onEdited: area => {
                root.area = area;
                ++root.edits;
            }
        }
    }
}
)";

QRectF area(const QmlScene& s)
{
    return s.value("area").toRectF();
}

int edits(const QmlScene& s)
{
    return s.value("edits").toInt();
}

void setArea(const QmlScene& s, const QRectF& area)
{
    s.root()->setProperty("area", area);
    s.settle();
}

bool near(const QRectF& a, const QRectF& b)
{
    return std::abs(a.x() - b.x()) < 1e-9 && std::abs(a.y() - b.y()) < 1e-9 && std::abs(a.width() - b.width()) < 1e-9
        && std::abs(a.height() - b.height()) < 1e-9;
}

// The place of a point of the surface, from 0 to 1, in the window.
QPoint at(qreal x, qreal y)
{
    return QPoint(50 + qRound(200 * x), 50 + qRound(100 * y));
}

// A drag in steps, as a hand makes it, with the button still down.
void dragTo(const QmlScene& s, QPoint from, QPoint by)
{
    QTest::mousePress(s.window(), Qt::LeftButton, {}, from);
    for (int step = 1; step <= 10; ++step) {
        QTest::mouseMove(s.window(), from + by * step / 10);
    }
}

void drag(const QmlScene& s, QPoint from, QPoint by)
{
    dragTo(s, from, by);
    QTest::mouseRelease(s.window(), Qt::LeftButton, {}, from + by);
}

// The slider that a screen reader finds below the editor. Three of the corners are not there.
QAccessibleInterface* face(const QmlScene& s, const QString& name)
{
    const QAccessibleInterface* editor = QAccessible::queryAccessibleInterface(s.item(QStringLiteral("editor")));
    for (int i = 0; editor && i < editor->childCount(); ++i) {
        QAccessibleInterface* found = editor->child(i);
        if (found && found->role() == QAccessible::Slider && found->text(QAccessible::Name) == name) {
            return found;
        }
    }
    return nullptr;
}

} // namespace

#define COMPARE_AREA(s, ...)                                                                                           \
    do {                                                                                                               \
        const QRectF wanted(__VA_ARGS__);                                                                              \
        const QRectF have = area(s);                                                                                   \
        QVERIFY2(near(have, wanted),                                                                                   \
                 qPrintable(QStringLiteral("the area is %1, %2, %3, %4")                                               \
                                .arg(have.x(), 0, 'g', 12)                                                             \
                                .arg(have.y(), 0, 'g', 12)                                                             \
                                .arg(have.width(), 0, 'g', 12)                                                         \
                                .arg(have.height(), 0, 'g', 12)));                                                     \
    } while (false)

class TestAreaEditor : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QAccessible::setActive(true);
    }

    void aDragMovesTheArea()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();
        drag(s, at(0.45, 0.45), QPoint(20, -5));
        COMPARE_AREA(s, 0.3, 0.15, 0.5, 0.5);

        // At the edge it stops, and it is below the pointer again when the pointer comes back.
        dragTo(s, at(0.5, 0.5), QPoint(300, 120));
        COMPARE_AREA(s, 0.5, 0.5, 0.5, 0.5);
        QTest::mouseMove(s.window(), at(0.5, 0.5) + QPoint(20, 10));
        COMPARE_AREA(s, 0.4, 0.25, 0.5, 0.5);
        QTest::mouseRelease(s.window(), Qt::LeftButton, {}, at(0.5, 0.5) + QPoint(20, 10));
    }

    // The window can get one move between the press and the release.
    void aDragWithOneMoveCounts()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();
        for (const QPoint from : {at(0.45, 0.45), at(0.75, 0.75)}) {
            QTest::mousePress(s.window(), Qt::LeftButton, {}, from);
            QTest::mouseMove(s.window(), from + QPoint(10, 5));
            QTest::mouseRelease(s.window(), Qt::LeftButton, {}, from + QPoint(10, 5));
        }
        COMPARE_AREA(s, 0.25, 0.25, 0.55, 0.55);
        QCOMPARE(edits(s), 2);
    }

    void aDragOfACornerResizes_data()
    {
        QTest::addColumn<QPointF>("corner");
        QTest::addColumn<QPoint>("by");
        QTest::addColumn<QRectF>("result");
        QTest::newRow("upper left") << QPointF(0.2, 0.2) << QPoint(20, 10) << QRectF(0.3, 0.3, 0.4, 0.4);
        QTest::newRow("upper right") << QPointF(0.7, 0.2) << QPoint(20, 10) << QRectF(0.2, 0.3, 0.6, 0.4);
        QTest::newRow("lower left") << QPointF(0.2, 0.7) << QPoint(20, 10) << QRectF(0.3, 0.2, 0.4, 0.6);
        QTest::newRow("lower right") << QPointF(0.7, 0.7) << QPoint(20, 10) << QRectF(0.2, 0.2, 0.6, 0.6);
        // The other corner stays at the edge of the surface and at the smallest size.
        QTest::newRow("upper left, out") << QPointF(0.2, 0.2) << QPoint(-90, -90) << QRectF(0, 0, 0.7, 0.7);
        QTest::newRow("upper left, in") << QPointF(0.2, 0.2) << QPoint(190, 90) << QRectF(0.6, 0.6, 0.1, 0.1);
        QTest::newRow("lower right, out") << QPointF(0.7, 0.7) << QPoint(140, 90) << QRectF(0.2, 0.2, 0.8, 0.8);
        QTest::newRow("lower right, in") << QPointF(0.7, 0.7) << QPoint(-180, -90) << QRectF(0.2, 0.2, 0.1, 0.1);
    }

    void aDragOfACornerResizes()
    {
        QFETCH(QPointF, corner);
        QFETCH(QPoint, by);
        QFETCH(QRectF, result);

        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();
        drag(s, at(corner.x(), corner.y()), by);
        COMPARE_AREA(s, result);
    }

    // The smallest area keeps room for the pointer that moves it.
    void aSmallAreaStillMoves()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        setArea(s, QRectF(0.4, 0.4, 0.1, 0.1));
        drag(s, at(0.45, 0.45), QPoint(20, 10));
        COMPARE_AREA(s, 0.5, 0.5, 0.1, 0.1);
    }

    // A finger that drags the area down does not scroll the page.
    void aFingerMovesTheAreaAndNotThePage()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();
        const std::unique_ptr<QPointingDevice> finger(QTest::createTouchDevice());
        const QPoint from = at(0.45, 0.3);
        QTest::touchEvent(s.window(), finger.get()).press(0, from);
        for (int y = 2; y <= 30; y += 2) {
            QTest::touchEvent(s.window(), finger.get()).move(0, from + QPoint(0, y));
        }
        QTest::touchEvent(s.window(), finger.get()).release(0, from + QPoint(0, 30));
        COMPARE_AREA(s, 0.2, 0.5, 0.5, 0.5);
        QCOMPARE(s.value("scrolled").toReal(), 0.0);
    }

    void theKeysMoveAndResize()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        // The first Tab stop is the area, and the second one is the lower right corner.
        s.key(Qt::Key_Tab);
        QQuickItem* part = s.window()->activeFocusItem();
        QVERIFY(part);
        QVERIFY(part->property("visualFocus").toBool());
        s.key(Qt::Key_Right);
        COMPARE_AREA(s, 0.21, 0.2, 0.5, 0.5);
        s.key(Qt::Key_Down, Qt::ShiftModifier);
        COMPARE_AREA(s, 0.21, 0.3, 0.5, 0.5);
        s.key(Qt::Key_Left);
        s.key(Qt::Key_Up);
        COMPARE_AREA(s, 0.2, 0.29, 0.5, 0.5);

        s.key(Qt::Key_Tab);
        QVERIFY(s.window()->activeFocusItem() != part);
        s.key(Qt::Key_Right, Qt::ShiftModifier);
        s.key(Qt::Key_Up);
        COMPARE_AREA(s, 0.2, 0.29, 0.6, 0.49);
        for (int press = 0; press < 9; ++press) {
            s.key(Qt::Key_Left, Qt::ShiftModifier);
            s.key(Qt::Key_Down, Qt::ShiftModifier);
        }
        COMPARE_AREA(s, 0.2, 0.29, 0.1, 0.71);

        // At a limit there is no new value.
        const int before = edits(s);
        s.key(Qt::Key_Left);
        s.key(Qt::Key_Down);
        QCOMPARE(edits(s), before);

        // A shortcut of the window, such as Alt and Left for the page before, is not a move.
        s.key(Qt::Key_Right, Qt::AltModifier);
        QCOMPARE(edits(s), before);
    }

    void aValueOfTheAppStays_data()
    {
        QTest::addColumn<QRectF>("value");
        QTest::addColumn<QRectF>("afterRight");
        QTest::newRow("more digits") << QRectF(0.1234, 0.3333, 0.4567, 0.5555) << QRectF(0.13, 0.3333, 0.4567, 0.5555);
        QTest::newRow("past the right edge") << QRectF(0.3, 0.2, 2, 0.5) << QRectF();
        QTest::newRow("past the right edge, at a limit with an error in its last digit")
            << QRectF(0.5, 0.1, 0.8, 0.5) << QRectF();
        QTest::newRow("at the right edge") << QRectF(0.2, 0.2, 0.8, 0.5) << QRectF();
        QTest::newRow("past the lower right corner") << QRectF(-0.5, 0.8, 0.4, 0.5) << QRectF(0.01, 0.5, 0.4, 0.5);
        QTest::newRow("no size") << QRectF(0.5, 0.5, 0, -1) << QRectF(0.51, 0.5, 0.1, 0.1);
        QTest::newRow("below the smallest size") << QRectF(0.5, 0.5, 0.02, 0.02) << QRectF(0.51, 0.5, 0.02, 0.02);
    }

    void aValueOfTheAppStays()
    {
        QFETCH(QRectF, value);
        QFETCH(QRectF, afterRight);

        QmlScene s;
        QVERIFY(s.load(kScene));
        setArea(s, value);
        // The focus, a click and a press do not change it.
        s.key(Qt::Key_Tab);
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, at(0.52, 0.52));
        QCOMPARE(edits(s), 0);
        QCOMPARE(area(s), value);

        // The drawing stays on the surface.
        QQuickItem* part = s.window()->activeFocusItem();
        QVERIFY(part);
        QVERIFY(part->x() >= 0 && part->y() >= 0);
        QVERIFY(part->width() > 0 && part->height() > 0);
        QCOMPARE_LE(part->x() + part->width(), 200.0 + 1e-6);
        QCOMPARE_LE(part->y() + part->height(), 100.0 + 1e-6);

        // The first change of the user starts from what the drawing shows. An area at the right edge cannot
        // move to the right, so there is no change.
        s.key(Qt::Key_Right);
        QCOMPARE(edits(s), afterRight.isNull() ? 0 : 1);
        COMPARE_AREA(s, afterRight.isNull() ? value : afterRight);
    }

    void aSizeBelowTheSmallestOneDoesNotJump()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        setArea(s, QRectF(0.5, 0.5, 0.02, 0.3));
        s.key(Qt::Key_Tab);
        s.key(Qt::Key_Tab);
        s.key(Qt::Key_Left);
        QCOMPARE(edits(s), 0);
        s.key(Qt::Key_Right);
        COMPARE_AREA(s, 0.5, 0.5, 0.03, 0.3);
    }

    void aScreenReaderGetsTheValues()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QAccessibleInterface* editor = QAccessible::queryAccessibleInterface(s.item(QStringLiteral("editor")));
        QVERIFY(editor);
        QCOMPARE(editor->text(QAccessible::Name), QStringLiteral("Active area, 20%, 20%, 50%, 50%"));

        QAccessibleInterface* position = face(s, QStringLiteral("Position"));
        QVERIFY(position);
        QCOMPARE(position->text(QAccessible::Description), QStringLiteral("Left edge 20%, top edge 20%"));
        QVERIFY(position->valueInterface());
        QCOMPARE(position->valueInterface()->currentValue().toInt(), 20);
        position->actionInterface()->doAction(QAccessibleActionInterface::increaseAction());
        COMPARE_AREA(s, 0.21, 0.2, 0.5, 0.5);
        QCOMPARE(position->valueInterface()->currentValue().toInt(), 21);

        QAccessibleInterface* size = face(s, QStringLiteral("Size"));
        QVERIFY(size);
        QCOMPARE(size->text(QAccessible::Description), QStringLiteral("Width 50%, height 50%"));
        size->actionInterface()->doAction(QAccessibleActionInterface::decreaseAction());
        COMPARE_AREA(s, 0.21, 0.2, 0.49, 0.5);
        QCOMPARE(size->valueInterface()->currentValue().toInt(), 49);

        // A program can also give the value. It then reads where the area stopped.
        position->valueInterface()->setCurrentValue(30);
        COMPARE_AREA(s, 0.3, 0.2, 0.49, 0.5);
        QCOMPARE(position->valueInterface()->currentValue().toInt(), 30);
        position->valueInterface()->setCurrentValue(90);
        COMPARE_AREA(s, 0.51, 0.2, 0.49, 0.5);
        QCOMPARE(position->valueInterface()->currentValue().toInt(), 51);
        size->valueInterface()->setCurrentValue(40);
        COMPARE_AREA(s, 0.51, 0.2, 0.4, 0.5);
        setArea(s, QRectF(0.1, 0.2, 0.4, 0.5));
        QCOMPARE(position->valueInterface()->currentValue().toInt(), 10);

        const int before = edits(s);
        s.item(QStringLiteral("editor"))->setProperty("enabled", false);
        size->actionInterface()->doAction(QAccessibleActionInterface::increaseAction());
        size->valueInterface()->setCurrentValue(70);
        QCOMPARE(edits(s), before);
        QCOMPARE(size->valueInterface()->currentValue().toInt(), 40);
    }
};

QTEST_MAIN(TestAreaEditor)
#include "test_area_editor.moc"

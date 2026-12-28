// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The color button and the picker that it opens.

#include "QmlScene.h"

#include <QColor>

const char* const kOneButton = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 480
    height: 500
    property int edits: 0

    ColorButton {
        objectName: "button"
        text: "Border"
        color: "#336699"
        onEdited: edits++
    }
})";

class TestColorButton : public QObject
{
    Q_OBJECT

private:
    static QQuickItem* picker(const QmlScene& s)
    {
        const QList<QObject*> popups = s.openPopups();
        return popups.size() == 1 ? popups.first()->property("contentItem").value<QQuickItem*>() : nullptr;
    }

private Q_SLOTS:
    void thePickerHasItsFullSize_data()
    {
        QTest::addColumn<QPoint>("place");
        QTest::newRow("room below the button") << QPoint(20, 20);
        QTest::newRow("button at the bottom right") << QPoint(380, 460);
    }

    void thePickerHasItsFullSize()
    {
        QFETCH(QPoint, place);
        QmlScene s;
        QVERIFY(s.load(kOneButton));
        QQuickItem* button = s.item(QStringLiteral("button"));
        QVERIFY(button);
        button->setPosition(place);
        s.click(button);
        QTRY_VERIFY(picker(s));
        s.settle();
        QQuickItem* open = picker(s);
        QVERIFY(open->implicitWidth() > 200 && open->implicitHeight() > 200);
        QCOMPARE(open->size(), QSizeF(open->implicitWidth(), open->implicitHeight()));

        // All of it is in the window, so the pointer reaches each part.
        const QRectF area = open->mapRectToScene(QRectF(QPointF(), open->size()));
        QVERIFY2(QRectF(0, 0, 480, 500).contains(area), qPrintable(QDebug::toString(area)));

        // The middle of the field for saturation and brightness.
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, area.topLeft().toPoint() + QPoint(132, 84));
        QCOMPARE(s.value("edits").toInt(), 1);
        QVERIFY(button->property("color").value<QColor>() != QColor(0x33, 0x66, 0x99));
        QVERIFY(button->property("open").toBool());

        s.key(Qt::Key_Escape);
        QTRY_VERIFY(!button->property("open").toBool());
    }

    void theButtonClosesThePicker()
    {
        QmlScene s;
        QVERIFY(s.load(kOneButton));
        QQuickItem* button = s.item(QStringLiteral("button"));
        QVERIFY(button);
        s.click(button);
        QVERIFY(button->property("open").toBool());
        s.click(button);
        QVERIFY(!button->property("open").toBool());
        s.click(button);
        QVERIFY(button->property("open").toBool());
        // Beside the button and the picker.
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(470, 490));
        QVERIFY(!button->property("open").toBool());
    }

    // The button is smaller at the end of a long press. The picker has the same place as after a short one.
    void thePlaceAfterALongPress()
    {
        QmlScene s;
        QVERIFY(s.load(kOneButton));
        QQuickItem* button = s.item(QStringLiteral("button"));
        QVERIFY(button);
        button->setPosition(QPointF(20, 20));
        s.settle();
        const QPoint middle = s.center(button);
        QTest::mousePress(s.window(), Qt::LeftButton, {}, middle);
        QTRY_VERIFY(button->scale() < 0.96);
        QTest::mouseRelease(s.window(), Qt::LeftButton, {}, middle);
        QTRY_VERIFY(picker(s));
        QTRY_COMPARE(button->scale(), 1.0);
        s.settle();
        QCOMPARE(picker(s)->mapToScene(QPointF()), QPointF(20, 20 + button->height() + 6));
    }
};

QTEST_MAIN(TestColorButton)
#include "test_color_button.moc"

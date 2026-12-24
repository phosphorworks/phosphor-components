// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The actions "increase" and "decrease" of a screen reader tell the app about
// the new value, as a key does. Qt alone changes the value and sends no signal.

#include "QmlScene.h"

#include <QAccessible>
#include <QGuiApplication>
#include <QStyleHints>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

// `level` is the value of the app. Each control shows it, and `calls` has the
// values that the control sent.
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Window {
    id: root

    property real level: 40
    property var calls: []
    property int own: 0
    property bool on: true
    property bool mirrored: false
    property color color: "#ff8000"
    property int edits: 0

    function take(value) {
        calls = calls.concat([value]);
        level = value;
    }

    width: 400
    height: 900

    Column {
        width: 400
        enabled: root.on
        LayoutMirroring.enabled: root.mirrored
        LayoutMirroring.childrenInherit: true

        BigSlider {
            objectName: "big"
            to: 100
            stepSize: 5
            value: root.level
            onMoved: root.take(value)
        }
        Style.Slider {
            objectName: "slider"
            to: 100
            stepSize: 5
            value: root.level
            onMoved: root.take(value)
        }
        Style.SpinBox {
            objectName: "spin"
            to: 100
            stepSize: 5
            value: root.level
            onValueModified: root.take(value)
        }
        BigSlider {
            objectName: "own"
            to: 100
            stepSize: 5
            value: root.level
            onMoved: root.take(value)
            Accessible.onIncreaseAction: ++root.own
        }
        Style.Slider {
            objectName: "whole"
            to: 1
            value: 0.5
            onMoved: root.take(value)
        }
        Style.SpinBox {
            objectName: "wrapping"
            to: 100
            stepSize: 5
            wrap: true
            value: 100
            onValueModified: root.take(value)
        }
        Style.SpinBox {
            objectName: "reversed"
            from: 100
            to: 0
            stepSize: 5
            value: 40
            onValueModified: root.take(value)
        }
        CurveEditor {
            objectName: "curve"
            onEdited: ++root.edits
        }
        ColorPicker {
            objectName: "picker"
            color: root.color
            onEdited: ++root.edits
        }
    }
}
)QML";

QAccessibleActionInterface* actions(QQuickItem* item)
{
    QAccessibleInterface* face = item ? QAccessible::queryAccessibleInterface(item) : nullptr;
    return face ? face->actionInterface() : nullptr;
}

// The slider with this name for a screen reader, below `top`.
QQuickItem* named(QQuickItem* top, const QString& name)
{
    for (QQuickItem* item : QmlScene::descendants(top)) {
        QAccessibleInterface* face = QAccessible::queryAccessibleInterface(item);
        if (face && face->role() == QAccessible::Slider && face->text(QAccessible::Name) == name) {
            return item;
        }
    }
    return nullptr;
}

const QString& up()
{
    return QAccessibleActionInterface::increaseAction();
}

const QString& down()
{
    return QAccessibleActionInterface::decreaseAction();
}

QVariantList calls(const QmlScene& s)
{
    return s.value("calls").toList();
}

} // namespace

class TestAccessibleSteps : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QAccessible::setActive(true);
        // The offscreen platform has no hover effects of its own.
        QGuiApplication::styleHints()->setUseHoverEffects(true);
    }

    void aStepReachesTheApp_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("mirrored");
        for (const char* name : {"big", "slider", "spin"}) {
            QTest::addRow("%s", name) << QString::fromLatin1(name) << false;
            QTest::addRow("%s, mirrored", name) << QString::fromLatin1(name) << true;
        }
    }

    void aStepReachesTheApp()
    {
        QFETCH(QString, name);
        QFETCH(bool, mirrored);

        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("mirrored", mirrored);
        QQuickItem* control = s.item(name);
        QAccessibleActionInterface* act = actions(control);
        QVERIFY(act);
        QVERIFY(act->actionNames().contains(up()));

        // Increase gives a higher value in each layout direction, and one signal.
        act->doAction(up());
        QCOMPARE(calls(s), QVariantList{45});
        act->doAction(down());
        act->doAction(down());
        QCOMPARE(calls(s), QVariantList({45, 40, 35}));

        // The control still follows the app, and the app gets no call for its own change.
        s.root()->setProperty("level", 100);
        QCOMPARE(control->property("value").toReal(), 100.0);
        // At the end of the range there is no new value.
        act->doAction(up());
        QCOMPARE(calls(s).size(), 3);

        s.root()->setProperty("on", false);
        act->doAction(down());
        QCOMPARE(calls(s).size(), 3);
        QCOMPARE(control->property("value").toReal(), 100.0);
    }

    // A key still sends one signal.
    void aKeySendsOneSignal_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("big") << QStringLiteral("big");
        QTest::newRow("slider") << QStringLiteral("slider");
        QTest::newRow("spin") << QStringLiteral("spin");
    }

    void aKeySendsOneSignal()
    {
        QFETCH(QString, name);

        QmlScene s;
        QVERIFY(s.load(scene));
        s.item(name)->forceActiveFocus();
        s.key(name == QLatin1String("spin") ? Qt::Key_Up : Qt::Key_Right);
        QCOMPARE(calls(s), QVariantList{45});
    }

    // The pointer on the control and an action do not disturb each other.
    void aStepUnderThePointer_data()
    {
        aKeySendsOneSignal_data();
    }

    void aStepUnderThePointer()
    {
        QFETCH(QString, name);

        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* control = s.item(name);
        s.settle();
        const QPoint at = s.center(control);
        QTest::mouseMove(s.window(), at);
        QTRY_VERIFY(control->property("hovered").toBool());
        QCOMPARE(calls(s), QVariantList());

        actions(control)->doAction(up());
        QCOMPARE(calls(s), QVariantList{45});
        QVERIFY(control->property("hovered").toBool());

        // A move without a press leaves the value.
        QTest::mouseMove(s.window(), at + QPoint(6, 0));
        QTRY_VERIFY(control->property("hovered").toBool());
        QTest::mouseMove(s.window(), QPoint(s.window()->width() - 1, s.window()->height() - 1));
        QTRY_VERIFY(!control->property("hovered").toBool());
        QCOMPARE(calls(s), QVariantList{45});
        QCOMPARE(control->property("value").toReal(), 45.0);
    }

    // The step is the step of the key, also in these cases.
    void anActionAndAKeyGiveTheSameValue_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("key");
        QTest::newRow("a slider without a step size") << QStringLiteral("whole") << int(Qt::Key_Right);
        QTest::newRow("a spin box that wraps") << QStringLiteral("wrapping") << int(Qt::Key_Up);
        QTest::newRow("a spin box with a reversed range") << QStringLiteral("reversed") << int(Qt::Key_Up);
    }

    void anActionAndAKeyGiveTheSameValue()
    {
        QFETCH(QString, name);
        QFETCH(int, key);

        QmlScene byKey;
        QVERIFY(byKey.load(scene));
        byKey.item(name)->forceActiveFocus();
        byKey.key(key);
        QCOMPARE(calls(byKey).size(), 1);

        QmlScene s;
        QVERIFY(s.load(scene));
        actions(s.item(name))->doAction(up());
        QCOMPARE(calls(s), calls(byKey));
    }

    // At the end of the range, a step leaves the text that the user typed.
    void aStepAtTheEndKeepsTheTypedText()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("level", 100);
        QQuickItem* spin = s.item(QStringLiteral("spin"));
        auto* text = spin->property("contentItem").value<QQuickItem*>();
        QVERIFY(text);
        text->forceActiveFocus();
        QVERIFY(QMetaObject::invokeMethod(text, "selectAll"));
        s.key(Qt::Key_5);
        QCOMPARE(text->property("text").toString(), QStringLiteral("5"));
        actions(spin)->doAction(up());
        QCOMPARE(text->property("text").toString(), QStringLiteral("5"));
        QCOMPARE(calls(s), QVariantList());
    }

    // The value of a handle of the curve is its height.
    void theHandlesOfTheCurveStep_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QByteArray>("property");
        QTest::newRow("first") << QStringLiteral("First handle of the curve") << QByteArrayLiteral("y1");
        QTest::newRow("second") << QStringLiteral("Second handle of the curve") << QByteArrayLiteral("y2");
    }

    void theHandlesOfTheCurveStep()
    {
        QFETCH(QString, name);
        QFETCH(QByteArray, property);

        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* curve = s.item(QStringLiteral("curve"));
        QQuickItem* handle = named(curve, name);
        QVERIFY(handle);
        const qreal old = curve->property(property.constData()).toReal();
        actions(handle)->doAction(down());
        QCOMPARE_LT(std::abs(curve->property(property.constData()).toReal() - old + 0.01), 1e-6);
        QCOMPARE(s.value("edits").toInt(), 1);
        actions(handle)->doAction(up());
        QCOMPARE_LT(std::abs(curve->property(property.constData()).toReal() - old), 1e-6);
        QCOMPARE(s.value("edits").toInt(), 2);

        s.root()->setProperty("on", false);
        actions(handle)->doAction(up());
        actions(handle)->doAction(down());
        QCOMPARE(s.value("edits").toInt(), 2);
    }

    // An app that handles the action itself gets no second step.
    void theHandlerOfTheAppReplacesTheStep()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QAccessibleActionInterface* act = actions(s.item(QStringLiteral("own")));
        QVERIFY(act);
        act->doAction(up());
        QCOMPARE(s.value("own").toInt(), 1);
        QCOMPARE(calls(s), QVariantList());
        QCOMPARE(s.value("level").toReal(), 40.0);
    }

    // The bars of the color picker step as their keys do, and the color changes.
    void theBarsOfTheColorPickerStep_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("action");
        QTest::addColumn<qreal>("step");
        QTest::newRow("hue up") << QStringLiteral("Hue") << up() << 0.01;
        QTest::newRow("hue down") << QStringLiteral("Hue") << down() << -0.01;
        QTest::newRow("opacity down") << QStringLiteral("Opacity") << down() << -0.01;
        // The opacity is 1 at the start, so this is the end of the bar.
        QTest::newRow("opacity up") << QStringLiteral("Opacity") << up() << 0.0;
    }

    void theBarsOfTheColorPickerStep()
    {
        QFETCH(QString, name);
        QFETCH(QString, action);
        QFETCH(qreal, step);

        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* bar = named(picker, name);
        QVERIFY(bar);
        const qreal value = bar->property("value").toReal();
        const QRgb color = picker->property("color").value<QColor>().rgba();
        actions(bar)->doAction(action);
        QCOMPARE_LT(std::abs(bar->property("value").toReal() - value - step), 1e-6);
        QCOMPARE(s.value("edits").toInt(), 1);
        QCOMPARE(picker->property("color").value<QColor>().rgba() != color, step != 0);

        s.root()->setProperty("on", false);
        actions(bar)->doAction(action);
        QCOMPARE(s.value("edits").toInt(), 1);
    }
};

QTEST_MAIN(TestAccessibleSteps)
#include "test_accessible_steps.moc"

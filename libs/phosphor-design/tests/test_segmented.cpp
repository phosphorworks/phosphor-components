// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Segmented shows its focus ring when a key gives it the focus, as each other
// control does, and not only after Left or Right changed its value.

#include "QmlScene.h"

#include <QtCore/QScopeGuard>
#include <QtGui/QAccessible>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 320
    height: 160

    property var picks: []

    Column {
        anchors.centerIn: parent
        spacing: 16

        PushButton {
            objectName: "before"
            text: "Before"
            focus: true
        }

        Segmented {
            objectName: "choice"
            label: "Choice"
            options: [{ value: "a", text: "One" }, { value: "b", text: "Two" }]
            value: "a"
            onPicked: value => picks = picks.concat([value])
        }
    }
}
)QML";

// The focus ring below `choice`.
QQuickItem* ringOf(QQuickItem* choice)
{
    for (QQuickItem* item : QmlScene::descendants(choice)) {
        if (item->property("target").value<QQuickItem*>() == choice && item->property("around").isValid()) {
            return item;
        }
    }
    return nullptr;
}
} // namespace

class TestSegmented : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void tabShowsTheRingAndKeepsTheValue()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        QVERIFY(choice);
        QQuickItem* ring = ringOf(choice);
        QVERIFY(ring);
        QVERIFY(QTest::qWaitForWindowActive(s.window()));
        s.item(QStringLiteral("before"))->forceActiveFocus();
        QVERIFY(!ring->isVisible());

        s.key(Qt::Key_Tab);
        QVERIFY(choice->hasActiveFocus());
        QVERIFY2(ring->isVisible(), "Tab gives the focus and shows no ring");
        QCOMPARE(choice->property("value").toString(), QStringLiteral("a"));
        QVERIFY(s.value("picks").toList().isEmpty());

        s.key(Qt::Key_Backtab);
        QVERIFY(!choice->hasActiveFocus());
        QVERIFY(!ring->isVisible());
    }

    // The options are no items for a screen reader, so the control tells which one is on.
    void theDescriptionTellsTheOptionThatIsOn()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        QVERIFY(choice);
        QAccessibleInterface* const read = QAccessible::queryAccessibleInterface(choice);
        QVERIFY(read);
        QCOMPARE(read->role(), QAccessible::RadioButton);
        QCOMPARE(read->text(QAccessible::Name), QStringLiteral("Choice"));
        QCOMPARE(read->text(QAccessible::Description), QStringLiteral("One"));
        QVERIFY(read->state().checked);

        // Qt tells a screen reader about the change.
        static int changes = 0;
        changes = 0;
        const auto oldHandler = QAccessible::installUpdateHandler([](QAccessibleEvent* event) {
            changes += event->type() == QAccessible::DescriptionChanged ? 1 : 0;
        });
        const auto endHandler = qScopeGuard([oldHandler] {
            QAccessible::installUpdateHandler(oldHandler);
        });
        QVERIFY(QTest::qWaitForWindowActive(s.window()));
        choice->forceActiveFocus();
        s.key(Qt::Key_Right);
        QCOMPARE(read->text(QAccessible::Description), QStringLiteral("Two"));
        QCOMPARE(changes, 1);

        choice->setProperty("value", QStringLiteral("none"));
        QCOMPARE(read->text(QAccessible::Description), QString());
        QVERIFY(!read->state().checked);

        // The options can arrive after the value.
        const QVariant options = choice->property("options");
        choice->setProperty("options", QVariant());
        choice->setProperty("value", QStringLiteral("a"));
        QVERIFY(!read->state().checked);
        choice->setProperty("options", options);
        QCOMPARE(read->text(QAccessible::Description), QStringLiteral("One"));
        QVERIFY(read->state().checked);
    }

    // The value of the app can be one that no option has, for example a mode that is off.
    void aValueOfNoOptionTurnsTheMarkOff()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        QQuickItem* mark = nullptr;
        for (QQuickItem* item : QmlScene::descendants(choice)) {
            if (QByteArray(item->metaObject()->className()).startsWith("StretchIndicator_")) {
                mark = item;
            }
        }
        QVERIFY(mark);
        const auto target = [mark] {
            return mark->property("target").value<QQuickItem*>();
        };
        QQuickItem* one = target();
        QVERIFY(one);
        choice->setProperty("value", QStringLiteral("none"));
        QVERIFY(!target());
        choice->setProperty("value", QStringLiteral("a"));
        QCOMPARE(target(), one);
        choice->setProperty("value", QStringLiteral("b"));
        QVERIFY(target() && target() != one);
        // Options that arrive later are no error.
        choice->setProperty("options", QVariant());
        choice->setProperty("value", QStringLiteral("c"));
        QVERIFY(QTest::qWaitForWindowActive(s.window()));
        choice->forceActiveFocus();
        s.key(Qt::Key_Left);
        QCOMPARE(choice->property("value").toString(), QStringLiteral("c"));
    }

    // The options can arrive after the value. The mark appears at its option then.
    void theMarkAppearsWithLateOptions()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        const QVariant options = choice->property("options");
        choice->setProperty("value", QStringLiteral("b"));
        choice->setProperty("options", QVariantList());
        QQuickItem* mark = nullptr;
        for (QQuickItem* item : QmlScene::descendants(choice)) {
            if (QByteArray(item->metaObject()->className()).startsWith("StretchIndicator_")) {
                mark = item;
            }
        }
        QVERIFY(mark);
        QQuickItem* pill = mark->childItems().constFirst();
        QTRY_COMPARE(pill->opacity(), 0.0);
        QTest::qWait(50);
        QList<qreal> places;
        connect(pill, &QQuickItem::xChanged, this, [&] {
            places.append(pill->x());
        });
        choice->setProperty("options", options);
        QTRY_COMPARE(pill->opacity(), 1.0);
        QTest::qWait(200);
        auto* two = mark->property("target").value<QQuickItem*>();
        QVERIFY(two);
        QCOMPARE(places, QList<qreal>{two->mapToItem(mark, QPointF()).x()});
    }

    // With nothing on, a key goes to the nearest end.
    void aKeyStartsAtAnEndWithNothingOn()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        QVERIFY(QTest::qWaitForWindowActive(s.window()));
        choice->forceActiveFocus();
        choice->setProperty("value", QStringLiteral("none"));
        s.key(Qt::Key_Left);
        QCOMPARE(choice->property("value").toString(), QStringLiteral("b"));
        choice->setProperty("value", QStringLiteral("none"));
        s.key(Qt::Key_Right);
        QCOMPARE(choice->property("value").toString(), QStringLiteral("a"));
    }

    // There is no earlier position after "none", so the mark does not cross the options.
    void theMarkAppearsAtTheNewOption()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        QQuickItem* mark = nullptr;
        for (QQuickItem* item : QmlScene::descendants(choice)) {
            if (QByteArray(item->metaObject()->className()).startsWith("StretchIndicator_")) {
                mark = item;
            }
        }
        QVERIFY(mark);
        QQuickItem* pill = mark->childItems().constFirst();
        QTRY_COMPARE(pill->opacity(), 1.0);
        QTest::qWait(50);
        choice->setProperty("value", QStringLiteral("none"));
        QTRY_COMPARE(pill->opacity(), 0.0);
        choice->setProperty("value", QStringLiteral("b"));
        auto* two = mark->property("target").value<QQuickItem*>();
        QVERIFY(two);
        QTRY_COMPARE(pill->opacity(), 1.0);
        QCOMPARE(pill->x(), two->mapToItem(mark, QPointF()).x());
    }

    // An app moves the focus with the reason of the event.
    void theReasonOfTheFocusDecides()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        QQuickItem* before = s.item(QStringLiteral("before"));
        QVERIFY(choice && before);
        QQuickItem* ring = ringOf(choice);
        QVERIFY(ring);

        choice->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(choice->hasActiveFocus());
        QVERIFY(ring->isVisible());
        for (const Qt::FocusReason reason : {Qt::MouseFocusReason, Qt::OtherFocusReason}) {
            before->forceActiveFocus();
            choice->forceActiveFocus(reason);
            QVERIFY(choice->hasActiveFocus());
            QVERIFY2(!ring->isVisible(), "a focus that no key made shows the ring");
        }

        // The arrow keys show it, because they change the value.
        s.key(Qt::Key_Right);
        QVERIFY(ring->isVisible());
        QCOMPARE(choice->property("value").toString(), QStringLiteral("b"));
        s.key(Qt::Key_Left);
        QCOMPARE(choice->property("value").toString(), QStringLiteral("a"));
        QCOMPARE(s.value("picks").toList(), (QVariantList{QStringLiteral("b"), QStringLiteral("a")}));
    }

    void aPressHidesTheRing()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* choice = s.item(QStringLiteral("choice"));
        QVERIFY(choice);
        QQuickItem* ring = ringOf(choice);
        QVERIFY(ring);
        choice->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(ring->isVisible());

        QQuickItem* second = nullptr;
        for (QQuickItem* item : QmlScene::withProperty(choice, "on")) {
            if (!item->property("on").toBool()) {
                second = item;
            }
        }
        QVERIFY(second);
        s.click(second);
        QCOMPARE(choice->property("value").toString(), QStringLiteral("b"));
        QVERIFY(!ring->isVisible());
    }
};

QTEST_MAIN(TestSegmented)
#include "test_segmented.moc"

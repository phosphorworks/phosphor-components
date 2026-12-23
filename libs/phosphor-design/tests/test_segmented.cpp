// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Segmented shows its focus ring when a key gives it the focus, as each other
// control does, and not only after Left or Right changed its value.

#include "QmlScene.h"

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

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Scrim dims behind an overlay with Theme.shade and blocks pointer and wheel
// input. It follows Motion.reduced and emits dismissed on click or Escape.

#include "QmlScene.h"

#include <QtGui/QColor>
#include <QtGui/QWheelEvent>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 360

    property int behindClicks: 0
    property int childClicks: 0
    property int dismissedCount: 0
    property int parentEscapes: 0
    readonly property color shadeColor: Theme.shade

    Flickable {
        id: behindFlick

        objectName: "behindFlick"
        anchors.fill: parent
        contentWidth: width
        contentHeight: 900

        MouseArea {
            objectName: "behindArea"
            width: parent.width
            height: 900
            onClicked: win.behindClicks += 1
        }
    }

    Item {
        anchors.fill: parent
        Keys.onEscapePressed: win.parentEscapes += 1

        Scrim {
            id: scrim

            objectName: "scrim"
            anchors.fill: parent
            shown: false
            onDismissed: win.dismissedCount += 1

            Rectangle {
                objectName: "childCard"
                width: 120
                height: 80
                anchors.centerIn: parent

                MouseArea {
                    objectName: "childArea"
                    anchors.fill: parent
                    onClicked: win.childClicks += 1
                }
            }
        }
    }

    function setReduced(value) {
        Motion.reduced = value;
    }
}
)";

} // namespace

class TestScrim : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void clickThroughAndBlock()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* scrim = s.item(QStringLiteral("scrim"));
        QQuickItem* behind = s.item(QStringLiteral("behindArea"));
        QQuickItem* child = s.item(QStringLiteral("childArea"));
        QVERIFY(scrim && behind && child);

        // Hidden scrim passes clicks through to underlying content.
        QVERIFY(!scrim->isVisible());
        QVERIFY(!scrim->property("active").toBool());
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(24, 24));
        QCOMPARE(s.value("behindClicks").toInt(), 1);
        QCOMPARE(s.value("dismissedCount").toInt(), 0);

        // Shown scrim uses Theme.shade, blocks underlying clicks, and emits dismissed.
        scrim->setProperty("shown", true);
        s.settle();
        QVERIFY(scrim->isVisible());
        QVERIFY(scrim->property("active").toBool());
        QCOMPARE(scrim->property("color").value<QColor>(), s.value("shadeColor").value<QColor>());
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(24, 24));
        QCOMPARE(s.value("behindClicks").toInt(), 1);
        QCOMPARE(s.value("dismissedCount").toInt(), 1);

        // Child content inside scrim receives clicks without dismissing.
        s.click(child);
        QCOMPARE(s.value("childClicks").toInt(), 1);
        QCOMPARE(s.value("dismissedCount").toInt(), 1);

        // dismissOnClick: false keeps blocking underlying clicks without dismissing.
        scrim->setProperty("dismissOnClick", false);
        s.settle();
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(24, 24));
        QCOMPARE(s.value("behindClicks").toInt(), 1);
        QCOMPARE(s.value("dismissedCount").toInt(), 1);
    }

    void wheelBlocked()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* scrim = s.item(QStringLiteral("scrim"));
        QQuickItem* flick = s.item(QStringLiteral("behindFlick"));
        QVERIFY(scrim && flick);

        auto sendWheel = [&] {
            QWheelEvent wheel(QPointF(24, 24), s.window()->mapToGlobal(QPointF(24, 24)), QPoint(), QPoint(0, -120),
                              Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QCoreApplication::sendEvent(s.window(), &wheel);
        };

        // Hidden scrim lets wheel events scroll the Flickable behind it.
        sendWheel();
        QTRY_VERIFY_WITH_TIMEOUT(flick->property("contentY").toReal() > 0.0, 1000);
        QTRY_VERIFY_WITH_TIMEOUT(!flick->property("moving").toBool(), 1000);

        // Shown scrim blocks wheel events from scrolling the Flickable.
        scrim->setProperty("shown", true);
        s.settle();
        const qreal beforeY = flick->property("contentY").toReal();

        sendWheel();
        s.settle();
        QTest::qWait(40);
        QCOMPARE(flick->property("contentY").toReal(), beforeY);
    }

    void escapeAndReducedMotion()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* scrim = s.item(QStringLiteral("scrim"));
        QVERIFY(scrim);

        // Reduced motion updates opacity immediately with no animation delay.
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, true)));
        scrim->setProperty("shown", true);
        s.settle();
        QCOMPARE(scrim->opacity(), 1.0);

        scrim->forceActiveFocus();
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("dismissedCount").toInt(), 1);
        QCOMPARE(s.value("parentEscapes").toInt(), 0);

        // dismissOnEscape: false leaves Escape unaccepted so the parent handles it.
        scrim->setProperty("dismissOnEscape", false);
        s.key(Qt::Key_Escape);
        QCOMPARE(s.value("dismissedCount").toInt(), 1);
        QCOMPARE(s.value("parentEscapes").toInt(), 1);

        // Hiding under reduced motion snaps opacity to 0 immediately.
        scrim->setProperty("shown", false);
        s.settle();
        QCOMPARE(scrim->opacity(), 0.0);
        QVERIFY(!scrim->isVisible());
        QVERIFY(!scrim->property("active").toBool());

        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, false)));
    }

    void accessibleRole()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* scrim = s.item(QStringLiteral("scrim"));
        QVERIFY(scrim);

        QCOMPARE(QQmlProperty::read(scrim, QStringLiteral("Accessible.ignored"), qmlContext(scrim)).toBool(), true);
        scrim->setProperty("shown", true);
        s.settle();
        QCOMPARE(QQmlProperty::read(scrim, QStringLiteral("Accessible.ignored"), qmlContext(scrim)).toBool(), false);
        QCOMPARE(QQmlProperty::read(scrim, QStringLiteral("Accessible.name"), qmlContext(scrim)).toString(),
                 QStringLiteral("Dismiss overlay"));
    }
};

QTEST_MAIN(TestScrim)
#include "test_scrim.moc"

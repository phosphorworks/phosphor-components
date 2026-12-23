// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShellBody opens a drawer below the control that is its source, and the drawer
// follows the control when the bar moves it.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kBody = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 800
    height: 300

    ShellBody {
        objectName: "body"
        anchors.fill: parent
        source: chip
        open: true
        contentWidth: 100
        contentHeight: 80
        barContent: Item {
            objectName: "region"
            x: 200
            width: 40
            height: 40

            Item {
                id: chip
                anchors.fill: parent
            }
        }
    }
}
)";

} // namespace

class TestShellBody : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theDrawerFollowsItsSource()
    {
        QmlScene s;
        QVERIFY(s.load(kBody));
        QQuickItem* const body = s.item(QStringLiteral("body"));
        QQuickItem* const region = s.item(QStringLiteral("region"));
        QVERIFY(body && region);
        QTRY_VERIFY(body->property("_h").toReal() > 79);
        // The drawer is in the center of the chip. Its width is 100 and the width of the chip is 40.
        const auto off = [&] {
            return qAbs(region->mapToItem(body, QPointF(20, 0)).x() - 50 - body->property("_x").toReal());
        };
        QTRY_VERIFY(off() < 0.5);
        region->setX(region->x() + 150);
        QVERIFY(off() > 100);
        QVERIFY(QMetaObject::invokeMethod(body, "follow"));
        QTRY_VERIFY(off() < 0.5);

        // A closed body has no drawer to move.
        body->setProperty("open", false);
        QTRY_VERIFY(body->property("_h").toReal() < 1);
        QTest::qWait(500);
        const qreal closed = body->property("_x").toReal();
        region->setX(200);
        QVERIFY(QMetaObject::invokeMethod(body, "follow"));
        QTest::qWait(100);
        QCOMPARE(body->property("_x").toReal(), closed);
    }
};

QTEST_MAIN(TestShellBody)
#include "test_shell_body.moc"

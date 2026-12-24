// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A press opens a NotificationCard, so the card shows the pointer.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kCard = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 400
    height: 200

    property int pressed: 0
    readonly property color hover: Theme.hover

    NotificationCard {
        objectName: "card"
        x: 20
        y: 20
        title: "Files copied"
        body: "Pictures"
        time: "now"
        onPressed: parent.Window.window.pressed++
    }
}
)";

} // namespace

class TestNotificationCard : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void showsThePointer()
    {
        QmlScene s;
        QVERIFY(s.load(kCard));
        s.settle();
        QQuickItem* card = s.item(QStringLiteral("card"));
        QQuickItem* cover = s.item(QStringLiteral("hoverCover"));
        QVERIFY(card && cover);

        const auto color = [cover] {
            return cover->property("color").value<QColor>();
        };
        QTest::mouseMove(s.window(), QPoint(395, 195));
        QTRY_COMPARE(color().alpha(), 0);
        QTest::mouseMove(s.window(), s.center(card));
        QTRY_COMPARE(color(), s.value("hover").value<QColor>());
        s.click(card);
        QCOMPARE(s.value("pressed").toInt(), 1);

        card->setProperty("opens", false);
        QTRY_COMPARE(color().alpha(), 0);
        card->setProperty("opens", true);
        QTRY_VERIFY(color().alpha() > 0);
        card->setEnabled(false);
        QTRY_COMPARE(color().alpha(), 0);
    }
};

QTEST_MAIN(TestNotificationCard)
#include "test_notification_card.moc"

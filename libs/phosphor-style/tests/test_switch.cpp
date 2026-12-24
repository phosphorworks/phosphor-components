// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The size of a switch, and the place of its track in it.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import QtQuick.Controls
import Phosphor.Style as Style

Window {
    width: 320
    height: 400

    Column {
        Style.Switch { objectName: "bare" }
        Style.Switch { objectName: "bareMirrored"; LayoutMirroring.enabled: true }
        Style.Switch { objectName: "text"; text: "Wi-Fi" }
        Style.Switch { objectName: "textMirrored"; text: "Wi-Fi"; LayoutMirroring.enabled: true }
    }
}
)QML";
} // namespace

class TestSwitch : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aSwitchWithNoTextIsAsWideAsItsTrack_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("left to right") << QStringLiteral("bare");
        QTest::newRow("mirrored") << QStringLiteral("bareMirrored");
    }

    void aSwitchWithNoTextIsAsWideAsItsTrack()
    {
        QFETCH(QString, name);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* item = s.item(name);
        QVERIFY(item);
        auto* track = item->property("indicator").value<QQuickItem*>();
        QVERIFY(track);
        QCOMPARE(track->width(), 44.0);
        QCOMPARE(item->implicitWidth(), track->width());
        QCOMPARE(item->implicitHeight(), track->height());
        QCOMPARE(track->x(), 0.0);
    }

    void theTextKeepsItsGapToTheTrack_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("mirrored");
        QTest::newRow("left to right") << QStringLiteral("text") << false;
        QTest::newRow("mirrored") << QStringLiteral("textMirrored") << true;
    }

    void theTextKeepsItsGapToTheTrack()
    {
        QFETCH(QString, name);
        QFETCH(bool, mirrored);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* item = s.item(name);
        QVERIFY(item);
        QCOMPARE(item->property("mirrored").toBool(), mirrored);
        auto* track = item->property("indicator").value<QQuickItem*>();
        auto* text = item->property("contentItem").value<QQuickItem*>();
        QVERIFY(track && text);
        const qreal room = track->width() + item->property("spacing").toReal();
        QCOMPARE(text->property("leftPadding").toReal(), mirrored ? 0.0 : room);
        QCOMPARE(text->property("rightPadding").toReal(), mirrored ? room : 0.0);
        QVERIFY(item->implicitWidth() > room);
        QCOMPARE(track->x(), mirrored ? item->width() - track->width() : 0.0);
    }
};

QTEST_MAIN(TestSwitch)
#include "test_switch.moc"

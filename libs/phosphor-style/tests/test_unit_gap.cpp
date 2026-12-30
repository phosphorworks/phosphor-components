// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The gap between the number and the unit of a Slider and a SpinBox: "58%",
// "40 px", and "58 %" in a locale that writes the space.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)

namespace {

// The visible text of the unit below \a control.
QQuickItem* unitOf(QQuickItem* control, const QString& unit)
{
    const auto items = QmlScene::withProperty(control, "textFormat");
    for (QQuickItem* item : items) {
        if (item->property("text").toString() == unit) {
            return item;
        }
    }
    return nullptr;
}

} // namespace

class TestUnitGap : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void gap_data()
    {
        QTest::addColumn<QString>("unit");
        QTest::addColumn<QString>("locale");
        QTest::addColumn<int>("gap");

        QTest::newRow("percent") << "%" << "en_US" << 0;
        QTest::newRow("percent, C") << "%" << "C" << 0;
        QTest::newRow("percent, German") << "%" << "de_DE" << 4;
        QTest::newRow("percent, Swiss German") << "%" << "de_CH" << 0;
        QTest::newRow("percent, French") << "%" << "fr_CA" << 4;
        QTest::newRow("percent, Spanish") << "%" << "es_ES" << 4;
        QTest::newRow("percent, Mexican Spanish") << "%" << "es_MX" << 0;
        QTest::newRow("percent, Liechtenstein") << "%" << "de_LI" << 0;
        QTest::newRow("percent, Dutch") << "%" << "nl_NL" << 0;
        QTest::newRow("pixels") << "px" << "en_US" << 4;
        QTest::newRow("pixels, Swiss German") << "px" << "de_CH" << 4;
    }

    void gap()
    {
        QFETCH(QString, unit);
        QFETCH(QString, locale);
        QFETCH(int, gap);

        QmlScene scene;
        QVERIFY(scene.load(QStringLiteral(R"(
            import QtQuick
            import Phosphor.Style as Style
            Window {
                width: 400
                height: 100
                Style.Slider {
                    objectName: "slider"
                    width: 300
                    to: 100
                    value: 100
                    suffix: "%1"
                    locale: Qt.locale("%2")
                }
                Style.SpinBox {
                    objectName: "spinBox"
                    y: 40
                    width: 200
                    to: 100
                    value: 58
                    suffix: "%1"
                    locale: Qt.locale("%2")
                }
            }
        )")
                               .arg(unit, locale)
                               .toUtf8()));
        scene.settle();

        // The number is right-aligned in the item before the unit.
        QQuickItem* slider = scene.item(QStringLiteral("slider"));
        QQuickItem* sliderUnit = unitOf(slider, unit);
        QVERIFY(sliderUnit);
        QQuickItem* number = nullptr;
        const auto siblings = sliderUnit->parentItem()->childItems();
        for (QQuickItem* sibling : siblings) {
            if (sibling != sliderUnit) {
                number = sibling;
            }
        }
        QVERIFY(number);
        QCOMPARE(sliderUnit->x() - number->x() - number->width(), gap);
        // The unit ends at the edge of the slider, so the track kept its room.
        QCOMPARE(sliderUnit->mapToItem(slider, QPointF(sliderUnit->width(), 0)).x(), slider->width());

        // The number is in the center of the space before the unit.
        QQuickItem* spinBox = scene.item(QStringLiteral("spinBox"));
        QQuickItem* spinUnit = unitOf(spinBox, unit);
        QVERIFY(spinUnit);
        QQuickItem* input = spinUnit->parentItem();
        const qreal rightPadding = input->property("rightPadding").toReal();
        QCOMPARE(rightPadding, spinUnit->width() + gap);
        const qreal end = (input->width() - rightPadding + input->property("contentWidth").toReal()) / 2;
        QCOMPARE(spinUnit->x() - end, gap);
    }

    // A number that `format` writes has its unit after it, as each other number has.
    void aFormattedNumberHasItsUnit()
    {
        QmlScene scene;
        QVERIFY(scene.load(R"(
            import QtQuick
            import Phosphor.Style as Style
            Window {
                width: 400
                height: 100
                Style.Slider {
                    objectName: "number"
                    width: 300
                    to: 240
                    value: 1.5
                    suffix: "s"
                    format: minutes => String(Math.round(minutes * 60))
                    formatIsNumber: true
                }
                Style.Slider {
                    objectName: "text"
                    y: 40
                    width: 300
                    to: 240
                    suffix: "s"
                    format: () => "Never"
                }
            }
        )"));
        scene.settle();

        QQuickItem* const number = scene.item(QStringLiteral("number"));
        QQuickItem* const unit = unitOf(number, QStringLiteral("s"));
        QVERIFY(unit && unit->isVisible());
        QVERIFY(unitOf(number, QStringLiteral("90")));
        QCOMPARE(unit->mapToItem(number, QPointF(unit->width(), 0)).x(), number->width());

        QQuickItem* const text = scene.item(QStringLiteral("text"));
        QVERIFY(unitOf(text, QStringLiteral("Never")));
        QQuickItem* const hidden = unitOf(text, QStringLiteral("s"));
        QVERIFY(!hidden || !hidden->isVisible());
    }
};

QTEST_MAIN(TestUnitGap)

#include "test_unit_gap.moc"

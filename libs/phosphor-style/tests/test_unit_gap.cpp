// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The gap between the number and the unit of a Slider and a SpinBox: "58%",
// "40 px", and "58 %" in a locale that writes the space. Also the number itself.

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

    void onlyANumberWithFiveDigitsHasASeparator_data()
    {
        QTest::addColumn<double>("value");
        QTest::addColumn<int>("decimals");
        QTest::addColumn<QString>("locale");
        QTest::addColumn<QString>("text");

        QTest::newRow("four digits") << 1000.0 << 0 << "en_US" << "1000";
        QTest::newRow("most of four digits") << 9999.0 << 0 << "en_US" << "9999";
        QTest::newRow("five digits") << 10000.0 << 0 << "en_US" << "10,000";
        QTest::newRow("negative") << -1000.0 << 0 << "en_US" << "-1000";
        QTest::newRow("negative, five digits") << -10000.0 << 0 << "en_US" << "-10,000";
        QTest::newRow("decimals") << 1234.5 << 2 << "en_US" << "1234.50";
        QTest::newRow("five digits after rounding") << 9999.96 << 1 << "en_US" << "10,000.0";
        QTest::newRow("German") << 1234.5 << 1 << "de_DE" << "1234,5";
        QTest::newRow("German, five digits") << 12345.0 << 0 << "de_DE" << "12.345";
        QTest::newRow("no separator") << 10000.0 << 0 << "C" << "10000";
    }

    void onlyANumberWithFiveDigitsHasASeparator()
    {
        QFETCH(double, value);
        QFETCH(int, decimals);
        QFETCH(QString, locale);
        QFETCH(QString, text);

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
                    from: -20000
                    to: 20000
                    value: %1
                    decimals: %2
                    locale: Qt.locale("%3")
                }
                Style.SpinBox {
                    objectName: "spinBox"
                    y: 40
                    width: 200
                    from: -20000
                    to: 20000
                    value: Math.round(%1)
                    locale: Qt.locale("%3")
                }
            }
        )")
                               .arg(QString::number(value), QString::number(decimals), locale)
                               .toUtf8()));
        scene.settle();
        QVariant shown;
        QVERIFY(QMetaObject::invokeMethod(scene.item(QStringLiteral("slider")), "_text", Q_RETURN_ARG(QVariant, shown),
                                          Q_ARG(QVariant, value)));
        QCOMPARE(shown.toString(), text);
        if (decimals == 0) {
            QCOMPARE(scene.item(QStringLiteral("spinBox"))->property("displayText").toString(), text);
        }
    }

    void aNumberThatRoundsToZeroHasNoSign_data()
    {
        QTest::addColumn<double>("value");
        QTest::addColumn<int>("decimals");
        QTest::addColumn<QString>("locale");
        QTest::addColumn<QString>("text");

        QTest::newRow("no decimals") << -0.4 << 0 << "en_US" << "0";
        QTest::newRow("one decimal") << -0.04 << 1 << "en_US" << "0.0";
        QTest::newRow("two decimals") << -0.004 << 2 << "en_US" << "0.00";
        QTest::newRow("four decimals") << -0.00004 << 4 << "en_US" << "0.0000";
        QTest::newRow("German") << -0.004 << 2 << "de_DE" << "0,00";
        QTest::newRow("negative zero") << -0.0 << 2 << "en_US" << "0.00";
        QTest::newRow("positive") << 0.004 << 2 << "en_US" << "0.00";
        QTest::newRow("the smallest number with a sign") << -0.006 << 2 << "en_US" << "-0.01";
        QTest::newRow("the lowest value") << -1.0 << 2 << "en_US" << "-1.00";
    }

    void aNumberThatRoundsToZeroHasNoSign()
    {
        QFETCH(double, value);
        QFETCH(int, decimals);
        QFETCH(QString, locale);
        QFETCH(QString, text);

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
                    from: -1
                    to: 1
                    value: 0.5
                    decimals: %1
                    locale: Qt.locale("%2")
                }
            }
        )")
                               .arg(decimals)
                               .arg(locale)
                               .toUtf8()));
        scene.settle();
        QQuickItem* const slider = scene.item(QStringLiteral("slider"));
        slider->setProperty("value", value);
        const auto items = QmlScene::withProperty(slider, "textFormat");
        QStringList shown;
        for (const QQuickItem* item : items) {
            if (!item->property("text").toString().isEmpty()) {
                shown.append(item->property("text").toString());
            }
        }
        QCOMPARE(shown, QStringList{text});
        QCOMPARE(slider->property("value").toDouble(), value);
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

    // A word in place of the lowest value moves no track. A number that is longer than both ends has its room, but only
    // after the user let go.
    void theTrackKeepsItsPlace()
    {
        QmlScene scene;
        QVERIFY(scene.load(R"(
            import QtQuick
            import Phosphor.Style as Style
            Window {
                width: 400
                height: 100
                Style.Slider {
                    objectName: "word"
                    width: 300
                    to: 240
                    suffix: "min"
                    format: value => value === 0 ? "Never" : String(value)
                    formatIsNumber: value => value !== 0
                }
                Style.Slider {
                    objectName: "wordAtTheEnd"
                    y: 70
                    width: 300
                    from: 1
                    to: 60
                    stepSize: 1
                    value: 60
                    suffix: "min"
                    format: value => value === 60 ? "Off" : String(value)
                    formatIsNumber: value => value !== 60
                }
                Style.Slider {
                    objectName: "long"
                    y: 40
                    width: 300
                    from: 50
                    to: 300
                    value: 100
                    suffix: "%"
                    format: value => String(value)
                    formatIsNumber: true
                }
            }
        )"));
        scene.settle();
        const auto track = [](const QQuickItem* slider) {
            return slider->property("availableWidth").toReal();
        };

        QQuickItem* const word = scene.item(QStringLiteral("word"));
        const qreal withWord = track(word);
        word->setProperty("value", 5);
        QCOMPARE(track(word), withWord);
        QQuickItem* const end = scene.item(QStringLiteral("wordAtTheEnd"));
        const qreal atTheEnd = track(end);
        end->setProperty("value", 59);
        QCOMPARE(track(end), atTheEnd);

        QQuickItem* const longer = scene.item(QStringLiteral("long"));
        const qreal before = track(longer);
        const QPoint middle = longer->mapToScene(QPointF(before / 2, longer->height() / 2)).toPoint();
        QTest::mousePress(scene.window(), Qt::LeftButton, Qt::NoModifier, middle);
        QVERIFY(longer->property("pressed").toBool());
        longer->setProperty("value", 112.3456);
        QCOMPARE(track(longer), before);
        QTest::mouseRelease(scene.window(), Qt::LeftButton, Qt::NoModifier, middle);
        longer->setProperty("value", 112.3456);
        QVERIFY(track(longer) < before);
        QQuickItem* const number = unitOf(longer, QStringLiteral("112.3456"));
        QVERIFY(number);
        QVERIFY(number->property("implicitWidth").toReal() <= number->width());
    }
};

QTEST_MAIN(TestUnitGap)

#include "test_unit_gap.moc"

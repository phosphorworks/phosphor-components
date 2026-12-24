// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The grip of a Slider has the color for what is behind it: the fill at each
// value above the lowest one, and the empty track at the lowest value. The grip
// stays on the fill while the fill moves.

#include "QmlScene.h"

#include <QElapsedTimer>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Window {
    readonly property color ink: Theme.ink
    readonly property color text: Theme.text
    property bool rightToLeft: false
    property int corners: 16
    property int sliderWidth: 300

    width: 320
    height: 60

    Binding { target: Metrics; property: "corners"; value: corners }
    Binding { target: Motion; property: "preset"; value: "lively" }

    Style.Slider {
        objectName: "slider"
        width: sliderWidth
        from: -1
        to: 99
        value: -1
        stepSize: 1
        suffix: "%"
        LayoutMirroring.enabled: rightToLeft
        LayoutMirroring.childrenInherit: true
    }
}
)QML";
} // namespace

class TestSliderGrip : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theGripHasTheColorForWhatIsBehindIt_data()
    {
        QTest::addColumn<int>("steps");
        QTest::addColumn<bool>("mirrored");
        QTest::addColumn<bool>("enabled");
        QTest::addColumn<int>("corners");
        for (const bool mirrored : {false, true}) {
            for (const bool enabled : {true, false}) {
                for (const int corners : {0, 16}) {
                    for (const int steps : {0, 1, 2, 6, 7, 50, 100}) {
                        QTest::addRow("%d steps, %s, %s, corners %d", steps, mirrored ? "mirrored" : "left to right",
                                      enabled ? "enabled" : "disabled", corners)
                            << steps << mirrored << enabled << corners;
                    }
                }
            }
        }
    }

    void theGripHasTheColorForWhatIsBehindIt()
    {
        QFETCH(int, steps);
        QFETCH(bool, mirrored);
        QFETCH(bool, enabled);
        QFETCH(int, corners);

        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("rightToLeft", mirrored);
        s.root()->setProperty("corners", corners);
        QQuickItem* slider = s.item(QStringLiteral("slider"));
        QVERIFY(slider);
        slider->setEnabled(enabled);
        slider->setProperty("value", steps - 1);

        auto* track = slider->property("background").value<QQuickItem*>();
        auto* grip = slider->property("handle").value<QQuickItem*>();
        QVERIFY(track && grip);
        QCOMPARE(slider->property("mirrored").toBool(), mirrored);
        QQuickItem* fill = track->childItems().constFirst();

        const bool filled = steps > 0;
        QCOMPARE(fill->isVisible(), filled);
        QCOMPARE(grip->property("color").value<QColor>(), s.value(filled ? "ink" : "text").value<QColor>());

        // The fill starts at the side of the lowest value, and its end has the
        // value. The grip is 4 px from the end of the fill.
        const auto span = [slider](QQuickItem* item) {
            return item->mapRectToItem(slider, QRectF(0, 0, item->width(), item->height()));
        };
        const auto start = [&](const QRectF& rect) {
            return mirrored ? span(track).right() - rect.right() : rect.left() - span(track).left();
        };
        const qreal end = track->width() * steps / 100;
        QTRY_COMPARE_LT(std::abs(start(span(grip)) - std::clamp(end - 8, 4.0, track->width() - 8)), 0.1);
        if (filled) {
            QTRY_COMPARE_GE(fill->width(), end - 0.1);
            QCOMPARE_LT(std::abs(start(span(fill))), 0.1);
            QTRY_VERIFY(span(fill).adjusted(-0.1, 0, 0.1, 0).contains(span(grip)));
        }
    }

    void theGripStaysOnTheFillWhileItMoves_data()
    {
        QTest::addColumn<bool>("mirrored");
        QTest::newRow("left to right") << false;
        QTest::newRow("mirrored") << true;
    }

    // The lively spring moves past its target.
    void theGripStaysOnTheFillWhileItMoves()
    {
        QFETCH(bool, mirrored);

        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("rightToLeft", mirrored);
        QQuickItem* slider = s.item(QStringLiteral("slider"));
        QVERIFY(slider);
        auto* track = slider->property("background").value<QQuickItem*>();
        auto* grip = slider->property("handle").value<QQuickItem*>();
        QVERIFY(track && grip);
        QCOMPARE(slider->property("mirrored").toBool(), mirrored);
        QQuickItem* fill = track->childItems().constFirst();
        const auto span = [slider](QQuickItem* item) {
            return item->mapRectToItem(slider, QRectF(0, 0, item->width(), item->height()));
        };

        int moves = 0;
        const auto watch = [&](int milliseconds) {
            QElapsedTimer timer;
            timer.start();
            qreal last = fill->width();
            while (timer.elapsed() < milliseconds) {
                QTest::qWait(1);
                moves += fill->width() != last ? 1 : 0;
                last = fill->width();
                if (!span(fill).adjusted(-0.1, 0, 0.1, 0).contains(span(grip))
                    || !span(track).adjusted(-0.1, 0, 0.1, 0).contains(span(fill))) {
                    qWarning() << "track" << span(track) << "fill" << span(fill) << "grip" << span(grip);
                    return false;
                }
            }
            return true;
        };

        slider->setProperty("value", 0);
        QVERIFY(watch(50));
        slider->setProperty("value", 4);
        QVERIFY(watch(50));
        slider->setProperty("value", 99);
        QVERIFY(watch(1000));
        slider->setProperty("value", 0);
        QVERIFY(watch(1000));
        slider->setProperty("value", 60);
        QVERIFY(watch(1000));
        s.root()->setProperty("sliderWidth", 200);
        QVERIFY(watch(1000));
        // The fill had places between the ends, so the test saw the motion.
        QCOMPARE_GT(moves, 10);
    }
};

QTEST_MAIN(TestSliderGrip)

#include "test_slider_grip.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The label of a BigSlider is readable at each value: on the fill, and on the
// track where the fill ends before the label.

#include "QmlScene.h"

#include <QtGui/QColor>
#include <QtGui/QImage>
#include <QtQml/QQmlExtensionPlugin>

#include <algorithm>
#include <cmath>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 400
    height: 60
    color: Theme.surface

    BigSlider {
        objectName: "slider"
        width: 400
        label: "Firefox"
    }
}
)";

qreal luminance(const QColor& color)
{
    const auto linear = [](qreal value) {
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) + 0.0722 * linear(color.blueF());
}

qreal contrast(const QColor& a, const QColor& b)
{
    const qreal first = luminance(a);
    const qreal second = luminance(b);
    return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}

} // namespace

class TestBigSlider : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void labelIsReadable_data()
    {
        QTest::addColumn<qreal>("value");
        QTest::newRow("on the track") << 0.0;
        QTest::newRow("on the fill") << 1.0;
    }

    void labelIsReadable()
    {
        QFETCH(qreal, value);

        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* slider = s.item(QStringLiteral("slider"));
        QVERIFY(slider);
        slider->setProperty("value", value);

        // The best contrast of a pixel of the label with what is behind it. The
        // fill moves to its place, so the picture settles after some frames.
        const auto best = [&s, slider] {
            const QImage image = s.window()->grabWindow();
            const qreal scale = image.devicePixelRatio();
            const auto pixel = [&image, scale](qreal x, qreal y) {
                return image.pixelColor(QPointF(x * scale, y * scale).toPoint());
            };
            const QColor behind = pixel(52, 6);
            qreal most = 1;
            for (int x = 52; x < 90; ++x) {
                for (int y = 8; y < slider->height() - 8; ++y) {
                    most = std::max(most, contrast(pixel(x, y), behind));
                }
            }
            return most;
        };
        QTRY_VERIFY2(best() >= 4.5, qPrintable(QStringLiteral("the contrast is %1").arg(best())));
    }
};

QTEST_MAIN(TestBigSlider)
#include "test_big_slider.moc"

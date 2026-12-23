// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Artwork shows its picture with each renderer, and cuts it to the full radius
// with a smooth edge. The software renderer has no effects, so the check of the
// edge runs with a GPU API only, for example OpenGL in Xvfb.

#include "QmlScene.h"

#include <QImage>
#include <QQmlProperty>
#include <QSGRendererInterface>
#include <QTemporaryDir>
#include <QtQml/QQmlExtensionPlugin>

#include <cmath>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
constexpr int Margin = 20;
constexpr int Radius = 20;

const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    property alias source: artwork.source

    width: 200
    height: 120
    color: "white"

    Artwork {
        id: artwork

        x: 20
        y: 20
        width: 160
        height: 80
        radius: 20
        asynchronous: false
    }
}
)QML";

// The part of the pixel at (x, y) from the top left corner that is inside the
// rounded corner.
qreal coverage(int x, int y)
{
    constexpr int Steps = 8;
    int inside = 0;
    for (int i = 0; i < Steps; ++i) {
        for (int j = 0; j < Steps; ++j) {
            const qreal dx = Radius - (x + (i + 0.5) / Steps);
            const qreal dy = Radius - (y + (j + 0.5) / Steps);
            inside += std::hypot(dx, dy) <= Radius ? 1 : 0;
        }
    }
    return qreal(inside) / (Steps * Steps);
}

// How much of the red picture a pixel has, on the white ground.
qreal ink(const QImage& shot, int x, int y)
{
    return 1 - shot.pixelColor(x, y).greenF();
}
} // namespace

class TestArtwork : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // This check needs no GPU API, so it also runs offscreen.
    void theMaskKeepsTheCoverageOfTheEdge()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* effect = nullptr;
        for (QQuickItem* item : QmlScene::descendants(s.window()->contentItem())) {
            if (item->property("maskThresholdMin").isValid()) {
                effect = item;
            }
        }
        QVERIFY(effect);
        QCOMPARE(effect->property("maskThresholdMin").toReal(), 0.5);
        QCOMPARE(effect->property("maskSpreadAtMin").toReal(), 1.0);
        auto* mask = effect->property("maskSource").value<QQuickItem*>();
        QVERIFY(mask);
        QVERIFY2(QQmlProperty::read(mask, QStringLiteral("layer.smooth")).toBool(), "a scaled mask has a smooth edge");
    }

    void thePictureShowsWithSmoothCornersAtTheRadius()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("red.png"));
        QImage red(320, 160, QImage::Format_RGB32);
        red.fill(Qt::red);
        QVERIFY(red.save(path));

        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("source", QUrl::fromLocalFile(path));

        // The picture fades in.
        QImage shot;
        QTRY_VERIFY((shot = s.window()->grabWindow(), !shot.isNull() && ink(shot, 100, 60) > 0.99));
        if (s.window()->rendererInterface()->graphicsApi() == QSGRendererInterface::Software) {
            QSKIP("The software renderer has no effects.");
        }
        if (shot.width() != s.window()->width()) {
            QSKIP("The check reads the pixels at a scale of 1.");
        }

        // Each pixel of the edge has the part of the picture that the corner covers.
        int count = 0;
        qreal error = 0;
        for (int y = 0; y < Radius; ++y) {
            for (int x = 0; x < Radius; ++x) {
                const qreal inside = coverage(x, y);
                if (inside > 0 && inside < 1) {
                    ++count;
                    error += std::abs(ink(shot, Margin + x, Margin + y) - inside);
                }
            }
        }
        QVERIFY(count > 0);
        qInfo("mean error of an edge pixel: %.3f", error / count);
        QVERIFY2(error / count < 0.1, "the edge of the corner is not smooth or not at the radius");
    }
};

QTEST_MAIN(TestArtwork)
#include "test_artwork.moc"

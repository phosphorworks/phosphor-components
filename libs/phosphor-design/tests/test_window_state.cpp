// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Theme.focus shows keyboard focus only. The focused window is a state, so
// WindowFrame and LayoutPreview show its edge in the accent. A LayoutPreview
// that is too small for an edge fills the window with the text role. A
// WindowThumb keeps its hover border when it has keyboard focus, and the focus
// is the ring outside it.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

#include <tuple>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 480
    height: 360

    property int focusStop: -1
    readonly property color text: Theme.text
    readonly property color focus: Theme.focus
    readonly property color accent: Theme.accent
    Binding {
        target: Theme
        property: "focusStop"
        value: focusStop
    }

    WindowFrame {
        objectName: "frame"
        width: 200
        height: 120
        focused: true
    }
    LayoutPreview {
        objectName: "preview"
        y: 130
        width: 160
        height: 100
        windows: [{ x: 0, y: 0, w: 0.6, h: 1, focused: true }, { x: 0.6, y: 0, w: 0.4, h: 1 }]
    }
    LayoutPreview {
        objectName: "small"
        x: 200
        y: 130
        width: 40
        height: 30
        windowColor: Theme.text
        windows: [{ x: 0, y: 0, w: 0.6, h: 1, focused: true }, { x: 0.3, y: 0.2, w: 0.4, h: 0.6, floating: true }]
    }
    LayoutPreview {
        objectName: "large"
        x: 260
        y: 180
        width: 160
        height: 100
        windows: [{ x: 0, y: 0, w: 0.6, h: 1 }, { x: 0.3, y: 0.2, w: 0.4, h: 0.6, floating: true }]
    }
    LayoutPreview {
        objectName: "square"
        x: 200
        y: 180
        width: 40
        height: 30
        radius: 0
        windows: [{ x: 0.3, y: 0.2, w: 0.4, h: 0.6, floating: true }]
    }
    WindowThumb {
        objectName: "thumb"
        x: 260
        y: 10
        text: "Files"
        iconName: "folder"
    }
}
)";

QQuickItem* focusedWindow(QQuickItem* preview)
{
    for (QQuickItem* child : preview->childItems()) {
        if (child->property("focused").toBool())
            return child;
    }
    return nullptr;
}

} // namespace

class TestWindowState : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theFocusedWindowTakesTheAccent()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        // At each focus stop, the window state is the accent and never the focus.
        for (int stop = -1; stop < 4; ++stop) {
            s.window()->setProperty("focusStop", stop);
            const QColor accent = s.value("accent").value<QColor>();
            // A stop where the focus is the accent would not tell them apart.
            QVERIFY2(s.value("focus").value<QColor>() != accent, qPrintable(QString::number(stop)));
            const auto frame = s.item(QStringLiteral("frame"))->property("border").value<QObject*>();
            QTRY_COMPARE(frame->property("color").value<QColor>(), accent);
            QQuickItem* window = focusedWindow(s.item(QStringLiteral("preview")));
            QVERIFY(window);
            QTRY_COMPARE(window->property("border").value<QObject*>()->property("color").value<QColor>(), accent);
            QQuickItem* small = focusedWindow(s.item(QStringLiteral("small")));
            QVERIFY(small);
            QTRY_COMPARE(small->property("color").value<QColor>(), s.value("text").value<QColor>());
        }
    }

    void theTitleBarHasTheHeightOfTheWindowChrome()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QCOMPARE(s.item(QStringLiteral("frame"))->property("titleHeight").toReal(), 36.0);
    }

    // In a small picture, a floating window has the color of the window below it.
    void aFloatingWindowStandsOutInASmallPicture()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        int floating = 0;
        for (QQuickItem* window : s.item(QStringLiteral("small"))->childItems()) {
            const QVariantMap data = window->property("modelData").toMap();
            if (data.isEmpty())
                continue;
            const bool floats = data.value(QStringLiteral("floating")).toBool();
            auto* const edge = window->findChild<QQuickItem*>(QStringLiteral("floatingEdge"));
            QVERIFY(edge);
            QCOMPARE(edge->isVisible(), floats);
            if (floats) {
                ++floating;
                // The edge is outside of the window, so a very small window still shows.
                QVERIFY(edge->width() > window->width() && edge->z() < 0);
                QVERIFY(edge->property("color").value<QColor>() != window->property("color").value<QColor>());
            }
        }
        QCOMPARE(floating, 1);
    }

    // A floating window in a small picture is only a few units large. With the corners of a tile, it looks
    // like a circle.
    void aFloatingWindowHasAlmostSquareCornersInASmallPicture()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        const auto radii = [&s](const char* const picture) {
            // Of each window: whether it floats, its radius and the radius of its edge.
            QList<std::tuple<bool, qreal, qreal>> out;
            for (QQuickItem* window : s.item(QLatin1String(picture))->childItems()) {
                const QVariantMap data = window->property("modelData").toMap();
                const auto* const edge = window->findChild<QQuickItem*>(QStringLiteral("floatingEdge"));
                if (!data.isEmpty() && edge)
                    out.append({data.value(QStringLiteral("floating")).toBool(), window->property("radius").toReal(),
                                edge->property("radius").toReal()});
            }
            return out;
        };
        using Radii = QList<std::tuple<bool, qreal, qreal>>;
        QCOMPARE(radii("small"), (Radii{{false, 2, 3}, {true, 1, 2}}));
        // A large picture gives each window the same corners.
        const Radii large = radii("large");
        QCOMPARE(large.size(), 2);
        QVERIFY(std::get<1>(large.at(0)) > 2);
        QCOMPARE(std::get<1>(large.at(1)), std::get<1>(large.at(0)));
        // A picture with square corners stays square.
        QCOMPARE(radii("square"), (Radii{{true, 0, 1}}));
    }

    void aThumbKeepsItsBorderAndShowsTheRingOutside()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* thumb = s.item(QStringLiteral("thumb"));
        QQuickItem* ring = nullptr;
        for (QQuickItem* item : thumb->findChildren<QQuickItem*>()) {
            if (QString::fromLatin1(item->metaObject()->className()).startsWith(QLatin1String("FocusRing")))
                ring = item;
        }
        QVERIFY(ring);
        QQuickItem* frame = ring->parentItem();
        QVERIFY(!ring->isVisible());
        const auto border = [frame] {
            return frame->property("border").value<QObject*>();
        };
        const auto line = border()->property("color").value<QColor>();
        const qreal width = border()->property("width").toReal();
        thumb->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(thumb->property("visualFocus").toBool());
        QVERIFY(ring->isVisible());
        QCOMPARE(ring->property("border").value<QObject*>()->property("color").value<QColor>(),
                 s.value("focus").value<QColor>());
        // The ring is outside the frame, and the frame border is not the focus.
        QVERIFY(ring->x() < 0 && ring->width() > frame->width());
        // The border has a color animation: wait past it, then compare.
        QTest::qWait(400);
        QCOMPARE(border()->property("color").value<QColor>(), line);
        QCOMPARE(border()->property("width").toReal(), width);
    }
};

QTEST_MAIN(TestWindowState)
#include "test_window_state.moc"

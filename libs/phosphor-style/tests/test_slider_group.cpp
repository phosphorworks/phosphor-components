// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The tracks of the sliders in a SettingGroup have the same two ends, for each
// length of the value text. A slider with no group keeps its own room.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Window {
    id: window

    width: 700
    height: 600

    property bool wide: true
    property bool open: false
    property bool mirrored: false
    property Item made: null
    readonly property int inSecond: second.sliders.length
    property Component slider: Style.Slider { objectName: "made"; to: 5000000; suffix: "ms" }

    LayoutMirroring.enabled: mirrored
    LayoutMirroring.childrenInherit: true

    function changeFont() { Metrics.monoFont = "Manrope"; }
    function make() { made = slider.createObject(first); }
    function move() { made.parent = second; }
    function unmake() { made.destroy(); }

    SettingGroup {
        id: second
        y: 200
        width: 640

        SettingRow {
            text: "Hidden slider"

            Style.Slider { objectName: "other"; to: 99; suffix: "px" }

            Item {
                visible: window.open

                Style.Slider { objectName: "closed"; to: 5000; suffix: "ms" }
            }
        }
    }

    SettingGroup {
        id: first
        width: 640

        SettingRow {
            text: "Edge threshold"

            Style.Slider { objectName: "short"; to: 99; value: 20; suffix: "px" }
        }

        SettingRow {
            text: "Release grace period"

            Loader {
                active: window.wide
                sourceComponent: Style.Slider { objectName: "long"; to: 5000; value: 150; suffix: "ms" }
            }
        }

        SettingRow {
            text: "Hidden value"

            Style.Slider { objectName: "bare"; to: 5000; valueVisible: false }
        }
    }

    SettingGroup {
        y: 340
        width: 640

        ExpandRow {
            text: "Zoom"
            expanded: true

            SettingRow {
                objectName: "inner"
                text: "Step"

                Style.Slider { objectName: "nested"; to: 99; suffix: "px" }
            }
        }

        SettingRow {
            objectName: "outer"
            text: "Speed"

            Style.Slider { objectName: "plain"; to: 5000; suffix: "ms" }
        }
    }

    Style.Slider { objectName: "alone"; y: 300; to: 99; value: 20; suffix: "px" }
}
)QML";

// The left and the right end of the track, in the window.
QPair<qreal, qreal> track(const QmlScene& s, const char* name)
{
    auto* background = s.item(QLatin1String(name))->property("background").value<QQuickItem*>();
    const qreal left = background->mapToScene({}).x();
    return {left, left + background->width()};
}

qreal readout(const QmlScene& s, const char* name)
{
    return s.item(QLatin1String(name))->property("rightInset").toReal();
}
} // namespace

class TestSliderGroup : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theTracksLineUp()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.settle();
        QCOMPARE(track(s, "short"), track(s, "long"));
        QVERIFY(readout(s, "short") > readout(s, "alone"));
        QCOMPARE(readout(s, "bare"), 0.0);
    }

    void aMirroredGroupLinesUp()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("mirrored", true);
        s.settle();
        QCOMPARE(track(s, "short"), track(s, "long"));
        QCOMPARE(track(s, "nested"), track(s, "plain"));
    }

    void aNewFontKeepsTheTracksInLine()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.settle();
        const qreal before = readout(s, "short");
        QVERIFY(QMetaObject::invokeMethod(s.root(), "changeFont"));
        s.settle();
        // Manrope is bundled, so the new font applies on each machine.
        QVERIFY(readout(s, "short") != before);
        QCOMPARE(track(s, "short"), track(s, "long"));
        QCOMPARE(track(s, "nested"), track(s, "plain"));
    }

    // The room does not change when a hidden slider shows, its unit included.
    void aHiddenSliderCounts()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.settle();
        const qreal before = readout(s, "other");
        QVERIFY(before > readout(s, "alone"));
        s.root()->setProperty("open", true);
        s.settle();
        QCOMPARE(readout(s, "other"), before);
        QCOMPARE(readout(s, "closed"), before);
    }

    void aSliderChangesItsGroupAndIsDestroyed()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.settle();
        const qreal first = readout(s, "short");
        const qreal second = readout(s, "other");
        QVERIFY(QMetaObject::invokeMethod(s.root(), "make"));
        QVERIFY(readout(s, "short") > first);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "move"));
        QCOMPARE(readout(s, "short"), first);
        QVERIFY(readout(s, "other") > second);
        // It still has its parent when it goes away.
        QVERIFY(QMetaObject::invokeMethod(s.root(), "unmake"));
        QTRY_COMPARE(readout(s, "other"), second);
        QCOMPARE(s.value("inSecond").toInt(), 2);
    }

    void aSliderThatGoesAwayGivesItsRoomBack()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.settle();
        s.root()->setProperty("wide", false);
        QTRY_COMPARE(readout(s, "short"), readout(s, "alone"));
        s.root()->setProperty("wide", true);
        s.settle();
        QCOMPARE(track(s, "short"), track(s, "long"));
    }
};

QTEST_MAIN(TestSliderGroup)

#include "test_slider_group.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// BarChip updates its horizontal and vertical Repeater icon delegates, toggles
// orientation, and unloads inside a Loader without logging null-parent anchor
// warnings.

#include "QmlScene.h"

#include <QStringList>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestBarChip : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void iconUpdatesOrientationToggleAndTeardownEmitNoWarnings()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 320
    height: 160

    property bool chipLoaded: true
    property var chipIcons: ["wifi", "volume", "battery"]
    property string chipLabel: "100%"
    property bool chipVertical: false

    Loader {
        anchors.centerIn: parent
        active: win.chipLoaded

        sourceComponent: BarChip {
            objectName: "chip"
            text: "Status"
            icons: win.chipIcons
            label: win.chipLabel
            vertical: win.chipVertical
        }
    }
}
)QML"));
        s.settle();
        QVERIFY(s.item(QStringLiteral("chip")));

        // Shrink, clear, and repopulate icons so Repeater detaches and destroys delegates.
        s.root()->setProperty("chipIcons", QStringList{QStringLiteral("wifi")});
        s.settle();
        QVERIFY(s.item(QStringLiteral("chip")));

        s.root()->setProperty("chipIcons", QStringList{});
        s.settle();

        s.root()->setProperty("chipIcons", QStringList{QStringLiteral("volume"), QStringLiteral("battery")});
        s.settle();

        // Toggle vertical layout and label visibility.
        s.root()->setProperty("chipVertical", true);
        s.settle();
        s.root()->setProperty("chipIcons", QStringList{QStringLiteral("wifi")});
        s.settle();
        s.root()->setProperty("chipVertical", false);
        s.root()->setProperty("chipLabel", QString());
        s.settle();

        // Unload the chip through the Loader to cover teardown.
        s.root()->setProperty("chipLoaded", false);
        QTRY_VERIFY(!s.item(QStringLiteral("chip")));
        s.settle();
    }
};

QTEST_MAIN(TestBarChip)
#include "test_bar_chip.moc"

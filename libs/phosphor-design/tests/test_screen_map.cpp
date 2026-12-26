// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ScreenMap resolves each screen key from `id` or falls back to `name` while
// rendering `name` as the label. When `autoSelect` is false, a click leaves a
// bound `current` intact.

#include "QmlScene.h"

#include <QAccessible>
#include <QList>
#include <QString>
#include <QVariantList>
#include <QtQml/QQmlExtensionPlugin>

#include <algorithm>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

QList<QQuickItem*> screenTiles(QQuickItem* map)
{
    QList<QQuickItem*> tiles = QmlScene::withProperty(map, "key");
    std::sort(tiles.begin(), tiles.end(), [](QQuickItem* a, QQuickItem* b) {
        return a->x() < b->x();
    });
    return tiles;
}

QString tileLabelText(QQuickItem* tile)
{
    auto* content = tile->property("contentItem").value<QQuickItem*>();
    if (!content) {
        return {};
    }
    for (QQuickItem* child : QmlScene::descendants(content)) {
        if (child->isVisible() && child->property("text").isValid()) {
            return child->property("text").toString();
        }
    }
    return {};
}

QString tileAccessibleName(QQuickItem* tile)
{
    auto* iface = QAccessible::queryAccessibleInterface(tile);
    return iface ? iface->text(QAccessible::Name) : QString();
}

} // namespace

class TestScreenMap : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        QAccessible::setActive(true);
    }

    void defaultNameKeyAndAutoSelect()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 600
    height: 240

    property var picks: []

    ScreenMap {
        objectName: "map"
        anchors.fill: parent
        current: "DP-1"
        screens: [
            { name: "DP-1", x: 0, y: 0, width: 2560, height: 1440 },
            { name: "DP-2", x: 2560, y: 180, width: 1920, height: 1080 }
        ]
        onPicked: name => win.picks = win.picks.concat([name])
    }
}
)QML"));

        QQuickItem* map = s.item(QStringLiteral("map"));
        QVERIFY(map);
        QCOMPARE(map->property("autoSelect").toBool(), true);
        s.settle();

        const QList<QQuickItem*> tiles = screenTiles(map);
        QCOMPARE(tiles.size(), 2);
        QCOMPARE(tiles[0]->property("key").toString(), QStringLiteral("DP-1"));
        QCOMPARE(tiles[0]->property("on").toBool(), true);
        QCOMPARE(tileLabelText(tiles[0]), QStringLiteral("DP-1"));
        QCOMPARE(tiles[1]->property("key").toString(), QStringLiteral("DP-2"));
        QCOMPARE(tiles[1]->property("on").toBool(), false);
        QCOMPARE(tileLabelText(tiles[1]), QStringLiteral("DP-2"));

        s.click(tiles[1]);
        QCOMPARE(map->property("current").toString(), QStringLiteral("DP-2"));
        QCOMPARE(s.value("picks").toList(), QVariantList{QStringLiteral("DP-2")});
        QCOMPARE(tiles[0]->property("on").toBool(), false);
        QCOMPARE(tiles[1]->property("on").toBool(), true);
    }

    void explicitIdKeySelectsByIdAndRendersName()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 960
    height: 240

    property var picks: []

    ScreenMap {
        objectName: "map"
        anchors.fill: parent
        current: "connector-a"
        screens: [
            { id: "connector-a", name: "Left Display", x: 0, y: 0, width: 2560, height: 1440 },
            { id: "connector-b", name: "Right Display", x: 2560, y: 0, width: 1920, height: 1080 },
            { id: "", name: "HDMI-1", x: 4480, y: 0, width: 1920, height: 1080 },
            { id: null, name: "HDMI-2", x: 6400, y: 0, width: 1920, height: 1080 }
        ]
        onPicked: name => win.picks = win.picks.concat([name])
    }
}
)QML"));

        QQuickItem* map = s.item(QStringLiteral("map"));
        QVERIFY(map);
        s.settle();

        const QList<QQuickItem*> tiles = screenTiles(map);
        QCOMPARE(tiles.size(), 4);

        QCOMPARE(tiles[0]->property("key").toString(), QStringLiteral("connector-a"));
        QCOMPARE(tiles[0]->property("on").toBool(), true);
        QCOMPARE(tileLabelText(tiles[0]), QStringLiteral("Left Display"));
        QCOMPARE(tileAccessibleName(tiles[0]), QStringLiteral("Left Display"));

        QCOMPARE(tiles[1]->property("key").toString(), QStringLiteral("connector-b"));
        QCOMPARE(tiles[1]->property("on").toBool(), false);
        QCOMPARE(tileLabelText(tiles[1]), QStringLiteral("Right Display"));
        QCOMPARE(tileAccessibleName(tiles[1]), QStringLiteral("Right Display"));

        QCOMPARE(tiles[2]->property("key").toString(), QStringLiteral("HDMI-1"));
        QCOMPARE(tiles[2]->property("on").toBool(), false);
        QCOMPARE(tileLabelText(tiles[2]), QStringLiteral("HDMI-1"));

        QCOMPARE(tiles[3]->property("key").toString(), QStringLiteral("HDMI-2"));
        QCOMPARE(tiles[3]->property("on").toBool(), false);
        QCOMPARE(tileLabelText(tiles[3]), QStringLiteral("HDMI-2"));

        s.click(tiles[1]);
        QCOMPARE(map->property("current").toString(), QStringLiteral("connector-b"));
        QCOMPARE(tiles[0]->property("on").toBool(), false);
        QCOMPARE(tiles[1]->property("on").toBool(), true);

        s.click(tiles[2]);
        QCOMPARE(map->property("current").toString(), QStringLiteral("HDMI-1"));
        QCOMPARE(tiles[1]->property("on").toBool(), false);
        QCOMPARE(tiles[2]->property("on").toBool(), true);

        s.click(tiles[3]);
        QCOMPARE(map->property("current").toString(), QStringLiteral("HDMI-2"));
        QCOMPARE(tiles[2]->property("on").toBool(), false);
        QCOMPARE(tiles[3]->property("on").toBool(), true);

        QCOMPARE(s.value("picks").toList(),
                 (QVariantList{QStringLiteral("connector-b"), QStringLiteral("HDMI-1"), QStringLiteral("HDMI-2")}));
    }

    void autoSelectFalseKeepsBoundCurrentWhenDeclined()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 600
    height: 240

    property string hostCurrent: "id-1"
    property bool allowSwitch: false
    property var picks: []

    ScreenMap {
        objectName: "map"
        anchors.fill: parent
        current: win.hostCurrent
        autoSelect: false
        screens: [
            { id: "id-1", name: "Primary", x: 0, y: 0, width: 2560, height: 1440 },
            { id: "id-2", name: "Secondary", x: 2560, y: 0, width: 1920, height: 1080 }
        ]
        onPicked: name => {
            win.picks = win.picks.concat([name]);
            if (win.allowSwitch)
                win.hostCurrent = name;
        }
    }
}
)QML"));

        QQuickItem* map = s.item(QStringLiteral("map"));
        QVERIFY(map);
        QCOMPARE(map->property("autoSelect").toBool(), false);
        s.settle();

        const QList<QQuickItem*> tiles = screenTiles(map);
        QCOMPARE(tiles.size(), 2);
        QCOMPARE(map->property("current").toString(), QStringLiteral("id-1"));
        QCOMPARE(tiles[0]->property("on").toBool(), true);
        QCOMPARE(tiles[1]->property("on").toBool(), false);

        // A click while the host declines emits picked and keeps current at id-1.
        s.click(tiles[1]);
        QCOMPARE(s.value("picks").toList(), QVariantList{QStringLiteral("id-2")});
        QCOMPARE(map->property("current").toString(), QStringLiteral("id-1"));
        QCOMPARE(tiles[0]->property("on").toBool(), true);
        QCOMPARE(tiles[1]->property("on").toBool(), false);
        QCOMPARE(tiles[0]->property("checked").toBool(), true);
        QCOMPARE(tiles[1]->property("checked").toBool(), false);

        // The binding on current is still intact when the host updates it later.
        s.root()->setProperty("hostCurrent", QStringLiteral("id-2"));
        QCOMPARE(map->property("current").toString(), QStringLiteral("id-2"));
        QCOMPARE(tiles[0]->property("on").toBool(), false);
        QCOMPARE(tiles[1]->property("on").toBool(), true);

        // Accepting the switch in onPicked updates current through the binding.
        s.root()->setProperty("allowSwitch", true);
        s.click(tiles[0]);
        QCOMPARE(s.value("picks").toList(), (QVariantList{QStringLiteral("id-2"), QStringLiteral("id-1")}));
        QCOMPARE(s.value("hostCurrent").toString(), QStringLiteral("id-1"));
        QCOMPARE(map->property("current").toString(), QStringLiteral("id-1"));
        QCOMPARE(tiles[0]->property("on").toBool(), true);
        QCOMPARE(tiles[1]->property("on").toBool(), false);
    }

    void numericZeroIdAndEmptyKeyGuard()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 720
    height: 240

    property var picks: []

    ScreenMap {
        objectName: "map"
        anchors.fill: parent
        current: ""
        screens: [
            { id: 0, name: "Zero Output", x: 0, y: 0, width: 1920, height: 1080 },
            { id: "", name: "", x: 1920, y: 0, width: 1920, height: 1080 },
            { id: "only-id", name: "", x: 3840, y: 0, width: 1920, height: 1080 }
        ]
        onPicked: name => win.picks = win.picks.concat([name])
    }
}
)QML"));

        QQuickItem* map = s.item(QStringLiteral("map"));
        QVERIFY(map);
        s.settle();

        const QList<QQuickItem*> tiles = screenTiles(map);
        QCOMPARE(tiles.size(), 3);

        // Numeric 0 resolves to "0" and is not treated as absent.
        QCOMPARE(tiles[0]->property("key").toString(), QStringLiteral("0"));
        QCOMPARE(tiles[0]->property("on").toBool(), false);
        QCOMPARE(tileLabelText(tiles[0]), QStringLiteral("Zero Output"));

        // An entry with empty id and name does not match an empty current.
        QCOMPARE(tiles[1]->property("key").toString(), QString());
        QCOMPARE(tiles[1]->property("on").toBool(), false);

        // When name is empty, Accessible.name falls back to key.
        QCOMPARE(tiles[2]->property("key").toString(), QStringLiteral("only-id"));
        QCOMPARE(tiles[2]->property("on").toBool(), false);
        QCOMPARE(tileAccessibleName(tiles[2]), QStringLiteral("only-id"));

        s.click(tiles[0]);
        QCOMPARE(map->property("current").toString(), QStringLiteral("0"));
        QCOMPARE(s.value("picks").toList(), QVariantList{QStringLiteral("0")});
        QCOMPARE(tiles[0]->property("on").toBool(), true);
        QCOMPARE(tiles[1]->property("on").toBool(), false);
    }

    void accessibilityStateAndKeyboardActivation()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 600
    height: 240

    property var picks: []

    ScreenMap {
        objectName: "map"
        anchors.fill: parent
        current: "id-1"
        screens: [
            { id: "id-1", name: "Left", x: 0, y: 0, width: 2560, height: 1440 },
            { id: "id-2", name: "Right", x: 2560, y: 0, width: 1920, height: 1080 }
        ]
        onPicked: name => win.picks = win.picks.concat([name])
    }
}
)QML"));

        QQuickItem* map = s.item(QStringLiteral("map"));
        QVERIFY(map);
        QVERIFY(QTest::qWaitForWindowActive(s.window()));
        s.settle();

        const QList<QQuickItem*> tiles = screenTiles(map);
        QCOMPARE(tiles.size(), 2);
        QCOMPARE(tiles[0]->property("hoverEnabled").toBool(), true);
        QCOMPARE(tiles[1]->property("hoverEnabled").toBool(), true);

        QAccessibleInterface* const first = QAccessible::queryAccessibleInterface(tiles[0]);
        QAccessibleInterface* const second = QAccessible::queryAccessibleInterface(tiles[1]);
        QVERIFY(first);
        QVERIFY(second);
        QCOMPARE(first->role(), QAccessible::RadioButton);
        QCOMPARE(second->role(), QAccessible::RadioButton);
        QCOMPARE(first->text(QAccessible::Name), QStringLiteral("Left"));
        QCOMPARE(second->text(QAccessible::Name), QStringLiteral("Right"));
        QVERIFY(first->state().checked);
        QVERIFY(!second->state().checked);

        tiles[1]->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(tiles[1]->hasActiveFocus());
        s.key(Qt::Key_Space);

        QCOMPARE(map->property("current").toString(), QStringLiteral("id-2"));
        QCOMPARE(s.value("picks").toList(), QVariantList{QStringLiteral("id-2")});
        QVERIFY(!first->state().checked);
        QVERIFY(second->state().checked);
    }
};

QTEST_MAIN(TestScreenMap)
#include "test_screen_map.moc"

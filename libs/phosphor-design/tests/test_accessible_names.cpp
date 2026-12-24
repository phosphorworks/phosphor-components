// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// What a screen reader gets from a control whose text or value changes: a Tile
// keeps its name while its text is a value, and a ListRow says its value.

#include "QmlScene.h"

#include <QAccessible>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
// The first item below `top` that a screen reader finds with a name.
QAccessibleInterface* named(QQuickItem* top)
{
    for (QQuickItem* item : QmlScene::descendants(top)) {
        auto* found = QAccessible::queryAccessibleInterface(item);
        if (found && !found->text(QAccessible::Name).isEmpty()) {
            return found;
        }
    }
    return nullptr;
}
}

class TestAccessibleNames : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        QAccessible::setActive(true);
    }

    void tileKeepsItsNameWhileItsTextIsAValue()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 320
    height: 160

    property string value: "Until 12:24"

    Tile {
        objectName: "tile"
        name: "Example"
        text: win.value
    }
}
)QML"));
        auto* tile = named(s.item(QStringLiteral("tile")));
        QVERIFY(tile);
        QCOMPARE(tile->text(QAccessible::Name), QStringLiteral("Example"));
        QCOMPARE(tile->text(QAccessible::Description), QStringLiteral("Until 12:24"));

        s.root()->setProperty("value", QStringLiteral("Example"));
        QCOMPARE(tile->text(QAccessible::Name), QStringLiteral("Example"));
        QCOMPARE(tile->text(QAccessible::Description), QString());
    }

    // The current row of a list is selected for a screen reader too.
    void theCurrentRowOfAListIsSelected()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 320
    height: 160

    ListRow {
        objectName: "row"
        text: "Example"
    }
}
)QML"));
        QQuickItem* item = s.item(QStringLiteral("row"));
        QVERIFY(item);
        const auto* row = named(item);
        QVERIFY(row);
        QVERIFY(!row->state().selected);
        item->setProperty("highlighted", true);
        QVERIFY(row->state().selected);
        item->setProperty("highlighted", false);
        item->setProperty("selected", true);
        QVERIFY(row->state().selected);
    }

    void tileWithNoNameUsesItsText()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 320
    height: 160

    Tile {
        objectName: "tile"
        text: "Home network"
    }
}
)QML"));
        auto* tile = named(s.item(QStringLiteral("tile")));
        QVERIFY(tile);
        QCOMPARE(tile->text(QAccessible::Name), QStringLiteral("Home network"));
        QCOMPARE(tile->text(QAccessible::Description), QString());
    }

    void listRowSaysItsValue()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 320
    height: 160

    ListRow {
        objectName: "row"
        text: "2 hours"
        value: "Ends 12:24"
    }
}
)QML"));
        auto* row = named(s.item(QStringLiteral("row")));
        QVERIFY(row);
        QCOMPARE(row->text(QAccessible::Name), QStringLiteral("2 hours"));
        QCOMPARE(row->text(QAccessible::Description), QStringLiteral("Ends 12:24"));
    }
};

QTEST_MAIN(TestAccessibleNames)
#include "test_accessible_names.moc"

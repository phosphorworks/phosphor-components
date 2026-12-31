// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The name of the app beside the heading of a SettingSection: it has room in a
// section that shows later, and it is not there with no source.

#include "QmlScene.h"

#include <QtGui/QAccessible>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 700
    height: 400

    property bool ready: false
    property string source: "Phosphor"
    property bool planned: false
    property var names: []

    Column {
        width: 640

        SettingSection {
            objectName: "later"
            visible: window.ready
            text: "Later"
            source: window.source
            planned: window.planned

            SettingGroup {
                objectName: "laterGroup"

                SettingRow {
                    objectName: "laterRow"
                    text: "Option"
                }

                SettingRow {
                    objectName: "partRow"
                    text: "On battery"
                    accessibleName: "Dim screens, On battery"
                    modified: true
                }

                ParamRow {
                    objectName: "lockRow"
                    text: "Width"
                    accessibleName: "Border, Width"
                }
            }
        }

        Repeater {
            model: window.names

            SettingSection {
                required property string modelData

                objectName: modelData
                width: 600
                text: modelData
                source: window.source
            }
        }
    }
}
)QML";

// The text with the name of the app, or null when the user does not see it.
QQuickItem* origin(QQuickItem* section, const QString& text)
{
    for (QQuickItem* item : QmlScene::withProperty(section, "elide")) {
        if (item->property("text").toString() == text) {
            return item;
        }
    }
    return nullptr;
}
} // namespace

class TestSettingSection : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // QmlScene fails the test on a warning, for example a binding loop.
    void showsTheAppInASectionThatShowsLater()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QVERIFY(s.root()->setProperty("ready", true));
        QVERIFY(s.root()->setProperty("names", QStringList{QStringLiteral("First"), QStringLiteral("Second")}));
        s.settle();
        for (const char* const name : {"later", "First", "Second"}) {
            QQuickItem* const section = s.item(QLatin1String(name));
            QVERIFY2(section, name);
            QQuickItem* const text = origin(section, QStringLiteral("From Phosphor"));
            QVERIFY2(text, name);
            QVERIFY2(text->width() >= text->implicitWidth(), name);
            QVERIFY2(text->width() > 0, name);
        }
    }

    // A row that is clear only with the row above it says the whole name, and shows the short one.
    void aRowSaysMoreThanItShows()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QVERIFY(s.root()->setProperty("ready", true));
        s.settle();
        const auto spoken = [](QObject* item) {
            return QAccessible::queryAccessibleInterface(item)->text(QAccessible::Name);
        };
        QQuickItem* const row = s.item(QStringLiteral("partRow"));
        QVERIFY(row);
        QCOMPARE(spoken(row), QStringLiteral("Dim screens, On battery"));
        QVERIFY(row->setProperty("text", QStringLiteral("Battery")));
        const QList<QQuickItem*> buttons = QmlScene::withProperty(row, "iconName");
        QVERIFY(!buttons.isEmpty());
        QCOMPARE(spoken(buttons.first()), QStringLiteral("Reset Dim screens, On battery"));
        QCOMPARE(buttons.first()->property("text").toString(), QStringLiteral("Reset Battery"));
        QCOMPARE(spoken(s.item(QStringLiteral("laterRow"))), QStringLiteral("Option"));

        QQuickItem* const lockRow = s.item(QStringLiteral("lockRow"));
        QVERIFY(lockRow);
        const auto lock = [lockRow] {
            for (QQuickItem* const button : QmlScene::withProperty(lockRow, "iconName")) {
                if (button->property("iconName").toString() == QLatin1String("lock")) {
                    return button;
                }
            }
            return static_cast<QQuickItem*>(nullptr);
        }();
        QVERIFY(lock);
        QCOMPARE(spoken(lock), QStringLiteral("Lock Border, Width"));
        QVERIFY(lockRow->setProperty("locked", true));
        QCOMPARE(spoken(lock), QStringLiteral("Unlock Border, Width"));
        QCOMPARE(lock->property("text").toString(), QStringLiteral("Unlock Width"));
    }

    // The name goes away with the source.
    void hasNoAppWithNoSource()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QVERIFY(s.root()->setProperty("ready", true));
        s.settle();
        QQuickItem* const section = s.item(QStringLiteral("later"));
        QVERIFY(section);
        QVERIFY(origin(section, QStringLiteral("From Phosphor")));
        QVERIFY(s.root()->setProperty("source", QString()));
        s.settle();
        QCOMPARE(origin(section, QStringLiteral("From ")), nullptr);
    }

    // A planned section shows its chip beside any source label and disables and dims its body.
    void plannedShowsChipAndDisablesContent()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QVERIFY(s.root()->setProperty("ready", true));
        s.settle();

        QQuickItem* const section = s.item(QStringLiteral("later"));
        QQuickItem* const chip = s.item(QStringLiteral("plannedChip"));
        QQuickItem* const group = s.item(QStringLiteral("laterGroup"));
        QVERIFY(section && chip && group);

        QVERIFY(!chip->isVisible());
        QVERIFY(group->isEnabled());
        QQuickItem* const body = group->parentItem();
        QVERIFY(body);
        QCOMPARE(body->opacity(), 1.0);

        QVERIFY(s.root()->setProperty("planned", true));
        s.settle();

        QVERIFY(chip->isVisible());
        QCOMPARE(chip->property("text").toString(), QStringLiteral("Planned"));
        QVERIFY(origin(section, QStringLiteral("From Phosphor")));
        QVERIFY(!group->isEnabled());
        QTRY_VERIFY(body->opacity() < 1.0);

        QVERIFY(s.root()->setProperty("planned", false));
        s.settle();

        QVERIFY(!chip->isVisible());
        QVERIFY(group->isEnabled());
        QTRY_COMPARE(body->opacity(), 1.0);
    }

    // The first row of a group has no line above it, and each other row has one, also after the rows change.
    void aLineSeparatesTheRows_data()
    {
        QTest::addColumn<QByteArray>("type");
        QTest::newRow("row") << QByteArray("SettingRow");
        QTest::newRow("row that opens") << QByteArray("ExpandRow");
        QTest::newRow("row with columns") << QByteArray("SettingColumnsRow");
    }
    void aLineSeparatesTheRows()
    {
        QFETCH(const QByteArray, type);
        QmlScene s;
        QVERIFY(
            s.load("import QtQuick\n"
                   "import Phosphor.Design\n"
                   "Window {\n"
                   "    width: 700; height: 600\n"
                   "    function moveUp() { names.move(1, 0, 1); }\n"
                   "    function add() { names.insert(0, { name: \"d\" }); }\n"
                   "    ListModel { id: names; ListElement { name: \"a\" } ListElement { name: \"b\" }"
                   " ListElement { name: \"c\" } }\n"
                   "    SettingGroup { width: 640\n"
                   "        Repeater { model: names\n"
                   "            "
                   + type
                   + " { required property string name; objectName: name; text: name; width: 600 } } }\n"
                     "}\n"));
        s.settle();
        // The names of the rows with a line. The line is the first part of a row.
        const auto lines = [&s] {
            QString names;
            for (const char* const name : {"a", "b", "c", "d"}) {
                const QQuickItem* const row = s.item(QString::fromLatin1(name));
                if (row && row->childItems().constFirst()->isVisible()) {
                    names += row->objectName();
                }
            }
            return names;
        };
        QCOMPARE(lines(), QStringLiteral("bc"));
        QVERIFY(QMetaObject::invokeMethod(s.root(), "moveUp"));
        s.settle();
        QCOMPARE(lines(), QStringLiteral("ac"));
        QVERIFY(QMetaObject::invokeMethod(s.root(), "add"));
        s.settle();
        QCOMPARE(lines(), QStringLiteral("abc"));
    }

    // A row in a wrapper is always the first item there. The wrapper tells it its place, also after a move.
    void aWrapperGivesTheLineOfItsRow_data()
    {
        aLineSeparatesTheRows_data();
        QTest::newRow("parameter") << QByteArray("ParamRow");
    }
    void aWrapperGivesTheLineOfItsRow()
    {
        QFETCH(const QByteArray, type);
        QmlScene s;
        QVERIFY(
            s.load("import QtQuick\n"
                   "import Phosphor.Design\n"
                   "Window {\n"
                   "    width: 700; height: 600\n"
                   "    function moveUp() { names.move(1, 0, 1); }\n"
                   "    ListModel { id: names; ListElement { name: \"a\" } ListElement { name: \"b\" } }\n"
                   "    SettingGroup { width: 640\n"
                   "        Repeater { model: names\n"
                   "            Column { id: wrapper; required property string name; width: 600\n"
                   "                "
                   + type
                   + " { objectName: wrapper.name; text: wrapper.name; lineAbove: wrapper.y > 0 } } } }\n"
                     "}\n"));
        s.settle();
        const auto hasLine = [&s](const char* name) {
            const QQuickItem* const row = s.item(QString::fromLatin1(name));
            return row && row->childItems().constFirst()->isVisible();
        };
        QVERIFY(!hasLine("a"));
        QVERIFY(hasLine("b"));
        QVERIFY(QMetaObject::invokeMethod(s.root(), "moveUp"));
        s.settle();
        QVERIFY(hasLine("a"));
        QVERIFY(!hasLine("b"));
    }
};

QTEST_MAIN(TestSettingSection)

#include "test_setting_section.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A key that the user holds on a control of Phosphor.Style is one click, and Return in its text field gives `accepted`
// one time. A second press gives the next one.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)

class TestHeldButtons : public QObject
{
    Q_OBJECT

private:
    static void send(QmlScene& s, QEvent::Type type, Qt::Key key, bool isRepeat)
    {
        QKeyEvent event(type, key, Qt::NoModifier, key == Qt::Key_Space ? QStringLiteral(" ") : QStringLiteral("\r"),
                        isRepeat);
        QCoreApplication::sendEvent(s.window(), &event);
    }

    // Qt sends a release and a press for each repeat.
    static void repeat(QmlScene& s, Qt::Key key)
    {
        for (int i = 0; i < 4; ++i) {
            send(s, QEvent::KeyRelease, key, true);
            send(s, QEvent::KeyPress, key, true);
        }
        send(s, QEvent::KeyRelease, key, false);
    }

private Q_SLOTS:
    void oneClick_data()
    {
        QTest::addColumn<QString>("type");
        QTest::addColumn<QString>("handler");
        QTest::addColumn<Qt::Key>("key");
        for (const char* const type :
             {"Button", "CheckBox", "ItemDelegate", "MenuItem", "RadioButton", "Switch", "TabButton", "ToolButton"}) {
            QTest::addRow("%s", type) << QString(QLatin1String(type)) << QStringLiteral("onClicked") << Qt::Key_Space;
        }
        for (const char* const type : {"Button", "ItemDelegate", "MenuItem", "TabButton", "ToolButton"}) {
            for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Enter}) {
                QTest::addRow("%s, %d", type, int(key))
                    << QString(QLatin1String(type)) << QStringLiteral("onClicked") << key;
            }
        }
        QTest::newRow("TextField") << QStringLiteral("TextField") << QStringLiteral("onAccepted") << Qt::Key_Return;
        // A closed list opens, and an open one closes.
        QTest::newRow("ComboBox") << QStringLiteral("ComboBox")
                                  << QStringLiteral("model: [\"a\", \"b\"]; popup.onVisibleChanged") << Qt::Key_Space;
    }

    void oneClick()
    {
        QFETCH(const QString, type);
        QFETCH(const QString, handler);
        QFETCH(const Qt::Key, key);
        QmlScene s;
        const QString qml = QStringLiteral(R"QML(
import QtQuick
import Phosphor.Style

Window {
    id: win

    width: 300
    height: 300

    property int count: 0

    %1 {
        objectName: "target"
        %2: win.count += 1
    }
}
)QML")
                                .arg(type, handler);
        QVERIFY(s.load(qml.toUtf8()));
        QQuickItem* const item = s.item(QStringLiteral("target"));
        QVERIFY(item);
        item->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(item->hasActiveFocus());
        repeat(s, key);
        QCOMPARE(s.value("count").toInt(), 0);
        for (const int times : {1, 2}) {
            send(s, QEvent::KeyPress, key, false);
            repeat(s, key);
            QTRY_COMPARE(s.value("count").toInt(), times);
            const QVariant down = item->property("down");
            // The list of a ComboBox that is open keeps it down.
            QVERIFY(!down.isValid() || !down.toBool() || item->inherits("QQuickComboBox"));
        }
    }

    /// Return does not change a choice. It goes on, so that a dialog around it takes it as the answer.
    void aChoicePassesReturnOn()
    {
        for (const char* const type : {"CheckBox", "RadioButton", "Switch"}) {
            QmlScene s;
            QVERIFY(s.load(QStringLiteral(R"QML(
import QtQuick
import Phosphor.Style

Window {
    width: 300
    height: 300

    property int count: 0
    property int behind: 0

    Item {
        Keys.onReturnPressed: Window.window.behind += 1

        %1 {
            objectName: "target"
            onClicked: Window.window.count += 1
        }
    }
}
)QML")
                               .arg(QLatin1String(type))
                               .toUtf8()));
            s.item(QStringLiteral("target"))->forceActiveFocus(Qt::TabFocusReason);
            send(s, QEvent::KeyPress, Qt::Key_Return, false);
            repeat(s, Qt::Key_Return);
            QCOMPARE(s.value("count").toInt(), 0);
            QCOMPARE(s.value("behind").toInt(), 1);
        }
    }
};

QTEST_MAIN(TestHeldButtons)
#include "test_held_buttons.moc"

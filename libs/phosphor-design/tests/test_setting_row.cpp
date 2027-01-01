// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A reset button hides after the reset, and the control next to it then has
// the keyboard.

#include "QmlScene.h"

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

    property bool modified: true
    property bool resets: true
    property bool controlEnabled: true
    property bool isPageShown: true

    PushButton {
        y: 300
        text: "Other page"
    }

    SettingGroup {
        visible: window.isPageShown
        width: 640

        SettingRow {
            text: "Gap"
            modified: window.modified
            onReset: window.modified = !window.resets

            PushButton {
                objectName: "control"
                enabled: window.controlEnabled
                text: "Change"
            }
        }

        SettingRow {
            text: "Border"

            PushButton {
                objectName: "next"
                text: "Change"
            }
        }
    }
}
)QML";

const QByteArray otherScene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 700
    height: 400

    property bool modified: true
    property bool isScreen: false
    property var columns: [{ id: "snap", label: "Snapping" }]

    ScreenBar {
        visible: window.isScreen
        screens: ["DP-1", "DP-2"]
        currentScreen: "DP-1"
        currentScreenModified: window.modified
        onResetScreenRequested: window.modified = false
    }

    SettingGroup {
        visible: !window.isScreen
        width: 640

        SettingColumnsRow {
            text: "Gap"
            columns: window.columns
            modifiedColumns: ({ snap: window.modified })
            columnDelegate: PushButton {
                objectName: "control_" + parent.columnId
                text: "Change"
            }
            onResetColumn: window.modified = false
        }
    }
}
)QML";
} // namespace

class TestSettingRow : public QObject
{
    Q_OBJECT

private:
    static QQuickItem* resetButton(const QmlScene& s)
    {
        for (QQuickItem* item : QmlScene::withProperty(s.window()->contentItem(), "iconName")) {
            if (item->isVisible() && item->property("iconName").toString() == QLatin1String("restart")) {
                return item;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void theControlTakesTheKeyboard_data()
    {
        QTest::addColumn<int>("key");
        QTest::newRow("Space") << int(Qt::Key_Space);
        QTest::newRow("Return") << int(Qt::Key_Return);
    }

    void theControlTakesTheKeyboard()
    {
        QFETCH(int, key);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* const reset = resetButton(s);
        QVERIFY(reset);
        reset->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(s.window(), Qt::Key(key));
        QVERIFY(!reset->isVisible());
        QQuickItem* const control = s.item(QStringLiteral("control"));
        QVERIFY(control->hasActiveFocus());
        // The ring stays with the keyboard.
        QVERIFY(control->property("visualFocus").toBool());
    }

    void aClickShowsNoFocusRing()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* const reset = resetButton(s);
        QVERIFY(reset);
        reset->forceActiveFocus(Qt::MouseFocusReason);
        s.click(reset);
        QVERIFY(!reset->isVisible());
        QVERIFY(!reset->hasActiveFocus());
        QVERIFY(!s.item(QStringLiteral("control"))->property("visualFocus").toBool());
    }

    void theKeyboardStaysWhenTheButtonStays()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("resets", false);
        QQuickItem* const reset = resetButton(s);
        QVERIFY(reset);
        reset->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(s.window(), Qt::Key_Space);
        QVERIFY(reset->isVisible());
        QVERIFY(reset->hasActiveFocus());
    }

    // A control that cannot take the keyboard: the next one gets it.
    void aDisabledControlLetsTheNextOneTakeIt()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        s.root()->setProperty("controlEnabled", false);
        QQuickItem* const reset = resetButton(s);
        QVERIFY(reset);
        reset->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(s.window(), Qt::Key_Space);
        QVERIFY(!reset->isVisible());
        QVERIFY(s.item(QStringLiteral("next"))->hasActiveFocus());
    }

    void eachResetButtonGivesTheKeyboardToItsControl_data()
    {
        QTest::addColumn<QVariantMap>("properties");
        QTest::addColumn<QString>("control");
        const auto column = [](const char* id) {
            return QVariantMap{{QStringLiteral("id"), QLatin1String(id)}, {QStringLiteral("label"), QLatin1String(id)}};
        };
        QTest::newRow("screen") << QVariantMap{{QStringLiteral("isScreen"), true}}
                                << QStringLiteral("screenPickerButton");
        QTest::newRow("one column") << QVariantMap{} << QStringLiteral("control_snap");
        QTest::newRow("two columns") << QVariantMap{{QStringLiteral("columns"),
                                                     QVariantList{column("snap"), column("tile")}}}
                                     << QStringLiteral("control_snap");
    }

    void eachResetButtonGivesTheKeyboardToItsControl()
    {
        QFETCH(QVariantMap, properties);
        QFETCH(QString, control);
        QmlScene s;
        QVERIFY(s.load(otherScene));
        for (const auto& [name, value] : properties.asKeyValueRange()) {
            QVERIFY(s.root()->setProperty(name.toUtf8().constData(), value));
        }
        s.settle();
        QQuickItem* const reset = resetButton(s);
        QVERIFY(reset);
        reset->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(s.window(), Qt::Key_Space);
        QVERIFY(!reset->isVisible());
        QVERIFY(s.item(control)->hasActiveFocus());
    }

    void theNameKeepsItsWidthWithAResetPlace_data()
    {
        QTest::addColumn<bool>("reserves");
        QTest::addColumn<double>("textScale");
        QTest::newRow("default") << false << 1.0;
        QTest::newRow("reserved") << true << 1.0;
        QTest::newRow("reserved, large text") << true << 1.5;
    }

    // Without the property, the button takes its width from the name when it shows.
    void theNameKeepsItsWidthWithAResetPlace()
    {
        QFETCH(bool, reserves);
        QFETCH(double, textScale);
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 500
    height: 300

    property bool modified: false
    property bool reserves: false
    property real textScale: 1

    onTextScaleChanged: Metrics.textScale = textScale

    SettingGroup {
        width: 412

        ParamRow {
            objectName: "row"
            text: "A name that is too long for its row"
            modified: window.modified
            reservesReset: window.reserves

            Item {
                width: 180
                height: 20
            }
        }
    }
}
)QML"));
        s.root()->setProperty("textScale", textScale);
        s.root()->setProperty("reserves", reserves);
        s.settle();
        QQuickItem* const row = s.item(QStringLiteral("row"));
        QQuickItem* label = nullptr;
        for (QQuickItem* item : QmlScene::withProperty(row, "elide")) {
            if (item->property("text") == row->property("text")) {
                label = item;
            }
        }
        QVERIFY(label);
        QVERIFY(!resetButton(s));
        const qreal width = label->width();
        const qreal implicitWidth = row->implicitWidth();
        const auto endOfName = [&] {
            return label->mapToItem(row, QPointF(label->width(), 0)).x();
        };

        s.root()->setProperty("modified", true);
        s.settle();
        QQuickItem* const reset = resetButton(s);
        QVERIFY(reset);
        QVERIFY(endOfName() <= reset->mapToItem(row, QPointF()).x());
        QCOMPARE(row->implicitWidth(), implicitWidth);
        if (reserves) {
            QCOMPARE(label->width(), width);
        } else {
            QVERIFY(label->width() < width);
        }
    }

    void theRowTellsThatItsNameIsCut_data()
    {
        QTest::addColumn<double>("room");
        QTest::addColumn<bool>("isCut");
        QTest::addColumn<bool>("isCutByTheButton");
        QTest::newRow("much room") << 200.0 << false << false;
        QTest::newRow("room without the reset button") << 2.0 << false << true;
        QTest::newRow("narrow") << -4.0 << true << true;
    }

    void theRowTellsThatItsNameIsCut()
    {
        QFETCH(double, room);
        QFETCH(bool, isCut);
        QFETCH(bool, isCutByTheButton);
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 800
    height: 300

    property bool modified: false
    property real room: 0

    SettingRow {
        objectName: "row"
        width: implicitWidth + window.room
        text: "The name of a row"
        modified: window.modified

        Item {
            width: 180
            height: 20
        }
    }
}
)QML"));
        s.root()->setProperty("room", room);
        s.settle();
        QQuickItem* const row = s.item(QStringLiteral("row"));
        QCOMPARE(row->property("textCut").toBool(), isCut);
        s.root()->setProperty("modified", true);
        s.settle();
        QCOMPARE(row->property("textCut").toBool(), isCutByTheButton);
        s.root()->setProperty("modified", false);
        s.settle();
        QCOMPARE(row->property("textCut").toBool(), isCut);
    }

    // A change from another place moves no focus.
    void aResetElsewhereLeavesTheKeyboard()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* const next = s.item(QStringLiteral("next"));
        next->forceActiveFocus(Qt::TabFocusReason);
        s.root()->setProperty("modified", false);
        QVERIFY(next->hasActiveFocus());
    }

    // A hidden page can have the item with the keyboard. The other page does not get it.
    void aResetOnAHiddenPageMovesNoFocus()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* const reset = resetButton(s);
        QVERIFY(reset);
        reset->forceActiveFocus(Qt::TabFocusReason);
        s.root()->setProperty("isPageShown", false);
        QQuickItem* const before = s.window()->activeFocusItem();
        s.root()->setProperty("modified", false);
        QCOMPARE(s.window()->activeFocusItem(), before);
    }
};

QTEST_MAIN(TestSettingRow)
#include "test_setting_row.moc"

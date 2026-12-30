// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ScreenBar lists "All screens" plus each screen (or only screens when
// onlyScreen is true), emits screenPicked when an option is chosen, and shows
// the per-screen reset button only when a specific screen is selected and
// currentScreenModified is true.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QByteArray kScene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 320

    property var screens: [
        { id: "DP-1", label: "DP-1 (Primary)" },
        { id: "HDMI-A-1", label: "HDMI-A-1" }
    ]
    property string currentScreen: ""
    property bool onlyScreen: false
    property bool currentScreenModified: false
    property var pickedScreens: []
    property var resetScreens: []

    ScreenBar {
        id: bar

        objectName: "bar"
        x: 20
        y: 20
        screens: win.screens
        currentScreen: win.currentScreen
        onlyScreen: win.onlyScreen
        currentScreenModified: win.currentScreenModified
        onScreenPicked: screenId => {
            win.pickedScreens = win.pickedScreens.concat([screenId]);
            win.currentScreen = screenId;
        }
        onResetScreenRequested: screenId => {
            win.resetScreens = win.resetScreens.concat([screenId]);
        }
    }
}
)QML";

QString buttonText(QQuickItem* button)
{
    for (QQuickItem* item : QmlScene::descendants(button)) {
        if (item->inherits("QQuickText")) {
            return item->property("text").toString();
        }
    }
    return {};
}

} // namespace

class TestScreenBar : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void allScreensAndPick()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("screenPickerButton"));
        QVERIFY(picker);
        QCOMPARE(buttonText(picker), QStringLiteral("All screens"));

        s.click(picker);
        QTRY_COMPARE(s.openPopups().size(), 1);
        QObject* popup = s.openPopups().first();
        const auto rows = QmlScene::rows(popup);
        QCOMPARE(rows.size(), 3);
        QCOMPARE(rows[0]->property("text").toString(), QStringLiteral("All screens"));
        QCOMPARE(rows[1]->property("text").toString(), QStringLiteral("DP-1 (Primary)"));
        QCOMPARE(rows[2]->property("text").toString(), QStringLiteral("HDMI-A-1"));
        QCOMPARE(QQmlProperty::read(rows[0], QStringLiteral("Accessible.checked"), qmlContext(rows[0])).toBool(), true);

        s.click(rows[1]);
        QTRY_COMPARE(s.value("pickedScreens").toList(), QVariantList{QStringLiteral("DP-1")});
        QTRY_VERIFY(s.openPopups().isEmpty());
        QCOMPARE(buttonText(picker), QStringLiteral("DP-1 (Primary)"));

        // Re-open and pick "All screens".
        s.click(picker);
        QTRY_COMPARE(s.openPopups().size(), 1);
        const auto rowsAgain = QmlScene::rows(s.openPopups().first());
        QCOMPARE(
            QQmlProperty::read(rowsAgain[1], QStringLiteral("Accessible.checked"), qmlContext(rowsAgain[1])).toBool(),
            true);
        s.click(rowsAgain[0]);
        QTRY_COMPARE(s.value("pickedScreens").toList(), (QVariantList{QStringLiteral("DP-1"), QStringLiteral("")}));
        QCOMPARE(buttonText(picker), QStringLiteral("All screens"));
    }

    void onlyScreenOmitsAllScreens()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVERIFY(s.root()->setProperty("onlyScreen", true));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("screenPickerButton"));
        QVERIFY(picker);
        QCOMPARE(buttonText(picker), QStringLiteral("DP-1 (Primary)"));

        s.click(picker);
        QTRY_COMPARE(s.openPopups().size(), 1);
        const auto rows = QmlScene::rows(s.openPopups().first());
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows[0]->property("text").toString(), QStringLiteral("DP-1 (Primary)"));
        QCOMPARE(rows[1]->property("text").toString(), QStringLiteral("HDMI-A-1"));

        s.click(rows[1]);
        QTRY_COMPARE(s.value("pickedScreens").toList(), QVariantList{QStringLiteral("HDMI-A-1")});
    }

    void resetButtonVisibilityAndSignal()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        QQuickItem* resetButton = s.item(QStringLiteral("resetScreenButton"));
        QVERIFY(resetButton);

        // Hidden on "All screens" even if currentScreenModified is true.
        QVERIFY(!resetButton->isVisible());
        QVERIFY(s.root()->setProperty("currentScreenModified", true));
        s.settle();
        QVERIFY(!resetButton->isVisible());

        // Hidden on a specific screen when currentScreenModified is false.
        QVERIFY(s.root()->setProperty("currentScreen", QStringLiteral("DP-1")));
        QVERIFY(s.root()->setProperty("currentScreenModified", false));
        s.settle();
        QVERIFY(!resetButton->isVisible());

        // Visible on a specific screen when currentScreenModified is true, and emits resetScreenRequested.
        QVERIFY(s.root()->setProperty("currentScreenModified", true));
        s.settle();
        QVERIFY(resetButton->isVisible());

        s.click(resetButton);
        QCOMPARE(s.value("resetScreens").toList(), QVariantList{QStringLiteral("DP-1")});
    }

    void emptyOnlyScreenDisablesPickerAndKeyboardOpens()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        QQuickItem* picker = s.item(QStringLiteral("screenPickerButton"));
        QVERIFY(picker && picker->isEnabled());

        // Keyboard Down opens the popup.
        picker->forceActiveFocus(Qt::TabFocusReason);
        s.key(Qt::Key_Down);
        QTRY_COMPARE(s.openPopups().size(), 1);
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(s.openPopups().isEmpty());

        // Empty screens with onlyScreen disables picker and shows "No screens".
        QVERIFY(s.root()->setProperty("onlyScreen", true));
        QVERIFY(s.root()->setProperty("screens", QVariantList{}));
        s.settle();
        QVERIFY(!picker->isEnabled());
        QCOMPARE(buttonText(picker), QStringLiteral("No screens"));
    }
};

QTEST_MAIN(TestScreenBar)
#include "test_screen_bar.moc"

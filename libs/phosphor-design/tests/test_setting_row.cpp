// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A reset button hides after the reset, and the control next to it then has
// the keyboard.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

#include <cmath>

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

    void aWideControlGoesBelowTheName_data()
    {
        QTest::addColumn<bool>("modified");
        QTest::addColumn<double>("textScale");
        QTest::newRow("default") << false << 1.0;
        QTest::newRow("modified") << true << 1.0;
        QTest::newRow("large text") << false << 1.15;
        QTest::newRow("modified, large text") << true << 1.15;
    }

    void aWideControlGoesBelowTheName()
    {
        QFETCH(bool, modified);
        QFETCH(double, textScale);
        QmlScene s;
        QTest::failOnWarning(QRegularExpression(QStringLiteral("[Bb]inding loop")));
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 900
    height: 500

    property bool modified: false
    property real rowWidth: 800
    property real textScale: 1
    property int forms: 0
    readonly property var options: [{ value: 1, text: "Always" }, { value: 2, text: "When covered" },
                                    { value: 3, text: "Revealed part only" }]

    onTextScaleChanged: Metrics.textScale = textScale

    Column {
        width: window.rowWidth

        SettingRow {
            objectName: "wraps"
            text: "Focus animation"
            modified: window.modified
            reservesReset: window.modified
            wrapsControl: true
            onControlBelowChanged: ++window.forms

            Segmented {
                objectName: "wrapped"
                options: window.options
                value: 1
            }
        }

        SettingRow {
            objectName: "plain"
            text: "Focus animation"
            modified: window.modified
            reservesReset: window.modified

            Segmented {
                objectName: "beside"
                options: window.options
                value: 1
            }
        }
    }
}
)QML"));
        s.root()->setProperty("textScale", textScale);
        s.root()->setProperty("modified", modified);
        s.settle();
        QQuickItem* const row = s.item(QStringLiteral("wraps"));
        QQuickItem* const control = s.item(QStringLiteral("wrapped"));
        QQuickItem* const plain = s.item(QStringLiteral("plain"));
        QQuickItem* const beside = s.item(QStringLiteral("beside"));
        const auto part = [](QQuickItem* of, const char* property, const QString& value) -> QQuickItem* {
            for (QQuickItem* item : QmlScene::descendants(of)) {
                if (item->property(property).toString() == value) {
                    return item;
                }
            }
            return nullptr;
        };
        const auto place = [](QQuickItem* item, QQuickItem* in) {
            return item->mapRectToItem(in, QRectF(0, 0, item->width(), item->height()));
        };
        QQuickItem* const name = part(row, "text", QStringLiteral("Focus animation"));
        QQuickItem* const plainName = part(plain, "text", QStringLiteral("Focus animation"));
        QQuickItem* const reset = part(row, "iconName", QStringLiteral("restart"));
        QVERIFY(name && plainName && reset);
        QCOMPARE(reset->isVisible(), modified);

        // With room for both, the row is the same as one without the option.
        const auto isLikeThePlainRow = [&] {
            return row->height() == plain->height() && place(control, row) == place(beside, plain)
                && place(name, row) == place(plainName, plain);
        };
        QVERIFY(!row->property("controlBelow").toBool());
        QVERIFY(isLikeThePlainRow());

        const qreal plainHeight = plain->height();
        const qreal needs = name->implicitWidth() + (modified ? 16 + reset->width() : 16) + control->width();
        s.root()->setProperty("rowWidth", needs);
        s.settle();
        QVERIFY(!row->property("controlBelow").toBool());
        QVERIFY(!row->property("textCut").toBool());
        QVERIFY(isLikeThePlainRow());
        QCOMPARE(s.root()->property("forms").toInt(), 0);

        // One pixel less: the form changes once, and it stays.
        s.root()->setProperty("rowWidth", needs - 1);
        s.settle();
        QVERIFY(row->property("controlBelow").toBool());
        QCOMPARE(s.root()->property("forms").toInt(), 1);
        QVERIFY(!row->property("textCut").toBool());
        const QRectF nameRect = place(name, row);
        const QRectF controlRect = place(control, row);
        QCOMPARE(nameRect.left(), 0.0);
        QCOMPARE(controlRect.left(), 0.0);
        QCOMPARE(controlRect.size(), place(beside, plain).size());
        QVERIFY(nameRect.top() >= 8.0 && nameRect.bottom() + 8.0 <= controlRect.top());
        QCOMPARE(row->height() - controlRect.bottom(), 12.0);
        if (modified) {
            const QRectF resetRect = place(reset, row);
            QCOMPARE(resetRect.right(), row->width());
            QVERIFY(qAbs(resetRect.center().y() - nameRect.center().y()) <= 1.0);
            QVERIFY(resetRect.bottom() <= controlRect.top());
        }
        // The row without the option keeps its control beside the name.
        QVERIFY(!plain->property("controlBelow").toBool());
        QCOMPARE(place(beside, plain).right(), plain->width());
        QCOMPARE(plain->height(), plainHeight);

        s.root()->setProperty("rowWidth", needs);
        s.settle();
        QVERIFY(!row->property("controlBelow").toBool());
        QCOMPARE(s.root()->property("forms").toInt(), 2);
        QVERIFY(isLikeThePlainRow());

        // A longer name changes the form too.
        row->setProperty("text", QStringLiteral("Animation of the focus"));
        s.settle();
        QVERIFY(row->property("controlBelow").toBool());
    }

    // The value, the control and the width of the row change while the row stands.
    void theFormFollowsTheContent()
    {
        QmlScene s;
        QVERIFY(s.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: window

    width: 900
    height: 600

    property bool modified: false
    property bool reserves: true
    property real rowWidth: 800
    property real boxWidth: 200
    property real boxHeight: 31

    Column {
        width: window.rowWidth

        SettingRow {
            objectName: "row"
            text: "Focus animation"
            modified: window.modified
            reservesReset: window.reserves
            wrapsControl: true

            Item {
                objectName: "box"
                width: window.boxWidth
                height: window.boxHeight
            }
        }

        ParamRow {
            objectName: "param"
            text: "Focus animation"
            wrapsControl: true

            Item {
                objectName: "paramBox"
                width: window.boxWidth
                height: window.boxHeight
            }
        }
    }
}
)QML"));
        s.settle();
        QQuickItem* const row = s.item(QStringLiteral("row"));
        QQuickItem* const box = s.item(QStringLiteral("box"));
        QQuickItem* const param = s.item(QStringLiteral("param"));
        QQuickItem* const paramBox = s.item(QStringLiteral("paramBox"));
        QVERIFY(row && box && param && paramBox);
        const auto find = [row](const char* property, const QString& value) -> QQuickItem* {
            for (QQuickItem* item : QmlScene::descendants(row)) {
                if (item->property(property).toString() == value) {
                    return item;
                }
            }
            return nullptr;
        };
        QQuickItem* const name = find("text", QStringLiteral("Focus animation"));
        QQuickItem* const reset = find("iconName", QStringLiteral("restart"));
        QVERIFY(name && reset);
        const auto set = [&s](const char* property, const QVariant& value) {
            s.root()->setProperty(property, value);
            s.settle();
        };
        const auto below = [row] {
            return row->property("controlBelow").toBool();
        };
        const auto top = [row](QQuickItem* item) {
            return item->mapToItem(row, QPointF(0, 0)).y();
        };
        const qreal plain = name->implicitWidth() + 16 + box->width();
        const qreal withReset = name->implicitWidth() + 16 + reset->width() + box->width();

        // With the place of the button reserved, a change of the value moves nothing, on both sides of the limit.
        for (const qreal width : {withReset, withReset - 1}) {
            set("rowWidth", width);
            QCOMPARE(below(), width < withReset);
            const QPointF boxPlace = box->mapToItem(row, QPointF(0, 0));
            const QRectF nameRect(name->position(), name->size());
            const qreal height = row->height();
            set("modified", true);
            QCOMPARE(below(), width < withReset);
            QCOMPARE(box->mapToItem(row, QPointF(0, 0)), boxPlace);
            QCOMPARE(QRectF(name->position(), name->size()), nameRect);
            QCOMPARE(row->height(), height);
            set("modified", false);
        }

        // Without it, the button counts only while it shows.
        set("reserves", false);
        set("rowWidth", plain);
        QVERIFY(!below());
        set("modified", true);
        QVERIFY(below());
        set("modified", false);
        QVERIFY(!below());

        // A wider control goes below the name, and it comes back.
        set("boxWidth", 201);
        QVERIFY(below());
        QCOMPARE(box->mapToItem(row, QPointF(0, 0)).x(), 0.0);
        set("boxWidth", 200);
        QVERIFY(!below());
        QCOMPARE(box->mapToItem(row, QPointF(box->width(), 0)).x(), row->width());

        // Each part stands on a whole pixel, also with a control of an odd height.
        set("modified", true);
        QVERIFY(below());
        const qreal nameTop = top(name);
        for (const int height : {31, 30}) {
            set("boxHeight", height);
            QCOMPARE(top(name), nameTop);
            for (QQuickItem* item : {name, reset, box}) {
                QCOMPARE(top(item), std::round(top(item)));
            }
            QCOMPARE(row->height() - top(box) - box->height(), 12.0);
        }

        // A name with too little room is cut before the button.
        set("rowWidth", reset->width() + 8 + name->implicitWidth() / 2);
        QVERIFY(below());
        QVERIFY(row->property("textCut").toBool());
        QCOMPARE(name->x() + name->width() + 8, reset->x());
        QCOMPARE(reset->x() + reset->width(), row->width());

        // A ParamRow has the option too.
        set("rowWidth", 800);
        QVERIFY(!param->property("controlBelow").toBool());
        set("rowWidth", 260);
        QVERIFY(param->property("controlBelow").toBool());
        QCOMPARE(paramBox->mapToItem(param, QPointF(0, 0)).x(), 0.0);
        QCOMPARE(param->height() - paramBox->mapToItem(param, QPointF(0, paramBox->height())).y(), 12.0);
    }
};

QTEST_MAIN(TestSettingRow)
#include "test_setting_row.moc"

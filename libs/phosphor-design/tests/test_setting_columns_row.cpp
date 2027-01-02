// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// SettingColumnsRow collapses cleanly for 1 column, shows horizontal columns
// for 2-3 columns, degrades to stacked ExpandRow items when crowded (4+
// columns or narrow width), and emits resetColumn and shortcutPicked signals.

#include "QmlScene.h"

#include <QtCore/QPointer>
#include <QtGui/QAccessible>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QByteArray kScene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 700
    height: 500

    property real rowWidth: 600
    property var columns: [
        { id: "snap", label: "Snapping", modified: false, value: "A" },
        { id: "tile", label: "Tiling", modified: true, value: "B" }
    ]
    property bool showShortcut: false
    property string shortcut: "Meta+G"
    property var resetIds: []
    property var pickedShortcuts: []

    SettingGroup {
        x: 20
        y: 20
        width: win.rowWidth

        SettingColumnsRow {
            id: row

            objectName: "columnsRow"
            text: "Gap"
            columns: win.columns
            showShortcut: win.showShortcut
            shortcut: win.shortcut
            columnDelegate: PushButton {
                objectName: "delegate_" + parent.columnId
                text: parent.columnData ? parent.columnData.value : ""
            }
            onResetColumn: columnId => {
                win.resetIds = win.resetIds.concat([columnId]);
            }
            onShortcutPicked: sequence => {
                win.pickedShortcuts = win.pickedShortcuts.concat([sequence]);
            }
        }
    }
}
)QML";

} // namespace

class TestSettingColumnsRow : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void singleColumnCollapsesAndResets()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        const QVariantList oneCol = {
            QVariantMap{
                {QStringLiteral("id"), QStringLiteral("tile")},
                {QStringLiteral("label"), QStringLiteral("Tiling")},
                {QStringLiteral("modified"), true},
                {QStringLiteral("value"), QStringLiteral("On")},
            },
        };
        QVERIFY(s.root()->setProperty("columns", oneCol));
        s.settle();

        QVERIFY(s.item(QStringLiteral("singleMode")));
        QCOMPARE(s.item(QStringLiteral("columnsMode")), nullptr);
        QCOMPARE(s.item(QStringLiteral("stackedMode")), nullptr);
        QVERIFY(s.item(QStringLiteral("delegate_tile")));

        QQuickItem* reset = s.item(QStringLiteral("resetButton_tile"));
        QVERIFY(reset && reset->isVisible());
        s.click(reset);
        QCOMPARE(s.value("resetIds").toList(), QVariantList{QStringLiteral("tile")});
    }

    void twoAndThreeColumnsHorizontalAndPerColumnReset()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        QVERIFY(s.item(QStringLiteral("columnsMode")));
        QCOMPARE(s.item(QStringLiteral("singleMode")), nullptr);
        QCOMPARE(s.item(QStringLiteral("stackedMode")), nullptr);

        QQuickItem* snapCell = s.item(QStringLiteral("columnCell_snap"));
        QQuickItem* tileCell = s.item(QStringLiteral("columnCell_tile"));
        QVERIFY(snapCell && tileCell);
        // Horizontal layout: side by side at the same y coordinate.
        QCOMPARE(snapCell->y(), tileCell->y());
        QVERIFY(tileCell->x() > snapCell->x());

        QQuickItem* snapReset = s.item(QStringLiteral("resetButton_snap"));
        QQuickItem* tileReset = s.item(QStringLiteral("resetButton_tile"));
        QVERIFY(snapReset && !snapReset->isVisible());
        QVERIFY(tileReset && tileReset->isVisible());

        s.click(tileReset);
        QCOMPARE(s.value("resetIds").toList(), QVariantList{QStringLiteral("tile")});

        // Three columns also fit horizontally at 600px width.
        const QVariantList threeCols = {
            QVariantMap{{QStringLiteral("id"), QStringLiteral("snap")},
                        {QStringLiteral("label"), QStringLiteral("Snapping")},
                        {QStringLiteral("modified"), false},
                        {QStringLiteral("value"), QStringLiteral("A")}},
            QVariantMap{{QStringLiteral("id"), QStringLiteral("tile")},
                        {QStringLiteral("label"), QStringLiteral("Tiling")},
                        {QStringLiteral("modified"), false},
                        {QStringLiteral("value"), QStringLiteral("B")}},
            QVariantMap{{QStringLiteral("id"), QStringLiteral("scroll")},
                        {QStringLiteral("label"), QStringLiteral("Scrolling")},
                        {QStringLiteral("modified"), true},
                        {QStringLiteral("value"), QStringLiteral("C")}},
        };
        QVERIFY(s.root()->setProperty("columns", threeCols));
        s.settle();
        QVERIFY(s.item(QStringLiteral("columnsMode")));
        QVERIFY(s.item(QStringLiteral("columnCell_scroll")));
    }

    // A reset button comes and goes with a change of the user. The row and its controls keep their places.
    void aResetButtonMovesNothing_data()
    {
        QTest::addColumn<bool>("wide");
        QTest::newRow("beside the title") << false;
        QTest::newRow("below the title") << true;
    }

    void aResetButtonMovesNothing()
    {
        QFETCH(bool, wide);

        QmlScene s;
        QVERIFY(s.load(kScene));
        QVERIFY(s.item(QStringLiteral("columnsRow"))->setProperty("wide", wide));
        const auto columns = [](bool modified) {
            QVariantList out;
            for (const char* id : {"snap", "tile"}) {
                out << QVariantMap{{QStringLiteral("id"), QLatin1String(id)},
                                   {QStringLiteral("label"), QLatin1String(id)},
                                   {QStringLiteral("modified"), modified && qstrcmp(id, "tile") == 0},
                                   {QStringLiteral("value"), QStringLiteral("A")}};
            }
            return out;
        };
        const auto top = [&s](const char* name) {
            return s.item(QLatin1String(name))->mapToScene(QPointF()).y();
        };
        QVERIFY(s.root()->setProperty("columns", columns(false)));
        s.settle();
        const qreal height = s.item(QStringLiteral("columnsRow"))->height();
        const qreal place = top("delegate_tile");

        QVERIFY(s.root()->setProperty("columns", columns(true)));
        s.settle();
        QQuickItem* reset = s.item(QStringLiteral("resetButton_tile"));
        QVERIFY(reset->isVisible());
        QCOMPARE(s.item(QStringLiteral("columnsRow"))->height(), height);
        QCOMPARE(top("delegate_tile"), place);
        QCOMPARE(top("delegate_snap"), place);

        // The button does not take the press of the control, and the control does not cover its ring.
        QCOMPARE_LE(top("resetButton_tile") + reset->height(), place + 0.01);
        QCOMPARE(reset->parentItem()->z(), 0.0);
        reset->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(reset->property("visualFocus").toBool());
        QCOMPARE(reset->parentItem()->z(), 1.0);
    }

    void fourColumnsAndNarrowWidthDegradeToStacked()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));

        const QVariantList fourCols = {
            QVariantMap{{QStringLiteral("id"), QStringLiteral("a")},
                        {QStringLiteral("label"), QStringLiteral("Mode A")},
                        {QStringLiteral("modified"), false},
                        {QStringLiteral("value"), QStringLiteral("1")}},
            QVariantMap{{QStringLiteral("id"), QStringLiteral("b")},
                        {QStringLiteral("label"), QStringLiteral("Mode B")},
                        {QStringLiteral("modified"), true},
                        {QStringLiteral("value"), QStringLiteral("2")}},
            QVariantMap{{QStringLiteral("id"), QStringLiteral("c")},
                        {QStringLiteral("label"), QStringLiteral("Mode C")},
                        {QStringLiteral("modified"), false},
                        {QStringLiteral("value"), QStringLiteral("3")}},
            QVariantMap{{QStringLiteral("id"), QStringLiteral("d")},
                        {QStringLiteral("label"), QStringLiteral("Mode D")},
                        {QStringLiteral("modified"), false},
                        {QStringLiteral("value"), QStringLiteral("4")}},
        };
        QVERIFY(s.root()->setProperty("columns", fourCols));
        s.settle();

        QQuickItem* stacked = s.item(QStringLiteral("stackedMode"));
        QVERIFY(stacked);
        QCOMPARE(s.item(QStringLiteral("columnsMode")), nullptr);

        QQuickItem* rowB = s.item(QStringLiteral("stackedRow_b"));
        QVERIFY(rowB);
        // Find the reset IconButton inside rowB.
        QQuickItem* resetB = nullptr;
        for (QQuickItem* child : QmlScene::descendants(rowB)) {
            if (child->isVisible() && child->property("iconName").toString() == QLatin1String("restart")) {
                resetB = child;
                break;
            }
        }
        QVERIFY(resetB);
        // It says the setting too, as the button of the wide layout does.
        QCOMPARE(QAccessible::queryAccessibleInterface(resetB)->text(QAccessible::Name),
                 QStringLiteral("Reset Gap, Mode B"));
        s.click(resetB);
        QCOMPARE(s.value("resetIds").toList(), QVariantList{QStringLiteral("b")});

        // Two columns in a narrow width also degrade to stacked mode.
        const QVariantList twoCols = {fourCols[0], fourCols[1]};
        QVERIFY(s.root()->setProperty("columns", twoCols));
        QVERIFY(s.root()->setProperty("rowWidth", 260));
        s.settle();
        QVERIFY(s.item(QStringLiteral("stackedMode")));
    }

    void shortcutCaptureEmitsShortcutPicked()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVERIFY(s.root()->setProperty("showShortcut", true));
        s.settle();

        QQuickItem* field = s.item(QStringLiteral("rowShortcutField"));
        QVERIFY(field && field->isVisible());
        s.click(field);
        QTRY_VERIFY(field->property("capturing").toBool());
        s.key(Qt::Key_K, Qt::ControlModifier);
        QTRY_COMPARE(s.value("pickedShortcuts").toList(), QVariantList{QStringLiteral("Ctrl+K")});
        // Rejected edit reverts to root.shortcut and remains bound to external updates.
        QCOMPARE(field->property("sequence").toString(), QStringLiteral("Meta+G"));
        QVERIFY(s.root()->setProperty("shortcut", QStringLiteral("Meta+H")));
        QTRY_COMPARE(field->property("sequence").toString(), QStringLiteral("Meta+H"));
    }

    void stackedExpandedTwoWaySync()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVERIFY(s.root()->setProperty("rowWidth", 260));
        s.settle();

        QQuickItem* row = s.item(QStringLiteral("columnsRow"));
        QQuickItem* stacked = s.item(QStringLiteral("stackedMode"));
        QVERIFY(row && stacked);
        QCOMPARE(row->property("expanded").toBool(), true);
        QCOMPARE(stacked->property("expanded").toBool(), true);

        // User click collapses ExpandRow and syncs back to SettingColumnsRow.expanded.
        QTest::mouseClick(s.window(), Qt::LeftButton, Qt::NoModifier, stacked->mapToScene(QPointF(24, 20)).toPoint());
        QTRY_COMPARE(stacked->property("expanded").toBool(), false);
        QCOMPARE(row->property("expanded").toBool(), false);

        // Programmatic update re-expands ExpandRow without losing binding.
        QVERIFY(row->setProperty("expanded", true));
        QTRY_COMPARE(stacked->property("expanded").toBool(), true);
    }

    // A controller gives a new list for each change of a value.
    void aNewListKeepsTheFocus_data()
    {
        QTest::addColumn<qreal>("width");
        QTest::addColumn<QString>("mode");
        QTest::addColumn<QString>("marker");
        QTest::newRow("columns") << 600.0 << QStringLiteral("columnsMode") << QStringLiteral("resetButton_snap");
        QTest::newRow("stacked") << 200.0 << QStringLiteral("stackedMode") << QStringLiteral("stackedRow_snap");
    }

    void aNewListKeepsTheFocus()
    {
        QFETCH(const qreal, width);
        QFETCH(const QString, mode);
        QFETCH(const QString, marker);
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVERIFY(s.root()->setProperty("rowWidth", width));
        s.settle();
        QVERIFY(s.item(mode));
        const QPointer<QQuickItem> control = s.item(QStringLiteral("delegate_snap"));
        QVERIFY(control);
        control->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(control->hasActiveFocus());

        QVariantList columns = s.value("columns").toList();
        QVariantMap first = columns[0].toMap();
        first[QStringLiteral("value")] = QStringLiteral("C");
        first[QStringLiteral("modified")] = true;
        columns[0] = first;
        QVERIFY(s.root()->setProperty("columns", columns));
        s.settle();
        QVERIFY(control);
        QCOMPARE(s.item(QStringLiteral("delegate_snap")), control.data());
        QVERIFY(control->hasActiveFocus());
        QCOMPARE(control->property("text").toString(), QStringLiteral("C"));
        QQuickItem* const changed = s.item(marker);
        QVERIFY(changed && changed->property("modified").toBool());

        // A list with other columns makes its columns again.
        columns.swapItemsAt(0, 1);
        QVERIFY(s.root()->setProperty("columns", columns));
        s.settle();
        QCOMPARE(s.item(QStringLiteral("delegate_snap"))->property("text").toString(), QStringLiteral("C"));
        QCOMPARE(s.item(QStringLiteral("delegate_tile"))->property("text").toString(), QStringLiteral("B"));
    }
};

QTEST_MAIN(TestSettingColumnsRow)
#include "test_setting_columns_row.moc"

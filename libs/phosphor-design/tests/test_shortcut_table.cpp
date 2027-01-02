// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShortcutTable groups shortcuts into SettingSections, filters by search text,
// subject and conflict toggle, shows EmptyState for zero matches, and emits
// sequenceChanged, resetRequested and newShortcutRequested with original row
// indices.

#include "PluralForms.h"
#include "QmlScene.h"

#include <QtCore/QPointer>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QByteArray kScene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 720
    height: 640

    property var shortcuts: [
        { text: "Next layout", sequence: "Meta+Alt+]", subject: "Tiling", source: "", modified: true, conflict: false },
        { text: "Previous layout", sequence: "Meta+Alt+[", subject: "Tiling", source: "", modified: false, conflict: true },
        { text: "Focus left", sequence: "Meta+Alt+[", subject: "Windows", source: "Compositor", modified: false, conflict: true },
        { text: "Open terminal", sequence: "Meta+Return", subject: "Commands", source: "Compositor", modified: true, conflict: false, command: "terminal --class notes" }
    ]
    property int conflictCount: 2
    property string conflictSummary: "Meta+Alt+[ has two actions"
    property bool allowNew: true
    property var sequenceEdits: []
    property var resets: []
    property int newRequests: 0

    ShortcutTable {
        id: table

        objectName: "table"
        x: 20
        y: 20
        width: 640
        model: win.shortcuts
        conflictCount: win.conflictCount
        conflictSummary: win.conflictSummary
        allowNew: win.allowNew
        onSequenceChanged: (rowIndex, sequence) => {
            win.sequenceEdits = win.sequenceEdits.concat([[rowIndex, sequence]]);
        }
        onResetRequested: rowIndex => {
            win.resets = win.resets.concat([rowIndex]);
        }
        onNewShortcutRequested: {
            win.newRequests += 1;
        }
    }
}
)QML";

} // namespace

class TestShortcutTable : public QObject
{
    Q_OBJECT

    // Gives the table a new list in which @p changes are the new values of @p row.
    static void edit(QmlScene& s, int row, const QVariantMap& changes)
    {
        QVariantList rows = s.value("shortcuts").toList();
        QVariantMap changed = rows[row].toMap();
        changed.insert(changes);
        rows[row] = changed;
        QVERIFY(s.root()->setProperty("shortcuts", rows));
        s.settle();
    }

private Q_SLOTS:
    void searchAndEmptyState()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        QQuickItem* table = s.item(QStringLiteral("table"));
        QQuickItem* empty = s.item(QStringLiteral("emptyState"));
        QVERIFY(table && empty);
        QVERIFY(!empty->isVisible());

        // All three subject groups exist initially.
        QVERIFY(s.item(QStringLiteral("shortcutGroup_Tiling")));
        QVERIFY(s.item(QStringLiteral("shortcutGroup_Windows")));
        QVERIFY(s.item(QStringLiteral("shortcutGroup_Commands")));

        // Filter by search text matching one row.
        QVERIFY(table->setProperty("searchText", QStringLiteral("Focus")));
        s.settle();
        QCOMPARE(s.item(QStringLiteral("shortcutGroup_Tiling")), nullptr);
        QVERIFY(s.item(QStringLiteral("shortcutGroup_Windows")));
        QVERIFY(s.item(QStringLiteral("shortcutRow_2")));
        QVERIFY(!empty->isVisible());

        // Non-matching search shows EmptyState.
        QVERIFY(table->setProperty("searchText", QStringLiteral("Meta+F24")));
        s.settle();
        QVERIFY(empty->isVisible());
        QCOMPARE(s.item(QStringLiteral("shortcutGroup_Windows")), nullptr);
    }

    void subjectFilter()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        QQuickItem* subjectButton = s.item(QStringLiteral("subjectButton"));
        QVERIFY(subjectButton && subjectButton->isVisible());

        s.click(subjectButton);
        QTRY_COMPARE(s.openPopups().size(), 1);
        const auto rows = QmlScene::rows(s.openPopups().first());
        // "All subjects", "Tiling", "Windows", "Commands"
        QCOMPARE(rows.size(), 4);
        QCOMPARE(rows[0]->property("text").toString(), QStringLiteral("All subjects"));
        QCOMPARE(rows[2]->property("text").toString(), QStringLiteral("Windows"));

        s.click(rows[2]);
        QTRY_VERIFY(s.openPopups().isEmpty());
        s.settle();

        QCOMPARE(s.item(QStringLiteral("shortcutGroup_Tiling")), nullptr);
        QVERIFY(s.item(QStringLiteral("shortcutGroup_Windows")));
        QCOMPARE(s.item(QStringLiteral("shortcutGroup_Commands")), nullptr);
    }

    void conflictBannerAndShowFilter()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        QQuickItem* banner = s.item(QStringLiteral("conflictBanner"));
        QQuickItem* filterBtn = s.item(QStringLiteral("conflictFilterButton"));
        QVERIFY(banner && banner->isVisible());
        QVERIFY(filterBtn && filterBtn->isVisible());
        QCOMPARE(filterBtn->property("text").toString(), QStringLiteral("Show"));

        // Toggle conflict filter on: only rows 1 and 2 remain.
        s.click(filterBtn);
        s.settle();
        QCOMPARE(filterBtn->property("text").toString(), QStringLiteral("Show all"));
        QCOMPARE(s.item(QStringLiteral("shortcutRow_0")), nullptr);
        QVERIFY(s.item(QStringLiteral("shortcutRow_1")));
        QVERIFY(s.item(QStringLiteral("shortcutRow_2")));
        QCOMPARE(s.item(QStringLiteral("shortcutRow_3")), nullptr);

        // Toggle back off: all rows return.
        s.click(filterBtn);
        s.settle();
        QCOMPARE(filterBtn->property("text").toString(), QStringLiteral("Show"));
        QVERIFY(s.item(QStringLiteral("shortcutRow_0")));
        QVERIFY(s.item(QStringLiteral("shortcutRow_3")));
    }

    void editResetAndNewSignalsPreserveRowIndex()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        // Filter to "Commands" so the expandable row (original index 3) is the only visible row.
        QQuickItem* table = s.item(QStringLiteral("table"));
        QVERIFY(table->setProperty("currentSubject", QStringLiteral("Commands")));
        s.settle();

        QQuickItem* field = s.item(QStringLiteral("shortcutField_3"));
        QVERIFY(field && field->isVisible());
        s.click(field);
        QTRY_VERIFY(field->property("capturing").toBool());
        s.key(Qt::Key_T, Qt::ControlModifier | Qt::ShiftModifier);

        const QVariantList edits = s.value("sequenceEdits").toList();
        QCOMPARE(edits.size(), 1);
        const QVariantList firstEdit = edits.first().toList();
        QCOMPARE(firstEdit.size(), 2);
        QCOMPARE(firstEdit[0].toInt(), 3);
        QCOMPARE(firstEdit[1].toString(), QStringLiteral("Ctrl+Shift+T"));

        // Click reset on the expandable row (original index 3).
        QQuickItem* resetBtn = s.item(QStringLiteral("resetButton_3"));
        QVERIFY(resetBtn && resetBtn->isVisible());
        s.click(resetBtn);
        QCOMPARE(s.value("resets").toList(), QVariantList{3});

        // Clear subject filter and click reset on plain SettingRow (original index 0).
        QVERIFY(table->setProperty("currentSubject", QString()));
        s.settle();
        QQuickItem* row0 = s.item(QStringLiteral("shortcutRow_0"));
        QVERIFY(row0);
        QQuickItem* row0Reset = nullptr;
        for (QQuickItem* child : QmlScene::descendants(row0)) {
            if (child->isVisible() && child->property("iconName").toString() == QLatin1String("restart")) {
                row0Reset = child;
                break;
            }
        }
        QVERIFY(row0Reset);
        s.click(row0Reset);
        QCOMPARE(s.value("resets").toList(), (QVariantList{3, 0}));

        // Click "New shortcut".
        QQuickItem* newBtn = s.item(QStringLiteral("newShortcutButton"));
        QVERIFY(newBtn && newBtn->isVisible());
        s.click(newBtn);
        QCOMPARE(s.value("newRequests").toInt(), 1);
    }

    void readOnlyExpandableAndRejectedEditRevert()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));

        const QVariantList rows = {
            QVariantMap{
                {QStringLiteral("text"), QStringLiteral("System action")},
                {QStringLiteral("sequence"), QStringLiteral("Meta+L")},
                {QStringLiteral("subject"), QStringLiteral("System")},
                {QStringLiteral("enabled"), false},
                {QStringLiteral("command"), QStringLiteral("/usr/bin/lock-session --now")},
            },
            QVariantMap{
                {QStringLiteral("text"), QStringLiteral("Editable action")},
                {QStringLiteral("sequence"), QStringLiteral("Meta+E")},
                {QStringLiteral("subject"), QStringLiteral("System")},
                {QStringLiteral("enabled"), true},
            },
        };
        QVERIFY(s.root()->setProperty("shortcuts", rows));
        s.settle();

        // Read-only expandable row stays expandable while its ShortcutField is disabled.
        QQuickItem* roField = s.item(QStringLiteral("shortcutField_0"));
        QVERIFY(roField);
        QVERIFY(!roField->isEnabled());
        QQuickItem* roRowHost = s.item(QStringLiteral("shortcutRow_0"));
        QVERIFY(roRowHost);
        QQuickItem* expandRow = nullptr;
        for (QQuickItem* child : QmlScene::descendants(roRowHost)) {
            if (child->metaObject()->indexOfProperty("expanded") >= 0) {
                expandRow = child;
                break;
            }
        }
        QVERIFY(expandRow);
        QVERIFY(expandRow->isEnabled());
        QCOMPARE(expandRow->property("expanded").toBool(), false);
        // Click left side of header to expand.
        QTest::mouseClick(s.window(), Qt::LeftButton, Qt::NoModifier, expandRow->mapToScene(QPointF(24, 20)).toPoint());
        QTRY_COMPARE(expandRow->property("expanded").toBool(), true);

        // Rejected edit on row 1 reverts field.sequence back to model value and keeps binding live.
        QQuickItem* editField = s.item(QStringLiteral("shortcutField_1"));
        QVERIFY(editField && editField->isEnabled());
        s.click(editField);
        QTRY_VERIFY(editField->property("capturing").toBool());
        s.key(Qt::Key_X, Qt::ControlModifier);
        QCOMPARE(editField->property("sequence").toString(), QStringLiteral("Meta+E"));

        QVariantList updatedRows = rows;
        QVariantMap row1 = updatedRows[1].toMap();
        row1[QStringLiteral("sequence")] = QStringLiteral("Meta+R");
        updatedRows[1] = row1;
        QVERIFY(s.root()->setProperty("shortcuts", updatedRows));
        s.settle();
        QCOMPARE(s.item(QStringLiteral("shortcutField_1"))->property("sequence").toString(), QStringLiteral("Meta+R"));
    }

    // A controller gives a new list for each change of a value.
    void aNewListKeepsTheFocusAndTheOpenRow()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();
        // Row 0 is a plain row, and row 3 is one that opens.
        for (const int row : {0, 3}) {
            QQuickItem* const field = s.item(QStringLiteral("shortcutField_%1").arg(row));
            QVERIFY(field);
            s.click(field);
            QVERIFY(field->property("capturing").toBool());
            s.key(Qt::Key_X, Qt::ControlModifier);
            QVERIFY(field->hasActiveFocus());
            const QPointer<QQuickItem> kept = field;
            edit(s, row, {{QStringLiteral("sequence"), QStringLiteral("Ctrl+X")}, {QStringLiteral("modified"), true}});
            QVERIFY(kept);
            QCOMPARE(s.item(QStringLiteral("shortcutField_%1").arg(row)), field);
            QVERIFY(field->hasActiveFocus());
            QCOMPARE(field->property("sequence").toString(), QStringLiteral("Ctrl+X"));
        }

        // The app takes the keys itself, and its new list ends the capture of the field.
        QQuickItem* const field = s.item(QStringLiteral("shortcutField_3"));
        s.click(field);
        QVERIFY(field->property("capturing").toBool());
        edit(s, 3, {{QStringLiteral("sequence"), QStringLiteral("Meta+T")}});
        QVERIFY(!field->property("capturing").toBool());
        edit(s, 3, {{QStringLiteral("capturing"), true}});
        QVERIFY(field->property("capturing").toBool());
        edit(s, 3, {{QStringLiteral("capturing"), false}});
        QVERIFY(!field->property("capturing").toBool());

        // A row that the user opened stays open until the model changes it.
        QQuickItem* const host = s.item(QStringLiteral("shortcutRow_3"));
        QVERIFY(host);
        const QList<QQuickItem*> opening = QmlScene::withProperty(host, "expanded");
        QCOMPARE(opening.size(), 1);
        QQuickItem* const row = opening.first();
        QTest::mouseClick(s.window(), Qt::LeftButton, Qt::NoModifier, row->mapToScene(QPointF(24, 20)).toPoint());
        QVERIFY(row->property("expanded").toBool());
        edit(s, 3, {{QStringLiteral("sequence"), QStringLiteral("Meta+U")}});
        QVERIFY(row->property("expanded").toBool());
        edit(s, 3, {{QStringLiteral("expanded"), true}});
        edit(s, 3, {{QStringLiteral("expanded"), false}});
        QVERIFY(!row->property("expanded").toBool());

        // A list with other rows makes its rows again.
        QVariantList rows = s.value("shortcuts").toList();
        rows.removeFirst();
        QVERIFY(s.root()->setProperty("shortcuts", rows));
        s.settle();
        QCOMPARE(s.item(QStringLiteral("shortcutRow_3")), nullptr);
        QCOMPARE(s.item(QStringLiteral("shortcutField_2"))->property("sequence").toString(), QStringLiteral("Meta+U"));
    }

    // The keys that the user sets can give the row its first detail, and then it becomes a row that opens.
    void aRowWithItsFirstDetailKeepsTheFocus()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();
        const QString name = QStringLiteral("shortcutField_0");
        s.click(s.item(name));
        s.key(Qt::Key_X, Qt::ControlModifier);
        QVERIFY(s.item(name)->hasActiveFocus());
        const QVariantList conflict{QVariantMap{{QStringLiteral("label"), QStringLiteral("Conflicts with")},
                                                {QStringLiteral("value"), QStringLiteral("Focus left")}}};
        for (const QVariantList& details : {conflict, QVariantList()}) {
            const QPointer<QQuickItem> old = s.item(name);
            edit(s, 0, {{QStringLiteral("details"), details}});
            QVERIFY(!old);
            QTRY_VERIFY(s.item(name));
            QVERIFY(s.item(name)->hasActiveFocus());
        }
        // The focus from a key shows a ring, and the new row keeps it.
        s.item(QStringLiteral("searchField"))->forceActiveFocus();
        s.item(name)->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(s.item(name)->property("visualFocus").toBool());
        for (const QVariantList& details : {conflict, QVariantList()}) {
            edit(s, 0, {{QStringLiteral("details"), details}});
            QVERIFY(s.item(name)->property("visualFocus").toBool());
        }
        // In a window that is not active, the row gets it when the window is active again.
        QWindow other;
        other.show();
        other.requestActivate();
        QTRY_VERIFY(!s.window()->isActive());
        edit(s, 0, {{QStringLiteral("details"), conflict}});
        s.window()->requestActivate();
        QTRY_VERIFY(s.window()->isActive());
        QVERIFY(s.item(name)->hasActiveFocus());
        // A row without the focus does not take it.
        edit(s, 1, {{QStringLiteral("details"), conflict}});
        QVERIFY(s.item(name)->hasActiveFocus());
    }

    // Polish has a form for 2 to 4, and another one for 5.
    void theConflictTextHasTheFormOfItsNumber()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        const QQuickItem* const table = s.item(QStringLiteral("table"));
        QVERIFY(table);
        const auto text = [&](int count) {
            s.root()->setProperty("conflictCount", count);
            return table->property("_conflictText").toString();
        };
        s.root()->setProperty("conflictSummary", QString());
        QCOMPARE(text(1), QStringLiteral("1 shortcut conflict"));
        QCOMPARE(text(6), QStringLiteral("6 shortcut conflicts"));
        const PluralForms forms("ShortcutTable");
        QCOMPARE(text(3), QStringLiteral("few: 3 shortcut conflicts"));
        QCOMPARE(text(5), QStringLiteral("many: 5 shortcut conflicts"));
    }
};

QTEST_MAIN(TestShortcutTable)
#include "test_shortcut_table.moc"

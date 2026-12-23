// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// WorkspaceStrip shows a dot for each workspace: the current one, those with a
// window, the empty ones and those that need attention. Each dot has a name for
// a screen reader. A strip with little room shows a part of the workspaces, and
// its indexes still count from the first workspace.

#include "QmlScene.h"

#include <QAccessible>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlIncubationController>

#include <atomic>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kStrip = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 80

    property int picked: -1
    property int hovered: strip.hovered
    property Item hoveredItem: strip.hoveredItem
    property int first: 0
    property int count: 4
    property int current: 1
    property var urgent: []
    property var labels: ["", "Workspace 2, Mail"]
    readonly property color danger: Theme.danger
    readonly property color text: Theme.text

    WorkspaceStrip {
        id: strip
        objectName: "strip"
        x: 20
        y: 20
        first: win.first
        count: win.count
        current: win.current
        occupied: [1, 2]
        urgent: win.urgent
        labels: win.labels
        onPicked: index => win.picked = index
    }
}
)";

// The strip of a view that a loader makes in steps, as a panel or a page does.
const char* const kLoadedStrip = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 80

    readonly property Item strip: loader.item

    Loader {
        id: loader
        asynchronous: true
        sourceComponent: WorkspaceStrip {
            count: 12
            current: 3
        }
    }
}
)";

QQuickItem* dot(const QmlScene& s, int index)
{
    QQuickItem* out = nullptr;
    QMetaObject::invokeMethod(s.item(QStringLiteral("strip")), "itemAt", Q_RETURN_ARG(QQuickItem*, out),
                              Q_ARG(int, index));
    return out;
}

QObject* mark(QQuickItem* dot)
{
    const auto items = dot->property("contentItem").value<QQuickItem*>()->childItems();
    return items.isEmpty() ? nullptr : items.first();
}

QString accessibleName(QQuickItem* dot)
{
    auto* face = QAccessible::queryAccessibleInterface(dot);
    return face ? face->text(QAccessible::Name) : QString();
}

} // namespace

class TestWorkspaceStrip : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void thePillShowsWhenTheDotsComeLate()
    {
        // The window makes as much as fits in a few milliseconds. This controller makes one step
        // at a time, so the strip always sees its dots come late.
        QQmlIncubationController steps;
        QmlScene s;
        s.engine().setIncubationController(&steps);
        QVERIFY(s.load(kLoadedStrip));
        std::atomic<bool> more = false;
        QQuickItem* strip = nullptr;
        for (int i = 0; i < 10000 && (steps.incubatingObjectCount() > 0 || !strip); ++i) {
            steps.incubateWhile(&more);
            QCoreApplication::processEvents();
            strip = s.window()->property("strip").value<QQuickItem*>();
        }
        QVERIFY(strip);
        QCOMPARE(steps.incubatingObjectCount(), 0);
        QQuickItem* const indicator = strip->childItems().constFirst();
        QTRY_VERIFY(indicator->property("target").value<QQuickItem*>());
        QTRY_COMPARE(indicator->childItems().constFirst()->opacity(), 1.0);
    }

    void theDotsTellTheState()
    {
        QmlScene s;
        QVERIFY(s.load(kStrip));
        QTRY_COMPARE(mark(dot(s, 1))->property("width").toReal(), 12.0);
        QCOMPARE(mark(dot(s, 0))->property("width").toReal(), 6.0);
        QTRY_COMPARE(mark(dot(s, 2))->property("opacity").toReal(), 1.0);
        QTRY_COMPARE(mark(dot(s, 3))->property("opacity").toReal(), 0.3);

        // A window on the empty workspace 4 needs attention. The user sees the
        // current workspace, so that one gets no mark.
        s.root()->setProperty("urgent", QVariantList{1, 3});
        QTRY_COMPARE(mark(dot(s, 3))->property("color").value<QColor>(), s.value("danger").value<QColor>());
        QTRY_COMPARE(mark(dot(s, 3))->property("opacity").toReal(), 1.0);
        QVERIFY(mark(dot(s, 1))->property("color").value<QColor>() != s.value("danger").value<QColor>());
        QCOMPARE(accessibleName(dot(s, 3)), QStringLiteral("Workspace 4, needs attention"));
    }

    void eachDotHasAName()
    {
        QmlScene s;
        QVERIFY(s.load(kStrip));
        QCOMPARE(accessibleName(dot(s, 0)), QStringLiteral("Workspace 1"));
        QCOMPARE(accessibleName(dot(s, 1)), QStringLiteral("Workspace 2, Mail"));
        QCOMPARE(accessibleName(dot(s, 2)), QStringLiteral("Workspace 3"));
    }

    // The user gives the names, and a name is no shortcut.
    void aNameWithAnAmpersandIsNoShortcut()
    {
        QmlScene s;
        QVERIFY(s.load(kStrip));
        s.root()->setProperty("labels", QVariantList{QString(), QStringLiteral("Workspace 2, R&D")});
        QCOMPARE(accessibleName(dot(s, 1)), QStringLiteral("Workspace 2, R&D"));
        s.key(Qt::Key_D, Qt::AltModifier);
        QCOMPARE(s.value("picked").toInt(), -1);
    }

    void aPartOfTheWorkspacesKeepsTheirIndexes()
    {
        QmlScene s;
        QVERIFY(s.load(kStrip));
        s.root()->setProperty("current", 7);
        s.root()->setProperty("first", 6);
        s.root()->setProperty("count", 3);
        QVERIFY(!dot(s, 5));
        QVERIFY(!dot(s, 9));
        QCOMPARE(accessibleName(dot(s, 6)), QStringLiteral("Workspace 7"));
        QTRY_COMPARE(mark(dot(s, 7))->property("width").toReal(), 12.0);
        s.click(dot(s, 8));
        QCOMPARE(s.value("picked").toInt(), 8);
    }

    void theDotBelowThePointer()
    {
        QmlScene s;
        QVERIFY(s.load(kStrip));
        QCOMPARE(s.value("hovered").toInt(), -1);
        s.settle();
        // The pointer of the test before can be at the same position, and Qt
        // sends no event for a move to there.
        QTest::mouseMove(s.window(), QPoint(470, 75));
        QQuickItem* third = dot(s, 2);
        QTest::mouseMove(s.window(), s.center(third));
        QTRY_COMPARE(s.value("hovered").toInt(), 2);
        QCOMPARE(s.value("hoveredItem").value<QQuickItem*>(), third);
        QTest::mouseMove(s.window(), QPoint(470, 75));
        QTRY_COMPARE(s.value("hovered").toInt(), -1);
        // The strip moves below the pointer: the same dot is another workspace.
        QTest::mouseMove(s.window(), s.center(third));
        QTRY_COMPARE(s.value("hovered").toInt(), 2);
        s.root()->setProperty("first", 1);
        QCOMPARE(s.value("hovered").toInt(), 3);
        QCOMPARE(s.value("hoveredItem").value<QQuickItem*>(), third);
        QTest::mouseMove(s.window(), QPoint(470, 75));
        QTRY_COMPARE(s.value("hovered").toInt(), -1);
        s.root()->setProperty("first", 0);

        // A workspace goes while the pointer is on its dot.
        QTest::mouseMove(s.window(), s.center(dot(s, 3)));
        QTRY_COMPARE(s.value("hovered").toInt(), 3);
        s.root()->setProperty("count", 2);
        QTRY_COMPARE(s.value("hovered").toInt(), -1);
    }
};

QTEST_MAIN(TestWorkspaceStrip)
#include "test_workspace_strip.moc"

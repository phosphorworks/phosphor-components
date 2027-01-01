// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// TaskRow shows each state of a task: the level or a spinner while it runs, the
// check when it is done and the cause when it failed. A waiting task has a
// muted name, and a task that waits for the user has a warning icon. The last
// button stops a task that runs and closes a task that ended.

#include "PluralForms.h"
#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kTask = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 200

    property int stopped: 0
    property int dismissed: 0
    property int paused: 0
    property int action: 0
    readonly property color muted: Theme.muted
    readonly property color warning: Theme.warning
    readonly property color text: Theme.text

    TaskRow {
        objectName: "row"
        width: 420
        card: true
        pausable: true
        iconName: "download"
        text: "report.pdf"
        status: "working"
        value: 0.42
        detail: "1.8 of 4.2 MiB"
        rate: "2.1 MiB/s"
        onStopped: win.stopped++
        onDismissed: win.dismissed++
        onPauseToggled: win.paused++
        onActionClicked: win.action++
    }
}
)";

} // namespace

class TestTaskRow : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void working()
    {
        QmlScene s;
        QVERIFY(s.load(kTask));
        QQuickItem* row = s.item(QStringLiteral("row"));
        QVERIFY(s.item(QStringLiteral("level"))->isVisible());
        QVERIFY(!s.item(QStringLiteral("spinner"))->isVisible());
        QVERIFY(s.item(QStringLiteral("rate"))->isVisible());
        QCOMPARE(s.item(QStringLiteral("glyph"))->property("name").toString(), QStringLiteral("download"));

        s.click(s.item(QStringLiteral("close")));
        QCOMPARE(s.value("stopped").toInt(), 1);
        QCOMPARE(s.value("dismissed").toInt(), 0);
        QCOMPARE(s.item(QStringLiteral("close"))->property("text").toString(), QStringLiteral("Stop report.pdf"));

        QQuickItem* pause = s.item(QStringLiteral("pause"));
        QVERIFY(pause->isVisible());
        s.click(pause);
        QCOMPARE(s.value("paused").toInt(), 1);
        row->setProperty("status", QStringLiteral("paused"));
        QCOMPARE(pause->property("iconName").toString(), QStringLiteral("play"));

        // No size: a spinner in place of the level.
        row->setProperty("status", QStringLiteral("working"));
        row->setProperty("value", -1);
        QVERIFY(!s.item(QStringLiteral("level"))->isVisible());
        QVERIFY(s.item(QStringLiteral("spinner"))->isVisible());
    }

    void ended()
    {
        QmlScene s;
        QVERIFY(s.load(kTask));
        QQuickItem* row = s.item(QStringLiteral("row"));
        row->setProperty("status", QStringLiteral("done"));
        row->setProperty("detail", QStringLiteral("Saved in Downloads."));
        row->setProperty("actionText", QStringLiteral("Show in folder"));
        QCOMPARE(s.item(QStringLiteral("glyph"))->property("name").toString(), QStringLiteral("check"));
        QVERIFY(!s.item(QStringLiteral("level"))->isVisible());
        QVERIFY(!s.item(QStringLiteral("rate"))->isVisible());
        QVERIFY(!s.item(QStringLiteral("pause"))->isVisible());

        s.click(s.item(QStringLiteral("action")));
        QCOMPARE(s.value("action").toInt(), 1);
        s.click(s.item(QStringLiteral("close")));
        QCOMPARE(s.value("dismissed").toInt(), 1);
        QCOMPARE(s.value("stopped").toInt(), 0);

        row->setProperty("status", QStringLiteral("failed"));
        QCOMPARE(s.item(QStringLiteral("glyph"))->property("name").toString(), QStringLiteral("error"));
        // A long cause wraps, and the card gets higher.
        s.settle();
        const qreal one = row->height();
        row->setProperty(
            "detail",
            QStringLiteral(
                "The program did not get the files. They are 31 MiB after compression, and the limit is 16 MiB."));
        s.settle();
        QVERIFY(row->height() > one);
    }

    void waitingAndBlockedStates()
    {
        QmlScene s;
        QVERIFY(s.load(kTask));
        QQuickItem* row = s.item(QStringLiteral("row"));
        QQuickItem* glyph = s.item(QStringLiteral("glyph"));
        QQuickItem* name = s.item(QStringLiteral("name"));
        QVERIFY(row && glyph && name);
        // A waiting task has a muted name, with color only: the text keeps its
        // contrast.
        row->setProperty("status", QStringLiteral("waiting"));
        QCOMPARE(name->property("color").value<QColor>(), s.value("muted").value<QColor>());
        QCOMPARE(name->opacity(), 1.0);
        QCOMPARE(glyph->opacity(), 1.0);
        // The button that stops the task still works.
        QVERIFY(s.item(QStringLiteral("close"))->isEnabled());
        // A task that waits for the user has the warning color on its icon.
        row->setProperty("status", QStringLiteral("blocked"));
        QCOMPARE(glyph->property("color").value<QColor>(), s.value("warning").value<QColor>());
        QCOMPARE(name->property("color").value<QColor>(), s.value("text").value<QColor>());
    }

    // Russian has a form for 2 to 4, and another one for 5.
    void thePercentHasTheFormOfItsNumber()
    {
        QmlScene s;
        QVERIFY(s.load(kTask));
        QQuickItem* const row = s.item(QStringLiteral("row"));
        QVERIFY(row);
        row->setProperty("status", QStringLiteral("working"));
        const auto text = [row](double value) {
            row->setProperty("value", value);
            return row->property("_state").toString();
        };
        QCOMPARE(text(0.01), QStringLiteral("1 percent"));
        QCOMPARE(text(0.5), QStringLiteral("50 percent"));
        const PluralForms forms("TaskRow");
        QCOMPARE(text(0.03), QStringLiteral("few: 3 percent"));
        QCOMPARE(text(0.05), QStringLiteral("many: 5 percent"));
    }
};

QTEST_MAIN(TestTaskRow)
#include "test_task_row.moc"

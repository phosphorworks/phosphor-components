// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The dot of a task that waits for the user pulses. It stands still, fully
// visible, when the user turned the animations off. The name of the mark has
// the plural form of its percent.

#include "PluralForms.h"
#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kMark = R"(
import QtQuick
import Phosphor.Design

Window {
    property bool still: false

    width: 100
    height: 100
    onStillChanged: Motion.reduced = still

    StatusMark {
        objectName: "mark"
        status: "blocked"
    }
}
)";

} // namespace

class TestStatusMark : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theDotStandsStillWithoutAnimations()
    {
        QmlScene s;
        QVERIFY(s.load(kMark));
        QQuickItem* const dot = s.item(QStringLiteral("dot"));
        QVERIFY(dot);
        QTRY_VERIFY(dot->opacity() < 0.9);
        s.root()->setProperty("still", true);
        QCOMPARE(dot->opacity(), 1.0);
        QTest::qWait(300);
        QCOMPARE(dot->opacity(), 1.0);
        s.root()->setProperty("still", false);
        QTRY_VERIFY(dot->opacity() < 0.9);
    }

    // Russian has a form for 2 to 4, and another one for 5.
    void thePercentHasTheFormOfItsNumber()
    {
        QmlScene s;
        QVERIFY(s.load(kMark));
        QQuickItem* const mark = s.item(QStringLiteral("mark"));
        QVERIFY(mark);
        mark->setProperty("status", QStringLiteral("working"));
        const auto text = [mark](double value) {
            mark->setProperty("value", value);
            return mark->property("_name").toString();
        };
        QCOMPARE(text(0.01), QStringLiteral("Working, 1 percent"));
        QCOMPARE(text(0.5), QStringLiteral("Working, 50 percent"));
        const PluralForms forms("StatusMark");
        QCOMPARE(text(0.03), QStringLiteral("few: Working, 3 percent"));
        QCOMPARE(text(0.05), QStringLiteral("many: Working, 5 percent"));
    }
};

QTEST_MAIN(TestStatusMark)
#include "test_status_mark.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// TextField shows a value that is not valid with the danger edge and the cause
// below it, also without the keyboard. It shows the list of completions, and
// the keys move in it and take a completion. The pointer does not move the
// current completion, and a click takes a completion. Escape hides the list,
// and a new text starts the keys again above the list.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
// A page with a field and a dialog with a field. A press beside the dialog does not close it, so only the test does.
const char* const kDialogScene = R"(
import QtQuick
import QtQuick.Templates as T
import Phosphor.Style as Style

T.ApplicationWindow {
    id: win

    width: 600
    height: 700

    property alias dialog: dialog
    property bool dialogOpen: false

    Style.TextField {
        objectName: "outside"
        width: 200
    }
    Style.Dialog {
        id: dialog

        y: 100
        visible: win.dialogOpen
        closePolicy: T.Popup.NoAutoClose

        Style.TextField {
            objectName: "inside"
            width: 200
        }
    }
}
)";

bool menuOpen(const QmlScene& s)
{
    return !QmlScene::withProperty(s.window()->contentItem(), "iconSpace").isEmpty();
}
} // namespace

class TestTextField : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void errorAndCompletions()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Window {
    id: win

    width: 400
    height: 300

    property int picked: -1
    property int accepted: 0
    readonly property color danger: Theme.danger

    Style.TextField {
        objectName: "field"
        width: 300
        focus: true
        text: "/home/sam/sr"
        onCompletionPicked: index => win.picked = index
        onAccepted: win.accepted++
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QVERIFY(field);
        QObject* popup = field->findChild<QObject*>(QStringLiteral("completions"));
        QVERIFY(popup);
        QVERIFY(popup);
        QVERIFY(!popup->property("visible").toBool());
        auto* ground = field->property("background").value<QQuickItem*>();
        QVERIFY(ground);
        QObject* border = ground->property("border").value<QObject*>();

        field->setProperty("errorText", QStringLiteral("No folder has this path."));
        field->setFocus(false);
        // The color fades to the danger color.
        QTRY_COMPARE(border->property("color").value<QColor>(), s.value("danger").value<QColor>());
        QVERIFY(border->property("width").toReal() > 0);
        QTRY_VERIFY(popup->property("opened").toBool());
        QCOMPARE(popup->property("message").toString(), QStringLiteral("No folder has this path."));

        field->setProperty("errorText", QString());
        field->forceActiveFocus();
        field->setProperty("completions", QStringList{QStringLiteral("src"), QStringLiteral("srv")});
        QTRY_VERIFY(popup->property("opened").toBool());
        QCOMPARE(popup->property("message").toString(), QString());

        // Return without a current completion is the normal Return.
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("accepted").toInt(), 1);
        QCOMPARE(s.value("picked").toInt(), -1);
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        QCOMPARE(field->property("completionIndex").toInt(), 1);
        s.key(Qt::Key_Up);
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("picked").toInt(), 0);
        QCOMPARE(s.value("accepted").toInt(), 1);

        // A shorter list keeps the current completion in it.
        field->setProperty("completionIndex", 1);
        field->setProperty("completions", QStringList{QStringLiteral("src")});
        QCOMPARE(field->property("completionIndex").toInt(), 0);
        field->setProperty("completions", QStringList{});
        QTRY_VERIFY(!popup->property("opened").toBool());
    }

    void pointerKeysAndEscape()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    id: win

    width: 400
    height: 300

    property int picked: -1

    Style.TextField {
        objectName: "field"
        width: 300
        focus: true
        text: "/home/sam/s"
        completions: ["src", "srv", "share"]
        onCompletionPicked: index => win.picked = index
    }

    Style.TextField {
        objectName: "next"
        y: 200
        width: 300
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QQuickItem* next = s.item(QStringLiteral("next"));
        QVERIFY(field && next);
        QObject* popup = field->findChild<QObject*>(QStringLiteral("completions"));
        QVERIFY(popup);
        QTRY_VERIFY(popup->property("opened").toBool());
        s.settle();
        QList<QQuickItem*> rows = QmlScene::rows(popup);
        QCOMPARE(rows.size(), 3);

        // The pointer above the third row does not move the keys, which start
        // above the list.
        QTest::mouseMove(s.window(), s.center(rows[2]));
        QTRY_VERIFY(rows[2]->property("hovered").toBool());
        QCOMPARE(field->property("completionIndex").toInt(), -1);
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        QCOMPARE(field->property("completionIndex").toInt(), 1);
        QVERIFY(rows[1]->property("isCurrent").toBool());
        QVERIFY(!rows[2]->property("isCurrent").toBool());
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("picked").toInt(), 1);
        // A click takes the row below the pointer.
        s.click(rows[2]);
        QCOMPARE(s.value("picked").toInt(), 2);
        field->forceActiveFocus();

        // Escape hides the list, and then Tab leaves the field.
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(!popup->property("opened").toBool());
        QCOMPARE(field->property("completionIndex").toInt(), -1);
        s.key(Qt::Key_Tab);
        QVERIFY(next->hasActiveFocus());

        // A new text shows the list again, with no current completion.
        field->forceActiveFocus();
        s.key(Qt::Key_Down);
        QCOMPARE(field->property("completionIndex").toInt(), -1);
        QTest::keyClick(s.window(), 'r');
        QTRY_VERIFY(popup->property("opened").toBool());
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        QCOMPARE(field->property("completionIndex").toInt(), 1);
        QTest::keyClick(s.window(), 'c');
        QCOMPARE(field->property("completionIndex").toInt(), -1);
    }

    void longListScrolls()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 400
    height: 500

    Style.TextField {
        objectName: "field"
        width: 300
        focus: true
        completions: Array.from({ length: 40 }, (_, index) => "folder " + index)
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QVERIFY(field);
        QObject* popup = field->findChild<QObject*>(QStringLiteral("completions"));
        QVERIFY(popup);
        QTRY_VERIFY(popup->property("opened").toBool());
        // At most `rows` rows show, so the list stays in the window.
        s.settle();
        const auto shownRows = QmlScene::rows(popup);
        QVERIFY(!shownRows.isEmpty());
        const qreal height = popup->property("contentItem").value<QQuickItem*>()->height();
        QCOMPARE(height, popup->property("rows").toInt() * shownRows.first()->height());
        for (int i = 0; i < 20; ++i) {
            s.key(Qt::Key_Down);
        }
        QCOMPARE(field->property("completionIndex").toInt(), 19);
        s.settle();
        // The list scrolls to the current completion.
        QQuickItem* current = nullptr;
        for (QQuickItem* row : QmlScene::rows(popup)) {
            if (row->property("isCurrent").toBool()) {
                current = row;
            }
        }
        QVERIFY(current);
        QQuickItem* content = popup->property("contentItem").value<QQuickItem*>();
        const QRectF shown = content->mapRectToScene(QRectF(0, 0, content->width(), content->height()));
        QVERIFY(shown.contains(current->mapToScene(QPointF(current->width() / 2, current->height() / 2))));
    }

    // A dialog fades out. The menu of its field closes at the start.
    void aClosingDialogClosesTheMenu()
    {
        QmlScene s;
        QVERIFY(s.load(kDialogScene));
        QQuickItem* const outside = s.item(QStringLiteral("outside"));
        QVERIFY(outside);
        // The page had the focus before the dialog.
        outside->forceActiveFocus();
        QVERIFY(s.root()->setProperty("dialogOpen", true));
        QObject* const dialog = s.value("dialog").value<QObject*>();
        QTRY_VERIFY(dialog->property("opened").toBool());
        QQuickItem* const inside = s.item(QStringLiteral("inside"));
        QVERIFY(inside);
        s.click(inside, Qt::RightButton);
        QTRY_VERIFY(menuOpen(s));
        QVERIFY(dialog->property("opened").toBool());
        QVERIFY(s.root()->setProperty("dialogOpen", false));
        QVERIFY(!menuOpen(s));
        // The dialog still closes. A key does not go to its field.
        QVERIFY(dialog->property("visible").toBool());
        s.key(Qt::Key_X);
        QCOMPARE(inside->property("text").toString(), QString());
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(outside->hasActiveFocus());
    }

    // The menu of a field that is not in the dialog stays.
    void aClosingDialogKeepsAnotherMenu()
    {
        QmlScene s;
        QVERIFY(s.load(kDialogScene));
        QVERIFY(s.root()->setProperty("dialogOpen", true));
        QObject* const dialog = s.value("dialog").value<QObject*>();
        QTRY_VERIFY(dialog->property("opened").toBool());
        QQuickItem* const outside = s.item(QStringLiteral("outside"));
        QVERIFY(outside);
        s.click(outside, Qt::RightButton);
        QTRY_VERIFY(menuOpen(s));
        QVERIFY(dialog->property("opened").toBool());
        QVERIFY(s.root()->setProperty("dialogOpen", false));
        QVERIFY(!dialog->property("opened").toBool());
        QVERIFY(menuOpen(s));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(menuOpen(s));
    }
};

QTEST_MAIN(TestTextField)
#include "test_text_field.moc"

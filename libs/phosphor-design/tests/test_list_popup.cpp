// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ListPopup shows strings or item objects with icons and checkmarks.
// It handles click and keyboard selection, and switches to an alert on message.

#include "QmlScene.h"

#include <QtGui/QAccessible>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 360

    property var picked: []

    Item {
        x: 20
        y: 20
        width: 240
        height: 40

        ListPopup {
            id: popup

            objectName: "popup"
            y: parent.height + Metrics.space4
            model: [
                "First",
                { text: "Second", icon: "folder", checked: true },
                "Third"
            ]
            onPicked: index => {
                win.picked = win.picked.concat([index]);
            }
        }
    }
}
)";

} // namespace

class TestListPopup : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void clickAndKeyboardPick()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QObject* popup = s.root()->findChild<QObject*>(QStringLiteral("popup"));
        QVERIFY(popup);

        popup->setProperty("visible", true);
        QTRY_VERIFY(popup->property("opened").toBool());
        const auto rows = QmlScene::rows(popup);
        QCOMPARE(rows.size(), 3);
        QCOMPARE(rows[0]->property("text").toString(), QStringLiteral("First"));
        QCOMPARE(QQmlProperty::read(rows[1], QStringLiteral("Accessible.checked"), qmlContext(rows[1])).toBool(), true);

        // Clicking a row emits picked.
        s.click(rows[1]);
        QCOMPARE(s.value("picked").toList(), QVariantList{1});

        // Keyboard navigation moves current and Return emits picked.
        s.key(Qt::Key_Down);
        QCOMPARE(popup->property("current").toInt(), 0);
        s.key(Qt::Key_Down);
        QCOMPARE(popup->property("current").toInt(), 1);
        s.key(Qt::Key_Down);
        QCOMPARE(popup->property("current").toInt(), 2);
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("picked").toList(), (QVariantList{1, 2}));
    }

    void messageMode()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QObject* popup = s.root()->findChild<QObject*>(QStringLiteral("popup"));
        QVERIFY(popup);

        popup->setProperty("message", QStringLiteral("Nothing matches"));
        popup->setProperty("visible", true);
        QTRY_VERIFY(popup->property("opened").toBool());

        auto* content = popup->property("contentItem").value<QQuickItem*>();
        QVERIFY(content);
        QQuickItem* msg = nullptr;
        for (QQuickItem* child : QmlScene::descendants(content)) {
            if (child->objectName() == QLatin1String("message")) {
                msg = child;
                break;
            }
        }
        QVERIFY(msg && msg->isVisible());
        QCOMPARE(QQmlProperty::read(msg, QStringLiteral("Accessible.role"), qmlContext(msg)).toInt(),
                 int(QAccessible::AlertMessage));
        QCOMPARE(QQmlProperty::read(msg, QStringLiteral("Accessible.name"), qmlContext(msg)).toString(),
                 QStringLiteral("Nothing matches"));
    }
};

QTEST_MAIN(TestListPopup)
#include "test_list_popup.moc"

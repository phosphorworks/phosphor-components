// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// InputField shows completions in a ListPopup and handles keyboard selection.
// Escape hides completions until typing resumes, and errorText shows an alert.

#include "QmlScene.h"

#include <QtGui/QColor>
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
    readonly property color dangerColor: Theme.danger

    InputField {
        id: field

        objectName: "field"
        x: 20
        y: 20
        width: 280
        placeholderText: "Type a path"
        onCompletionPicked: index => {
            win.picked = win.picked.concat([index]);
        }
    }
}
)";

} // namespace

class TestInputField : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void completionsKeyboardAndDismiss()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QVERIFY(field);

        field->forceActiveFocus();
        field->setProperty("completions",
                           QVariantList{QStringLiteral("alpha"),
                                        QVariantMap{{QStringLiteral("text"), QStringLiteral("beta")},
                                                    {QStringLiteral("icon"), QStringLiteral("folder")}}});
        QObject* popup = field->findChild<QObject*>(QStringLiteral("completions"));
        QVERIFY(popup);
        QTRY_VERIFY(popup->property("opened").toBool());

        // Tab with completionIndex -1 picks the first completion.
        s.key(Qt::Key_Tab);
        QCOMPARE(s.value("picked").toList(), QVariantList{0});

        // Down twice moves to index 1, Return picks index 1.
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        QCOMPARE(field->property("completionIndex").toInt(), 1);
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("picked").toList(), (QVariantList{0, 1}));

        // Escape dismisses the completion list and resets completionIndex.
        s.key(Qt::Key_Escape);
        QCOMPARE(field->property("completionIndex").toInt(), -1);
        QTRY_VERIFY(!popup->property("opened").toBool());

        // Typing reopens the completion list.
        QTest::keyClick(s.window(), 'a');
        QTRY_VERIFY(popup->property("opened").toBool());
    }

    void errorState()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("field"));
        QVERIFY(field);

        field->setProperty("errorText", QStringLiteral("Invalid entry"));
        QObject* popup = field->findChild<QObject*>(QStringLiteral("completions"));
        QVERIFY(popup);
        QTRY_VERIFY(popup->property("opened").toBool());
        QCOMPARE(popup->property("message").toString(), QStringLiteral("Invalid entry"));
        QCOMPARE(QQmlProperty::read(field, QStringLiteral("Accessible.description"), qmlContext(field)).toString(),
                 QStringLiteral("Invalid entry"));

        auto* bg = field->property("background").value<QQuickItem*>();
        QVERIFY(bg);
        auto* border = bg->property("border").value<QObject*>();
        QVERIFY(border);
        QTRY_COMPARE(border->property("color").value<QColor>(), s.value("dangerColor").value<QColor>());
    }
};

QTEST_MAIN(TestInputField)
#include "test_input_field.moc"

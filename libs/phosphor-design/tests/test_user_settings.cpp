// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The settings that a user needs to read and to use a program: less motion and
// larger text. An app sets Motion.reduced and the `font` of a component.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestUserSettings : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theSpinnerStopsWithReducedMotion()
    {
        QmlScene scene;
        QVERIFY(scene.load(R"(
            import QtQuick
            import Phosphor.Design
            Window {
                property bool reduced: false
                width: 100
                height: 100
                Binding { target: Motion; property: "reduced"; value: reduced }
                Spinner { objectName: "spinner" }
            }
        )"));
        auto* spinner = scene.window()->findChild<QQuickItem*>(QStringLiteral("spinner"));
        QVERIFY(spinner);
        QObject* animator = nullptr;
        for (QObject* child : spinner->findChildren<QObject*>()) {
            if (child->inherits("QQuickRotationAnimator")) {
                animator = child;
            }
        }
        QVERIFY(animator);
        QVERIFY(animator->property("running").toBool());
        QVERIFY(scene.window()->setProperty("reduced", true));
        QVERIFY(!animator->property("running").toBool());
        QVERIFY(scene.window()->setProperty("reduced", false));
    }

    void theTextOfAComponentScales_data()
    {
        QTest::addColumn<QByteArray>("component");
        QTest::newRow("ListRow") << QByteArray(R"(ListRow { width: 400; text: "x"; font.pixelSize: 21 })");
        QTest::newRow("PanelHeader") << QByteArray(R"(PanelHeader { width: 400; text: "x"; font.pixelSize: 21 })");
        QTest::newRow("InlineMessage") << QByteArray(R"(InlineMessage { width: 400; text: "x"; font.pixelSize: 21 })");
    }

    void theTextOfAComponentScales()
    {
        QFETCH(QByteArray, component);
        QmlScene scene;
        QVERIFY(scene.load("import QtQuick\nimport Phosphor.Design\nWindow { width: 420; height: 200\n" + component
                           + "\n}"));
        QList<QQuickItem*> items{scene.window()->contentItem()};
        int found = 0;
        while (!items.isEmpty()) {
            QQuickItem* item = items.takeFirst();
            items.append(item->childItems());
            if (item->property("text").toString() == QLatin1String("x") && item->inherits("QQuickText")) {
                QCOMPARE(item->property("font").value<QFont>().pixelSize(), 21);
                ++found;
            }
        }
        QCOMPARE(found, 1);
    }
};

QTEST_MAIN(TestUserSettings)

#include "test_user_settings.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The band of an indeterminate ProgressBar rests with reduced motion.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)

class TestProgressBar : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theBandRestsWithReducedMotion()
    {
        QmlScene scene;
        QVERIFY(scene.load(R"(
            import QtQuick
            import Phosphor.Design
            import Phosphor.Style as Style
            Window {
                property bool reduced: false
                width: 200
                height: 40
                Binding { target: Motion; property: "reduced"; value: reduced }
                Style.ProgressBar { objectName: "bar"; width: 160; indeterminate: true }
            }
        )"));
        auto* bar = scene.window()->findChild<QQuickItem*>(QStringLiteral("bar"));
        QVERIFY(bar);
        QObject* motion = nullptr;
        const auto children = bar->findChildren<QObject*>();
        for (QObject* child : children) {
            if (child->inherits("QQuickSequentialAnimation")) {
                motion = child;
            }
        }
        QVERIFY(motion);
        QVERIFY(motion->property("running").toBool());
        QVERIFY(scene.window()->setProperty("reduced", true));
        QVERIFY(!motion->property("running").toBool());
        QVERIFY(scene.window()->setProperty("reduced", false));
    }
};

QTEST_MAIN(TestProgressBar)

#include "test_progress_bar.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Theme loads from the source files of the module with only Qt, as the
// storybook loads it. This program does not link the module, so the one C++
// type of the module is not there. Theme then gives no warning and keeps its
// own colors, also with a shell socket present.

#include "QmlScene.h"

#include <QColor>
#include <QLocalServer>
#include <QScopeGuard>
#include <QTemporaryDir>

namespace {

const QByteArray kScene = QByteArrayLiteral(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 200
    height: 120
    readonly property bool followDesktop: Theme.followDesktop
    readonly property bool desktopActive: Theme.desktopActive
    readonly property bool dark: Theme.dark
    readonly property color accent: Theme.accent
    readonly property color brandBlue: Theme.blue
    readonly property color surface: Theme.surface
}
)");

} // namespace

class TestThemeSource : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void theThemeLoadsFromSourceWithoutTheDesktopType()
    {
        // A socket at the path, so that a reader would have something to open.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("phosphor-appearance.sock"));
        // The socket of the test isolation comes back at the end.
        const QByteArray isolated = qgetenv("PHOSPHOR_APPEARANCE_SOCKET");
        const bool hadIsolated = qEnvironmentVariableIsSet("PHOSPHOR_APPEARANCE_SOCKET");
        const auto restore = qScopeGuard([&] {
            if (hadIsolated) {
                qputenv("PHOSPHOR_APPEARANCE_SOCKET", isolated);
            } else {
                qunsetenv("PHOSPHOR_APPEARANCE_SOCKET");
            }
        });
        qputenv("PHOSPHOR_APPEARANCE_SOCKET", path.toUtf8());
        QLocalServer server;
        QVERIFY(server.listen(path));

        // Every warning fails the test, not only one with a file position.
        QTest::failOnWarning();
        QmlScene scene;
        scene.engine().addImportPath(QStringLiteral(PHOSPHOR_DESIGN_QML_SOURCE_DIR));
        QVERIFY(scene.load(kScene));
        QTest::qWait(150);
        QVERIFY(scene.root()->property("followDesktop").toBool());
        QVERIFY(!scene.root()->property("desktopActive").toBool());
        QVERIFY(scene.root()->property("dark").toBool());
        QCOMPARE(scene.root()->property("accent").value<QColor>(), scene.root()->property("brandBlue").value<QColor>());
        QVERIFY(!server.hasPendingConnections());
    }

    /// ReturnKey is not there either. A button then takes Space, and Return goes on.
    void aButtonLoadsFromSourceWithoutReturnKey()
    {
        QTest::failOnWarning();
        QmlScene scene;
        scene.engine().addImportPath(QStringLiteral(PHOSPHOR_DESIGN_QML_SOURCE_DIR));
        QVERIFY(scene.load(R"QML(
import QtQuick
import Phosphor.Design

Window {
    width: 200
    height: 120

    property int count: 0
    property int behind: 0

    Item {
        Keys.onReturnPressed: Window.window.behind += 1

        PushButton {
            objectName: "target"
            text: "a"
            onClicked: Window.window.count += 1
        }
    }
}
)QML"));
        scene.item(QStringLiteral("target"))->forceActiveFocus(Qt::TabFocusReason);
        scene.key(Qt::Key_Space);
        QCOMPARE(scene.value("count").toInt(), 1);
        scene.key(Qt::Key_Return);
        QCOMPARE(scene.value("count").toInt(), 1);
        QCOMPARE(scene.value("behind").toInt(), 1);
    }
};

QTEST_MAIN(TestThemeSource)
#include "test_theme_source.moc"

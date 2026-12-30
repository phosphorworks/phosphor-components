// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ConfigFilesList shows error InlineMessage banners for files with hasError,
// lists each file in a SettingRow with its path in Metrics.fontMono, and emits
// openFileRequested when an Open file button is activated.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const QByteArray kScene = R"QML(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 720
    height: 520

    property string monoFont: Metrics.fontMono
    property var files: [
        {
            ownerId: "compositor",
            ownerName: "Compositor",
            filePath: "/home/user/.config/phosphor/compositor.toml",
            error: "Line 42 is not valid. Using last valid values.",
            hasError: true,
            canOpen: true
        },
        {
            ownerId: "shell",
            ownerName: "Desktop shell",
            filePath: "/home/user/.config/phosphor/shell.toml",
            error: "",
            hasError: false,
            canOpen: true
        },
        {
            ownerId: "locked",
            ownerName: "System defaults",
            filePath: "/etc/phosphor/defaults.toml",
            error: "",
            hasError: false,
            canOpen: false
        }
    ]
    property var openedPaths: []

    ConfigFilesList {
        id: list

        objectName: "filesList"
        x: 20
        y: 20
        width: 640
        files: win.files
        onOpenFileRequested: path => {
            win.openedPaths = win.openedPaths.concat([path]);
        }
    }
}
)QML";

} // namespace

class TestConfigFilesList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void errorBannersAndFileRows()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        s.settle();

        // Only the entry with hasError gets an error banner.
        QQuickItem* banner = s.item(QStringLiteral("errorBanner_compositor"));
        QVERIFY(banner && banner->isVisible());
        QCOMPARE(banner->property("kind").toString(), QStringLiteral("error"));
        QCOMPARE(s.item(QStringLiteral("errorBanner_shell")), nullptr);
        QCOMPARE(s.item(QStringLiteral("errorBanner_locked")), nullptr);

        // Clicking Open file on the banner emits openFileRequested.
        QQuickItem* bannerOpen = s.item(QStringLiteral("errorOpenButton_compositor"));
        QVERIFY(bannerOpen && bannerOpen->isVisible());
        s.click(bannerOpen);
        QCOMPARE(s.value("openedPaths").toList(),
                 QVariantList{QStringLiteral("/home/user/.config/phosphor/compositor.toml")});

        // Each owner has a SettingRow with mono font for its filePath.
        QQuickItem* shellRow = s.item(QStringLiteral("fileRow_shell"));
        QVERIFY(shellRow && shellRow->isVisible());
        const QString mono = s.value("monoFont").toString();
        bool foundMonoPath = false;
        for (QQuickItem* child : QmlScene::descendants(shellRow)) {
            if (child->inherits("QQuickText")
                && child->property("text").toString() == QLatin1String("/home/user/.config/phosphor/shell.toml")) {
                const QFont font = child->property("font").value<QFont>();
                QCOMPARE(font.family(), mono);
                foundMonoPath = true;
            }
        }
        QVERIFY(foundMonoPath);

        // Open button is visible when canOpen is true and hidden when false.
        QQuickItem* shellOpen = s.item(QStringLiteral("openButton_shell"));
        QQuickItem* lockedOpen = s.item(QStringLiteral("openButton_locked"));
        QVERIFY(shellOpen && shellOpen->isVisible());
        QVERIFY(lockedOpen && !lockedOpen->isVisible());

        s.click(shellOpen);
        QCOMPARE(s.value("openedPaths").toList(),
                 (QVariantList{QStringLiteral("/home/user/.config/phosphor/compositor.toml"),
                               QStringLiteral("/home/user/.config/phosphor/shell.toml")}));
    }

    void emptyStateWhenNoFiles()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVERIFY(s.root()->setProperty("files", QVariantList{}));
        s.settle();

        QQuickItem* banners = s.item(QStringLiteral("errorBanners"));
        QQuickItem* empty = s.item(QStringLiteral("emptyFilesState"));
        QVERIFY(banners && !banners->isVisible());
        QVERIFY(empty && empty->isVisible());
    }
};

QTEST_MAIN(TestConfigFilesList)
#include "test_config_files_list.moc"

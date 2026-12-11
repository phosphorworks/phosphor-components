// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// PathList shows the icon of each path, its chip and the target of a link,
// and the row that tells the number of the other paths and asks for them.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestPathList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void pathList()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 520
    height: 300

    property int all: 0

    PathList {
        objectName: "list"
        width: 480
        more: 10
        model: [
            { path: "/home/sam/site/index.html", chip: "Replaces a file", chipTone: "warning" },
            { path: "/home/sam/.config/", folder: true },
            { path: "/home/sam/site/media/intro.webm", target: "/mnt/data/media/intro.webm" }
        ]
        onShowAll: win.all++
    }
}
)"));
        QQuickItem* list = s.item(QStringLiteral("list"));
        QVERIFY(list);
        QStringList icons;
        for (QQuickItem* icon : QmlScene::withProperty(list, "size")) {
            if (icon->property("name").isValid() && !icon->property("iconName").isValid()) {
                icons << icon->property("name").toString();
            }
        }
        QCOMPARE(icons,
                 (QStringList{QStringLiteral("file"), QStringLiteral("folder"), QStringLiteral("file"),
                              QStringLiteral("arrowRight")}));

        QStringList chips;
        for (QQuickItem* chip : QmlScene::withProperty(list, "tone")) {
            chips << chip->property("text").toString();
        }
        QCOMPARE(chips, QStringList{QStringLiteral("Replaces a file")});

        // The last row tells the number of the other paths, in the words of the
        // owner.
        auto hasText = [list](const QString& text) {
            for (QQuickItem* item : QmlScene::descendants(list)) {
                if (item->property("text").toString() == text && item->isVisible()) {
                    return true;
                }
            }
            return false;
        };
        QVERIFY(hasText(QStringLiteral("10 more")));
        list->setProperty("moreText", QStringLiteral("10 more files"));
        QVERIFY(hasText(QStringLiteral("10 more files")));

        QQuickItem* showAll = s.item(QStringLiteral("showAll"));
        QVERIFY(showAll);
        QVERIFY(showAll->isVisible());
        s.click(showAll);
        QCOMPARE(s.value("all").toInt(), 1);
        list->setProperty("more", 0);
        QVERIFY(!showAll->isVisible());
    }
};

QTEST_MAIN(TestPathList)
#include "test_path_list.moc"

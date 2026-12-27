// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// `icon.name` of a control shows a symbol of the set of Phosphor.Design. A
// name that the set does not have still comes from the icon theme.

#include "QmlScene.h"

#include <QDir>
#include <QFile>
#include <QIcon>
#include <QImage>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

#include <algorithm>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {
const QByteArray scene = R"QML(
import QtQuick
import Phosphor.Design
import Phosphor.Style as Style

Window {
    width: 320
    height: 400

    Column {
        PushButton { objectName: "PushButton"; text: "Add"; icon.name: "plus" }
        Style.ToolButton { objectName: "ToolButton"; text: "Add"; icon.name: "plus" }
        Style.TabButton { objectName: "TabButton"; text: "Add"; icon.name: "plus" }
        Style.ItemDelegate { objectName: "ItemDelegate"; text: "Add"; icon.name: "plus" }
        Style.MenuItem { objectName: "MenuItem"; text: "Add"; icon.name: "plus" }
        PushButton { objectName: "themed"; text: "Add"; icon.name: "list-add" }
        PushButton { objectName: "plain"; text: "Add" }
        ControlIcon { objectName: "alone"; name: "list-add" }
    }
}
)QML";

// The names of the symbols that `control` shows. A symbol has a drawing.
QStringList symbolsOf(QQuickItem* control)
{
    QStringList out;
    for (QQuickItem* item : QmlScene::withProperty(control, "_glyph")) {
        const QVariant glyph = item->property("_glyph");
        if (glyph.isValid() && !glyph.isNull() && item->width() > 0) {
            out.append(item->property("name").toString());
        }
    }
    return out;
}
} // namespace

class TestControlIcon : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aNameOfTheSetShowsItsSymbol_data()
    {
        QTest::addColumn<QString>("control");
        for (const char* name : {"PushButton", "ToolButton", "TabButton", "ItemDelegate", "MenuItem"}) {
            QTest::newRow(name) << QString::fromLatin1(name);
        }
    }

    void aNameOfTheSetShowsItsSymbol()
    {
        QFETCH(QString, control);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* item = s.item(control);
        QVERIFY(item);
        QCOMPARE(symbolsOf(item), QStringList{QStringLiteral("plus")});
    }

    void aHiddenControlKeepsItsSize_data()
    {
        aNameOfTheSetShowsItsSymbol_data();
    }

    // A parent can set its own size before it shows.
    void aHiddenControlKeepsItsSize()
    {
        QFETCH(QString, control);
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* item = s.item(control);
        QVERIFY(item);
        // Longer than the minimum width of a row and of a menu item.
        item->setProperty("text", QStringLiteral("Add the folder with all of its files to the list of the project"));
        const QSizeF shown(item->implicitWidth(), item->implicitHeight());
        item->parentItem()->setVisible(false);
        s.settle();
        QCOMPARE(QSizeF(item->implicitWidth(), item->implicitHeight()), shown);
    }

    void aDifferentNameComesFromTheIconTheme()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* themed = s.item(QStringLiteral("themed"));
        QVERIFY(themed);
        QCOMPARE(symbolsOf(themed), QStringList());
        // The image of Qt Quick Controls keeps the name, also when the theme of the machine does not have the icon.
        bool found = false;
        for (QQuickItem* item : QmlScene::withProperty(themed, "name")) {
            found = found
                || (item->inherits("QQuickImage") && item->property("name").toString() == QLatin1String("list-add"));
        }
        QVERIFY(found);
    }

    void aButtonWithNoIconHasNoGap()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* plain = s.item(QStringLiteral("plain"));
        QQuickItem* icon = s.item(QStringLiteral("PushButton"));
        QVERIFY(plain && icon);
        QCOMPARE(symbolsOf(plain), QStringList());
        QVERIFY(icon->implicitWidth() > plain->implicitWidth());
    }

    // Each image asks the icon theme of the platform, also with no name, and that can take milliseconds.
    void onlyAnIconOfTheThemeMakesAnImage()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        const auto images = [](QQuickItem* control) {
            const QList<QQuickItem*> items = QmlScene::descendants(control);
            return std::count_if(items.cbegin(), items.cend(), [](const QQuickItem* item) {
                return item->inherits("QQuickImage");
            });
        };
        for (const char* name : {"PushButton", "ToolButton", "TabButton", "ItemDelegate", "MenuItem", "plain"}) {
            QQuickItem* control = s.item(QString::fromLatin1(name));
            QVERIFY(control);
            QCOMPARE(images(control), 0);
        }
        QQuickItem* themed = s.item(QStringLiteral("themed"));
        QVERIFY(themed);
        QCOMPARE(images(themed), 1);
        // The icon can change while the control shows.
        QVERIFY(QQmlProperty::write(themed, QStringLiteral("icon.name"), QStringLiteral("plus")));
        QCOMPARE(images(themed), 0);
        QCOMPARE(symbolsOf(themed), QStringList{QStringLiteral("plus")});
        QVERIFY(QQmlProperty::write(themed, QStringLiteral("icon.name"), QStringLiteral("list-add")));
        QCOMPARE(images(themed), 1);
        QCOMPARE(symbolsOf(themed), QStringList());
    }

    // An icon by itself has no size when it shows nothing, also after it showed an image.
    void anIconWithNoNameHasNoSize()
    {
        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* alone = s.item(QStringLiteral("alone"));
        QVERIFY(alone);
        // A file, because a machine can have no icon theme.
        QTemporaryDir dir;
        QImage red(16, 16, QImage::Format_ARGB32);
        red.fill(Qt::red);
        const QString path = dir.filePath(QStringLiteral("file.png"));
        QVERIFY(red.save(path));
        QVERIFY(alone->setProperty("name", QString()));
        QVERIFY(alone->setProperty("source", QUrl::fromLocalFile(path)));
        QCOMPARE(QSizeF(alone->implicitWidth(), alone->implicitHeight()), QSizeF(16, 16));
        QVERIFY(alone->setProperty("source", QUrl()));
        QCOMPARE(QSizeF(alone->implicitWidth(), alone->implicitHeight()), QSizeF(0, 0));
    }

    void theIconChangesAtRunTime_data()
    {
        aNameOfTheSetShowsItsSymbol_data();
    }

    // Between a symbol, an icon of the theme, a file and no icon, and back. The new icon has its size and its place at
    // once, so no frame shows the control with another layout.
    void theIconChangesAtRunTime()
    {
        QFETCH(QString, control);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // An icon theme with one icon, because a machine can have none.
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("test/16x16")));
        QImage red(16, 16, QImage::Format_ARGB32);
        red.fill(Qt::red);
        QVERIFY(red.save(dir.filePath(QStringLiteral("test/16x16/test-icon.png"))));
        const QString path = dir.filePath(QStringLiteral("file.png"));
        QVERIFY(red.save(path));
        QFile index(dir.filePath(QStringLiteral("test/index.theme")));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Icon Theme]\nName=test\nComment=test\nDirectories=16x16\n\n[16x16]\nSize=16\nType=Fixed\n");
        index.close();
        const QStringList oldPaths = QIcon::themeSearchPaths();
        const QString oldName = QIcon::themeName();
        const auto restore = qScopeGuard([&] {
            QIcon::setThemeSearchPaths(oldPaths);
            QIcon::setThemeName(oldName);
        });
        QIcon::setThemeSearchPaths({dir.path()});
        QIcon::setThemeName(QStringLiteral("test"));

        QmlScene s;
        QVERIFY(s.load(scene));
        QQuickItem* item = s.item(control);
        QVERIFY(item);
        QVERIFY(QTest::qWaitForWindowExposed(s.window()));
        const auto set = [item](const char* name, const QUrl& source) {
            return QQmlProperty::write(item, QStringLiteral("icon.source"), source)
                && QQmlProperty::write(item, QStringLiteral("icon.name"), QString::fromLatin1(name));
        };
        // The size of the control, and the size and the place of each icon and text that shows.
        const auto layout = [item] {
            QStringList out{QStringLiteral("%1x%2").arg(item->implicitWidth()).arg(item->implicitHeight())};
            for (const QQuickItem* part : QmlScene::descendants(item)) {
                const bool isIcon = part->inherits("QQuickImage") || part->property("_glyph").isValid();
                const bool isLabel = part->inherits("QQuickText");
                if (!part->isVisible() || part->width() <= 0 || (!isIcon && !isLabel)) {
                    continue;
                }
                const QRectF at = part->mapRectToItem(item, part->boundingRect());
                out.append(QStringLiteral("%1 %2,%3 %4x%5")
                               .arg(isIcon ? QStringLiteral("icon") : QStringLiteral("label"))
                               .arg(at.x())
                               .arg(at.y())
                               .arg(at.width())
                               .arg(at.height()));
            }
            out.sort();
            return out;
        };
        const auto frame = [&s] {
            return !s.window()->grabWindow().isNull();
        };
        const auto imageName = [item] {
            QStringList out;
            for (const QQuickItem* part : QmlScene::descendants(item)) {
                if (part->inherits("QQuickImage") && part->isVisible() && part->width() > 0) {
                    // For an icon of the theme, the source is the file that the theme gives.
                    out.append(
                        QStringLiteral("%1 from %2")
                            .arg(part->property("name").toString(), part->property("source").toUrl().fileName()));
                }
            }
            return out;
        };
        QVERIFY(frame());
        const QStringList symbol = layout();
        QCOMPARE(symbol.filter(QStringLiteral("icon")).size(), 1);
        const auto backToSymbol = [&] {
            QVERIFY(set("plus", {}));
            QCOMPARE(layout(), symbol);
            QVERIFY(imageName().isEmpty());
            QVERIFY(frame());
            QCOMPARE(layout(), symbol);
        };
        QStringList first;
        for (int round = 0; round < 2; ++round) {
            QVERIFY(set("test-icon", {}));
            QCOMPARE(layout(), symbol);
            QVERIFY(frame());
            QCOMPARE(layout(), symbol);
            QCOMPARE(imageName(), QStringList{QStringLiteral("test-icon from test-icon.png")});
            QCOMPARE(symbolsOf(item), QStringList());

            // In one round, the same image changes from the icon of the theme to the file.
            if (round == 0) {
                backToSymbol();
            }
            QVERIFY(set("", QUrl::fromLocalFile(path)));
            QCOMPARE(layout(), symbol);
            QVERIFY(frame());
            QCOMPARE(layout(), symbol);
            QCOMPARE(imageName(), QStringList{QStringLiteral(" from file.png")});
            QCOMPARE(symbolsOf(item), QStringList());

            backToSymbol();
            QVERIFY(set("test-icon", {}));
            QVERIFY(set("", {}));
            // Without the icon, the Grid puts the label at its new place just before the frame.
            QVERIFY(frame());
            const QStringList none = layout();
            QVERIFY(none.filter(QStringLiteral("icon")).isEmpty());
            QVERIFY(none != symbol);
            if (round == 0) {
                first = none;
            }
            QCOMPARE(none, first);

            // The icon takes its place before the frame, as above.
            QVERIFY(set("plus", {}));
            QCOMPARE(symbolsOf(item), QStringList{QStringLiteral("plus")});
            QVERIFY(frame());
            QCOMPARE(layout(), symbol);
            QVERIFY(imageName().isEmpty());
        }
    }
};

QTEST_MAIN(TestControlIcon)
#include "test_control_icon.moc"

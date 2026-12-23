// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// `icon.name` of a control shows a symbol of the set of Phosphor.Design. A
// name that the set does not have still comes from the icon theme.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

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
};

QTEST_MAIN(TestControlIcon)
#include "test_control_icon.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// MenuItem shows an icon of the set at its start and the keys of its action
// as keycaps at its end. The text starts after the icon, and it ends before
// the keys. The keys end before the check of a checkable item. A screen
// reader gets the keys as the description. An item with `iconSpace` keeps the
// space of the icon. In a right-to-left language, the icon is at the right.

#include "QmlScene.h"

#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestMenuItem : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void iconAndKeys()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 320
    height: 200
    readonly property string description: copy.Accessible.description

    Column {
        width: 300

        Style.MenuItem {
            id: plain
            objectName: "plain"
            width: parent.width
            text: "Paste"
        }
        Style.MenuItem {
            id: copy
            objectName: "copy"
            width: parent.width
            text: "Copy"
            iconName: "copy"
            keys: ["Ctrl", "Shift", "C"]
        }
        Style.MenuItem {
            objectName: "spaced"
            width: parent.width
            text: "Open the file"
            iconSpace: true
        }
        Style.MenuItem {
            objectName: "checked"
            width: parent.width
            text: "Read only"
            iconName: "lock"
            keys: ["Ctrl", "R"]
            checkable: true
            checked: true
        }
    }
}
)"));
        QQuickItem* plain = s.item(QStringLiteral("plain"));
        QQuickItem* copy = s.item(QStringLiteral("copy"));
        QQuickItem* checked = s.item(QStringLiteral("checked"));
        QQuickItem* spaced = s.item(QStringLiteral("spaced"));
        QVERIFY(plain && copy && checked && spaced);

        // The text of an item with an icon starts after the icon.
        QVERIFY(copy->property("leftPadding").toReal() > plain->property("leftPadding").toReal() + 16);
        // An item with `iconSpace` and no icon starts its text there too.
        QCOMPARE(spaced->property("leftPadding").toReal(), copy->property("leftPadding").toReal());

        // One keycap for each key, inside the item, after the text.
        QStringList caps;
        qreal capsLeft = copy->width();
        qreal capsRight = 0;
        // A Keycap is the item with `lit`.
        for (QQuickItem* cap : QmlScene::withProperty(copy, "lit")) {
            caps << cap->property("text").toString();
            const QPointF at = cap->mapToItem(copy, QPointF());
            capsLeft = std::min(capsLeft, at.x());
            capsRight = std::max(capsRight, at.x() + cap->width());
        }
        QCOMPARE(caps, (QStringList{QStringLiteral("Ctrl"), QStringLiteral("Shift"), QStringLiteral("C")}));
        QVERIFY(capsRight <= copy->width());
        QVERIFY(capsLeft >= copy->width() - copy->property("rightPadding").toReal());
        QCOMPARE(s.value("description").toString(), QStringLiteral("Ctrl+Shift+C"));

        // The keys of a checkable item end before its check.
        auto* indicator = checked->property("indicator").value<QQuickItem*>();
        QVERIFY(indicator);
        const auto checkedCaps = QmlScene::withProperty(checked, "lit");
        QCOMPARE(checkedCaps.size(), 2);
        for (QQuickItem* cap : checkedCaps) {
            QVERIFY(cap->mapToItem(checked, QPointF(cap->width(), 0)).x() <= indicator->x());
        }
    }

    void rightToLeft()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 320
    height: 100
    LayoutMirroring.enabled: true
    LayoutMirroring.childrenInherit: true

    Style.MenuItem {
        objectName: "copy"
        width: 300
        text: "Copy"
        iconName: "copy"
        keys: ["Ctrl", "C"]
    }
}
)"));
        QQuickItem* copy = s.item(QStringLiteral("copy"));
        QVERIFY(copy);
        QVERIFY(copy->property("mirrored").toBool());
        s.settle();
        // The start is at the right: the icon there, and the keys at the left.
        QQuickItem* icon = nullptr;
        for (QQuickItem* item : QmlScene::withProperty(copy, "name")) {
            if (item->property("name").toString() == QLatin1String("copy")) {
                icon = item;
            }
        }
        QVERIFY(icon);
        QVERIFY(icon->mapToItem(copy, QPointF()).x() > copy->width() / 2);
        const auto caps = QmlScene::withProperty(copy, "lit");
        QCOMPARE(caps.size(), 2);
        for (QQuickItem* cap : caps) {
            QVERIFY(cap->mapToItem(copy, QPointF(cap->width(), 0)).x() < copy->width() / 2);
        }
    }
};

QTEST_MAIN(TestMenuItem)
#include "test_menu_item.moc"

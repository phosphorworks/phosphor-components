// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// MenuItem shows an icon of the set at its start and the keys of its action
// as keycaps at its end. The text starts after the icon, and it ends before
// the keys. The keys end before the check of a checkable item. A screen
// reader gets the keys as the description. An item with `iconSpace` keeps the
// space of the icon. In a right-to-left language, the icon is at the right.

#include "QmlScene.h"

#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

class TestMenuItem : public QObject
{
    Q_OBJECT

private:
    // The entry of an open menu with this text.
    static QQuickItem* entry(const QmlScene& s, const QString& text)
    {
        const QList<QObject*> popups = s.openPopups();
        for (QObject* popup : popups) {
            for (QQuickItem* item :
                 QmlScene::withProperty(popup->property("contentItem").value<QQuickItem*>(), "iconSpace")) {
                if (item->property("text").toString() == text) {
                    return item;
                }
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    // One click outside closes a menu and its open submenu.
    void aClickOutsideASubmenu()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 700
    height: 500

    Style.Menu {
        objectName: "menu"
        x: 20
        y: 20
        visible: true

        Style.MenuItem { text: "Friends" }
        Style.Menu {
            title: "Status"

            Style.MenuItem { text: "Online" }
        }
    }
}
)"));
        QTRY_VERIFY(entry(s, QStringLiteral("Status")));
        s.click(entry(s, QStringLiteral("Status")));
        QTRY_COMPARE(s.openPopups().size(), 2);
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(660, 460));
        QTRY_VERIFY(s.openPopups().isEmpty());
    }

    // The number in a SpinBox has the menu of a text field.
    void menuOfASpinBox()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 480
    height: 500

    Style.SpinBox {
        objectName: "box"
        to: 100
        value: 7
    }
    Style.TextField {
        objectName: "other"
        y: 440
    }
}
)"));
        QQuickItem* box = s.item(QStringLiteral("box"));
        QVERIFY(box);
        auto* input = box->property("contentItem").value<QQuickItem*>();
        QVERIFY(input);
        QGuiApplication::clipboard()->clear();
        input->forceActiveFocus();
        QMetaObject::invokeMethod(input, "selectAll");
        s.key(Qt::Key_1);
        s.key(Qt::Key_2);
        QMetaObject::invokeMethod(input, "selectAll");
        s.click(input, Qt::RightButton);
        QTRY_VERIFY(entry(s, QStringLiteral("Copy")));
        QVERIFY(entry(s, QStringLiteral("Copy"))->isEnabled());
        s.click(entry(s, QStringLiteral("Copy")));
        QTRY_COMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("12"));
        QCOMPARE(box->property("value").toInt(), 12);

        // A click on another item directly after Paste.
        QTRY_VERIFY(s.openPopups().isEmpty());
        QGuiApplication::clipboard()->setText(QStringLiteral("42"));
        QMetaObject::invokeMethod(input, "selectAll");
        s.click(input, Qt::RightButton);
        QTRY_VERIFY(entry(s, QStringLiteral("Paste")));
        QObject* menu = s.openPopups().value(0);
        QVERIFY(menu);
        s.click(entry(s, QStringLiteral("Paste")));
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, s.center(s.item(QStringLiteral("other"))));
        QTRY_VERIFY(!menu->property("visible").toBool());
        QCOMPARE(box->property("value").toInt(), 42);
    }

    // A SpinBox puts a number into an empty text when it loses the focus, also to its menu.
    void menuOfAnEmptySpinBox()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Style as Style

Window {
    width: 480
    height: 500

    Style.SpinBox {
        objectName: "box"
        from: 2
        to: 256
        value: 7
    }
    Style.TextField {
        objectName: "other"
        y: 440
    }
}
)"));
        QQuickItem* box = s.item(QStringLiteral("box"));
        QQuickItem* other = s.item(QStringLiteral("other"));
        QVERIFY(box && other);
        auto* input = box->property("contentItem").value<QQuickItem*>();
        QVERIFY(input);
        QGuiApplication::clipboard()->setText(QStringLiteral("50"));
        const auto clear = [&s, input] {
            input->forceActiveFocus();
            QMetaObject::invokeMethod(input, "selectAll");
            s.key(Qt::Key_Delete);
            QCOMPARE(input->property("text").toString(), QString());
        };
        clear();
        s.click(input, Qt::RightButton);
        QTRY_VERIFY(entry(s, QStringLiteral("Paste")));
        QCOMPARE(input->property("text").toString(), QString());
        s.click(entry(s, QStringLiteral("Paste")));
        QTRY_VERIFY(s.openPopups().isEmpty());
        QCOMPARE(input->property("text").toString(), QStringLiteral("50"));
        other->forceActiveFocus();
        QCOMPARE(box->property("value").toInt(), 50);

        // With no action, the box shows its number again when the user leaves it.
        clear();
        s.click(input, Qt::RightButton);
        QTRY_VERIFY(entry(s, QStringLiteral("Paste")));
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(s.openPopups().isEmpty());
        other->forceActiveFocus();
        QCOMPARE(input->property("text").toString(), QString::number(box->property("value").toInt()));
        // The text still follows the value.
        box->setProperty("value", 9);
        QCOMPARE(input->property("text").toString(), QStringLiteral("9"));
    }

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

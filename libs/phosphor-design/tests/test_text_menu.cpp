// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The right button opens the menu of a text field. Each action works on the
// field and tells the field that the user changed the text. A password does not
// go to the clipboard. No entry is cut, and the menu has the rows of a
// ContextMenu.

#include "QmlScene.h"

#include <QtGui/QClipboard>
#include <QtGui/QColor>
#include <QtGui/QContextMenuEvent>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 480
    height: 700
    property int edits: 0
    property alias secret: input.echoMode
    property real textScale: 1

    Binding {
        target: Metrics
        property: "textScale"
        value: win.textScale
    }

    InputField {
        id: input

        objectName: "input"
        x: 20
        y: 20
        width: 280
        text: "phosphor"
        onTextEdited: win.edits++
    }
    SearchField {
        objectName: "search"
        x: 20
        y: 80
        text: "phosphor"
        onTextEdited: win.edits++
    }
    ContextMenu {
        objectName: "context"
        y: 300
        width: 480
        height: 400
        shown: false
        items: [
            { label: "Undo", shortcut: "Ctrl+Z" },
            { label: "Redo", shortcut: "Ctrl+Shift+Z" },
            { separator: true },
            { label: "Select all", shortcut: "Ctrl+A" }
        ]
    }
}
)";

const char* const kPicker = R"(
import QtQuick
import Phosphor.Design

Window {
    width: 480
    height: 800

    property int edits: 0

    ColorPicker {
        objectName: "picker"
        color: "#336699"
        onEdited: edits++
    }
    InputField {
        objectName: "other"
        y: 700
        width: 200
    }
})";

// The entries of the open menu by their text.
QHash<QString, QQuickItem*> entries(const QmlScene& s)
{
    QHash<QString, QQuickItem*> out;
    const QList<QObject*> popups = s.openPopups();
    for (QObject* popup : popups) {
        for (QQuickItem* entry :
             QmlScene::withProperty(popup->property("contentItem").value<QQuickItem*>(), "iconSpace")) {
            out.insert(entry->property("text").toString(), entry);
        }
    }
    return out;
}

} // namespace

class TestTextMenu : public QObject
{
    Q_OBJECT

private:
    static void openMenu(const QmlScene& s, QQuickItem* field)
    {
        s.click(field, Qt::RightButton);
        QTRY_COMPARE(entries(s).size(), 7);
    }

    // The middle of the text cursor in the field, in whole pixels as Qt gives it.
    static QPointF cursorPlace(QQuickItem* field)
    {
        const QPoint scene = field->mapToScene(field->property("cursorRectangle").toRectF().center()).toPoint();
        return field->mapFromScene(scene).toPoint();
    }

    static void choose(const QmlScene& s, QQuickItem* field, const QString& action)
    {
        openMenu(s, field);
        QQuickItem* entry = entries(s).value(action);
        QVERIFY2(entry, qPrintable(action));
        QVERIFY2(entry->isEnabled(), qPrintable(action));
        s.click(entry);
        QTRY_VERIFY(s.openPopups().isEmpty());
    }

    static QStringList enabled(const QmlScene& s)
    {
        QStringList out;
        const auto all = entries(s);
        for (const QString& name :
             {QStringLiteral("Undo"), QStringLiteral("Redo"), QStringLiteral("Cut"), QStringLiteral("Copy"),
              QStringLiteral("Paste"), QStringLiteral("Delete"), QStringLiteral("Select all")}) {
            if (all.value(name) && all.value(name)->isEnabled()) {
                out << name;
            }
        }
        return out;
    }

private Q_SLOTS:
    void init()
    {
        QGuiApplication::clipboard()->clear();
    }

    void actions_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("InputField") << QStringLiteral("input");
        QTest::newRow("SearchField") << QStringLiteral("search");
    }

    void actions()
    {
        QFETCH(QString, name);
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(name);
        QVERIFY(field);
        field->forceActiveFocus();
        const auto text = [field] {
            return field->property("text").toString();
        };
        const auto edits = [&s] {
            return s.value("edits").toInt();
        };

        choose(s, field, QStringLiteral("Select all"));
        QCOMPARE(field->property("selectedText").toString(), QStringLiteral("phosphor"));
        QCOMPARE(edits(), 0);

        // The selection stays while the menu is open, and the field has the keys again after it.
        choose(s, field, QStringLiteral("Copy"));
        QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("phosphor"));
        QCOMPARE(field->property("selectedText").toString(), QStringLiteral("phosphor"));
        QTRY_VERIFY(field->hasActiveFocus());

        choose(s, field, QStringLiteral("Cut"));
        QCOMPARE(text(), QString());
        QCOMPARE(edits(), 1);
        choose(s, field, QStringLiteral("Undo"));
        QCOMPARE(text(), QStringLiteral("phosphor"));
        QCOMPARE(edits(), 2);
        choose(s, field, QStringLiteral("Redo"));
        QCOMPARE(text(), QString());
        QCOMPARE(edits(), 3);
        choose(s, field, QStringLiteral("Paste"));
        QCOMPARE(text(), QStringLiteral("phosphor"));
        QCOMPARE(edits(), 4);
        choose(s, field, QStringLiteral("Select all"));
        choose(s, field, QStringLiteral("Delete"));
        QCOMPARE(text(), QString());
        QCOMPARE(edits(), 5);
    }

    void stateOfTheField()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);

        openMenu(s, field);
        QCOMPARE(enabled(s), QStringList{QStringLiteral("Select all")});
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(s.openPopups().isEmpty());

        QGuiApplication::clipboard()->setText(QStringLiteral("other text"));
        QMetaObject::invokeMethod(field, "selectAll");
        openMenu(s, field);
        QCOMPARE(enabled(s),
                 (QStringList{QStringLiteral("Cut"), QStringLiteral("Copy"), QStringLiteral("Paste"),
                              QStringLiteral("Delete"), QStringLiteral("Select all")}));

        // A password does not go to the clipboard.
        QVERIFY(field->setProperty("echoMode", 2));
        QCOMPARE(enabled(s),
                 (QStringList{QStringLiteral("Paste"), QStringLiteral("Delete"), QStringLiteral("Select all")}));
        QVERIFY(field->setProperty("echoMode", 0));

        // The field drops its selection when it becomes read-only.
        QVERIFY(field->setProperty("readOnly", true));
        QMetaObject::invokeMethod(field, "selectAll");
        QCOMPARE(enabled(s), (QStringList{QStringLiteral("Copy"), QStringLiteral("Select all")}));
    }

    // A right-click at another place opens the menu there, also with the old one open or directly after it.
    void aRightClickElsewhere_data()
    {
        QTest::addColumn<bool>("escape");
        QTest::addColumn<int>("first");
        QTest::addColumn<QPoint>("second");
        QTest::newRow("open") << false << 200 << QPoint(40, 20);
        QTest::newRow("closed") << true << 200 << QPoint(40, 20);
        QTest::newRow("closed below the pointer") << true << 60 << QPoint(200, 22);
    }

    void aRightClickElsewhere()
    {
        QFETCH(bool, escape);
        QFETCH(int, first);
        QFETCH(QPoint, second);
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        const auto rightClick = [&s, field](QPoint at) {
            QTest::mouseClick(s.window(), Qt::RightButton, {}, field->mapToScene(at).toPoint());
        };
        rightClick(QPoint(first, 20));
        QTRY_COMPARE(entries(s).size(), 7);
        QObject* menu = s.openPopups().value(0);
        QVERIFY(menu);
        QCOMPARE(menu->property("x").toReal(), qreal(first));
        if (escape) {
            s.key(Qt::Key_Escape);
        }
        rightClick(second);
        QTRY_VERIFY(menu->property("opened").toBool());
        QCOMPARE(QPointF(menu->property("x").toReal(), menu->property("y").toReal()), QPointF(second));
        // A click outside still closes it.
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(460, 680));
        QTRY_VERIFY(!menu->property("visible").toBool());
    }

    // Each right-click at another place moves the menu, not only the first one.
    void manyRightClicks()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        openMenu(s, field);
        QObject* menu = s.openPopups().value(0);
        QVERIFY(menu);
        s.click(entries(s).value(QStringLiteral("Select all")));
        QTRY_VERIFY(!menu->property("visible").toBool());
        // Each place is beside the old menu.
        for (const int x : {240, 180, 120, 60, 10}) {
            QTest::mouseClick(s.window(), Qt::RightButton, {}, field->mapToScene(QPointF(x, 20)).toPoint());
            QTRY_VERIFY(menu->property("opened").toBool());
            QTRY_COMPARE(menu->property("x").toReal(), qreal(x));
        }
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(460, 680));
        QTRY_VERIFY(s.openPopups().isEmpty());
    }

    // The value field writes its text again when the user leaves it, but not when the menu opens.
    void theFieldOfAColor()
    {
        QmlScene s;
        QVERIFY(s.load(kPicker));

        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        QQuickItem* field = QmlScene::withProperty(picker, "bad").value(0);
        QVERIFY(field);
        field->forceActiveFocus();
        QMetaObject::invokeMethod(field, "selectAll");
        for (const char key : {'f', 'f', '8', '8', '0', '0'}) {
            QTest::keyClick(s.window(), key);
        }
        QMetaObject::invokeMethod(field, "selectAll");
        openMenu(s, field);
        QCOMPARE(field->property("text").toString(), QStringLiteral("ff8800"));
        QCOMPARE(field->property("selectedText").toString(), QStringLiteral("ff8800"));
        QVERIFY(enabled(s).contains(QStringLiteral("Undo")));
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(s.openPopups().isEmpty());
        choose(s, field, QStringLiteral("Copy"));
        QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("ff8800"));
        QTRY_VERIFY(field->hasActiveFocus());
        s.item(QStringLiteral("other"))->forceActiveFocus();
        QCOMPARE(field->property("text").toString(), QStringLiteral("#FF8800"));
    }

    // A click on another item closes the menu and takes the focus. The field then takes the value that the user typed.
    void aColorAndAClickElsewhere_data()
    {
        QTest::addColumn<QByteArray>("typed");
        QTest::addColumn<bool>("bar");
        QTest::addColumn<bool>("withMenu");
        QTest::newRow("another field") << QByteArrayLiteral("ff8800") << false << true;
        QTest::newRow("a wrong value, another field") << QByteArrayLiteral("ff88") << false << true;
        QTest::newRow("the bar of the hue") << QByteArrayLiteral("ff8800") << true << true;
        QTest::newRow("a wrong value, the bar of the hue") << QByteArrayLiteral("ff88") << true << true;
        QTest::newRow("a wrong value, no menu, the bar of the hue") << QByteArrayLiteral("ff88") << true << false;
    }

    void aColorAndAClickElsewhere()
    {
        QFETCH(QByteArray, typed);
        QFETCH(bool, bar);
        QFETCH(bool, withMenu);
        QmlScene s;
        QVERIFY(s.load(kPicker));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        QQuickItem* field = QmlScene::withProperty(picker, "bad").value(0);
        QQuickItem* other = bar ? QmlScene::withProperty(picker, "track").value(0) : s.item(QStringLiteral("other"));
        QVERIFY(field && other);
        field->forceActiveFocus();
        QMetaObject::invokeMethod(field, "selectAll");
        for (const char key : typed) {
            QTest::keyClick(s.window(), key);
        }
        if (withMenu) {
            openMenu(s, field);
        }
        QVERIFY(!field->property("bad").toBool());
        s.click(other);
        QTRY_VERIFY(s.openPopups().isEmpty());
        QVERIFY(other->hasActiveFocus());
        const QColor color = picker->property("color").value<QColor>();
        // A bar gives a color, and the field shows it also after a wrong value.
        const bool wrong = typed.size() != 6 && !bar;
        QCOMPARE(field->property("bad").toBool(), wrong);
        if (bar) {
            // The bar changes the hue of the typed color, which has the full saturation.
            QCOMPARE(qRound(color.hsvSaturationF() * 100), typed.size() == 6 ? 100 : 67);
            QVERIFY(color.rgb() != qRgb(0xff, 0x88, 0x00));
        } else {
            QCOMPARE(color.rgb(), wrong ? qRgb(0x33, 0x66, 0x99) : qRgb(0xff, 0x88, 0x00));
        }
        QCOMPARE(field->property("text").toString(), wrong ? QString::fromLatin1(typed) : color.name().toUpper());
    }

    // A right-click on a field with no focus gives it the focus, so an action of the menu is an edit as each other one.
    void aColorFromTheMenu_data()
    {
        QTest::addColumn<QString>("pasted");
        QTest::addColumn<bool>("clickElsewhere");
        QTest::addColumn<bool>("bad");
        QTest::addColumn<QString>("text");
        const QString before = QStringLiteral("#336699");
        QTest::newRow("no action") << QString() << false << false << before;
        QTest::newRow("a color") << QStringLiteral("00ff00") << false << false << QStringLiteral("#00FF00");
        QTest::newRow("a color, a quick click elsewhere")
            << QStringLiteral("00ff00") << true << false << QStringLiteral("#00FF00");
        QTest::newRow("a wrong value, a quick click elsewhere")
            << QStringLiteral("green") << true << true << QStringLiteral("green");
    }

    void aColorFromTheMenu()
    {
        QFETCH(QString, pasted);
        QFETCH(bool, clickElsewhere);
        QFETCH(bool, bad);
        QFETCH(QString, text);
        QmlScene s;
        QVERIFY(s.load(kPicker));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* other = s.item(QStringLiteral("other"));
        QVERIFY(picker && other);
        QQuickItem* field = QmlScene::withProperty(picker, "bad").value(0);
        QVERIFY(field);
        QGuiApplication::clipboard()->setText(pasted);
        QMetaObject::invokeMethod(field, "selectAll");
        openMenu(s, field);
        QObject* menu = s.openPopups().value(0);
        QVERIFY(menu);
        if (pasted.isEmpty()) {
            s.key(Qt::Key_Escape);
        } else {
            s.click(entries(s).value(QStringLiteral("Paste")));
        }
        if (clickElsewhere) {
            QTest::mouseClick(s.window(), Qt::LeftButton, {}, s.center(other));
        }
        QTRY_VERIFY(!menu->property("visible").toBool());
        QCOMPARE(field->hasActiveFocus(), !clickElsewhere);
        other->forceActiveFocus();
        QCOMPARE(field->property("bad").toBool(), bad);
        QCOMPARE(field->property("text").toString(), text);
        QCOMPARE(picker->property("color").value<QColor>(), bad ? QColor(0x33, 0x66, 0x99) : QColor(text));
        // The menu alone changes no color.
        QCOMPARE(s.value("edits").toInt(), text == QLatin1String("#00FF00") ? 1 : 0);
    }

    // The app changes the color while the field has the focus or its menu is open. The field shows it, and does not
    // put its old text back later.
    void aNewColorAndTheMenu()
    {
        QmlScene s;
        QVERIFY(s.load(kPicker));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        QQuickItem* field = QmlScene::withProperty(picker, "bad").value(0);
        QVERIFY(field);
        openMenu(s, field);
        picker->setProperty("color", QColor(Qt::red));
        QCOMPARE(field->property("text").toString(), QStringLiteral("#FF0000"));
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(s.openPopups().isEmpty());
        QVERIFY(field->hasActiveFocus());
        s.item(QStringLiteral("other"))->forceActiveFocus();
        QCOMPARE(picker->property("color").value<QColor>(), QColor(Qt::red));
        QCOMPARE(s.value("edits").toInt(), 0);
    }

    // The user presses a color for a while. The second time, the picker has this color already.
    void aWrongValueAndASlowClick()
    {
        QmlScene s;
        QVERIFY(s.load(kPicker));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        QQuickItem* field = QmlScene::withProperty(picker, "bad").value(0);
        QVERIFY(field);
        QQuickItem* swatch = nullptr;
        for (QQuickItem* item : QmlScene::withProperty(picker, "current")) {
            if (item->property("modelData").isValid() && !swatch) {
                swatch = item;
            }
        }
        QVERIFY(swatch);
        for (int press = 0; press < 2; ++press) {
            field->forceActiveFocus();
            QMetaObject::invokeMethod(field, "selectAll");
            for (const char key : {'f', 'f', '8', '8'}) {
                QTest::keyClick(s.window(), key);
            }
            openMenu(s, field);
            QTest::mousePress(s.window(), Qt::LeftButton, {}, s.center(swatch));
            QTRY_VERIFY(s.openPopups().isEmpty());
            QTest::mouseRelease(s.window(), Qt::LeftButton, {}, s.center(swatch));
            s.item(QStringLiteral("other"))->forceActiveFocus();
            const QColor color = picker->property("color").value<QColor>();
            QCOMPARE(color.rgb(), swatch->property("modelData").value<QColor>().rgb());
            QVERIFY(!field->property("bad").toBool());
            QCOMPARE(field->property("text").toString(), color.name().toUpper());
        }
    }

    // The app gives the focus to another item while the menu is open. That item keeps it, and the field takes the value
    // that the user typed.
    void aFocusFromTheApp()
    {
        QmlScene s;
        QVERIFY(s.load(kPicker));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QQuickItem* other = s.item(QStringLiteral("other"));
        QVERIFY(picker && other);
        QQuickItem* field = QmlScene::withProperty(picker, "bad").value(0);
        QVERIFY(field);
        field->forceActiveFocus();
        QMetaObject::invokeMethod(field, "selectAll");
        for (const char key : {'f', 'f', '8', '8', '0', '0'}) {
            QTest::keyClick(s.window(), key);
        }
        openMenu(s, field);
        other->forceActiveFocus();
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(460, 780));
        QTRY_VERIFY(s.openPopups().isEmpty());
        QVERIFY(other->hasActiveFocus());
        QCOMPARE(picker->property("color").value<QColor>().rgb(), qRgb(0xff, 0x88, 0x00));
        QCOMPARE(field->property("text").toString(), QStringLiteral("#FF8800"));
    }

    // The field is in a popup, and an item of the page had the focus before. After the menu, the field has it again.
    void aFieldInAPopup()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

T.ApplicationWindow {
    width: 600
    height: 800

    InputField {
        objectName: "page"
        width: 200
    }
    ColorButton {
        objectName: "button"
        y: 60
        text: "Border"
        color: "#336699"
    }
}
)"));
        QQuickItem* page = s.item(QStringLiteral("page"));
        QQuickItem* button = s.item(QStringLiteral("button"));
        QVERIFY(page && button);
        page->forceActiveFocus();
        s.click(button);
        QTRY_VERIFY(button->property("open").toBool());
        QQuickItem* field = QmlScene::withProperty(s.window()->contentItem(), "bad").value(0);
        QVERIFY(field);
        openMenu(s, field);
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(entries(s).isEmpty());
        QVERIFY(field->hasActiveFocus());
        QGuiApplication::clipboard()->setText(QStringLiteral("00ff00"));
        QMetaObject::invokeMethod(field, "selectAll");
        openMenu(s, field);
        s.click(entries(s).value(QStringLiteral("Paste")));
        QTRY_VERIFY(entries(s).isEmpty());
        QVERIFY(field->hasActiveFocus());
        QVERIFY(button->property("open").toBool());
        // The user is not finished yet.
        QCOMPARE(button->property("color").value<QColor>(), QColor(0x33, 0x66, 0x99));
        s.key(Qt::Key_Return);
        QCOMPARE(button->property("color").value<QColor>(), QColor(0x00, 0xff, 0x00));
    }

    // The popup of the field has no focus of its own, so Qt gives the focus to the page after the menu.
    void aFieldInAPlainPopup()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

T.ApplicationWindow {
    property alias popupOpen: popup.visible

    width: 600
    height: 500

    InputField {
        objectName: "page"
        width: 200
    }
    T.Popup {
        id: popup

        y: 60
        width: 300
        height: 60

        InputField {
            objectName: "input"
            width: 200
            text: "old"
        }
    }
}
)"));
        QQuickItem* page = s.item(QStringLiteral("page"));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(page && field);
        page->forceActiveFocus();
        s.root()->setProperty("popupOpen", true);
        QGuiApplication::clipboard()->setText(QStringLiteral("new"));
        openMenu(s, field);
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(entries(s).isEmpty());
        QVERIFY(field->hasActiveFocus());
        QMetaObject::invokeMethod(field, "selectAll");
        openMenu(s, field);
        s.click(entries(s).value(QStringLiteral("Paste")));
        QTRY_VERIFY(entries(s).isEmpty());
        QVERIFY(field->hasActiveFocus());
        QCOMPARE(field->property("text").toString(), QStringLiteral("new"));

        // The app hides the field. Qt gives the focus to the page, and the hidden field does not take it.
        openMenu(s, field);
        field->setVisible(false);
        QTRY_VERIFY(entries(s).isEmpty());
        QVERIFY(!field->hasActiveFocus());
        QVERIFY(page->hasActiveFocus());

        // The app closes the popup of the field.
        field->setVisible(true);
        openMenu(s, field);
        s.root()->setProperty("popupOpen", false);
        QTRY_VERIFY(s.openPopups().isEmpty());
        QVERIFY(!field->hasActiveFocus());
    }

    // The box with the cause of a wrong value is a popup too. It opened while another field had the focus.
    void aFieldWithItsErrorBox()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 480
    height: 500

    InputField {
        objectName: "input"
        width: 280
    }
    InputField {
        objectName: "other"
        y: 440
        width: 200
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QQuickItem* other = s.item(QStringLiteral("other"));
        QVERIFY(field && other);
        other->forceActiveFocus();
        field->setProperty("errorText", QStringLiteral("No such folder"));
        QTRY_COMPARE(s.openPopups().size(), 1);
        openMenu(s, field);
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(entries(s).isEmpty());
        QVERIFY(field->hasActiveFocus());
    }

    // The user leaves a field with a right-click on another one, and the app then changes that one.
    void aFieldThatFollowsAnother()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 480
    height: 500

    InputField {
        objectName: "input"
        width: 280
        text: "4"
        onEditingFinished: height.text = "8"
    }
    InputField {
        id: height

        objectName: "other"
        y: 100
        width: 200
        text: "3"
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QQuickItem* other = s.item(QStringLiteral("other"));
        QVERIFY(field && other);
        field->forceActiveFocus();
        openMenu(s, other);
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(entries(s).isEmpty());
        QCOMPARE(other->property("text").toString(), QStringLiteral("8"));
    }

    // The app hides the picker for a moment while the user types.
    void aHiddenPickerKeepsTheText()
    {
        QmlScene s;
        QVERIFY(s.load(kPicker));
        QQuickItem* picker = s.item(QStringLiteral("picker"));
        QVERIFY(picker);
        QQuickItem* field = QmlScene::withProperty(picker, "bad").value(0);
        QVERIFY(field);
        field->forceActiveFocus();
        QMetaObject::invokeMethod(field, "selectAll");
        s.key(Qt::Key_F);
        picker->setVisible(false);
        picker->setVisible(true);
        QCOMPARE(field->property("text").toString(), QStringLiteral("f"));
    }

    // A picker that opens again shows its color, and not the wrong value that the user left.
    void aWrongValueAndANewPopup()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 480
    height: 500

    ColorButton {
        objectName: "button"
        text: "Border"
        color: "#336699"
    }
}
)"));
        QQuickItem* button = s.item(QStringLiteral("button"));
        QVERIFY(button);
        s.click(button);
        QTRY_VERIFY(button->property("open").toBool());
        QQuickItem* field = QmlScene::withProperty(s.window()->contentItem(), "bad").value(0);
        QVERIFY(field);
        field->forceActiveFocus();
        QMetaObject::invokeMethod(field, "selectAll");
        s.key(Qt::Key_F);
        s.key(Qt::Key_Return);
        QVERIFY(field->property("bad").toBool());
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(!button->property("open").toBool());
        s.click(button);
        QTRY_VERIFY(button->property("open").toBool());
        QCOMPARE(field->property("text").toString(), QStringLiteral("#336699"));
        QVERIFY(!field->property("bad").toBool());
    }

    // The user pastes a text and clicks another item at once. The field tells that the user is finished with the new
    // text.
    void aQuickClickAfterPaste()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import Phosphor.Design

Window {
    width: 480
    height: 500
    property string finished: ""

    InputField {
        objectName: "input"
        width: 280
        text: "old"
        onEditingFinished: finished = text
    }
    InputField {
        objectName: "other"
        y: 440
        width: 200
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QQuickItem* other = s.item(QStringLiteral("other"));
        QVERIFY(field && other);
        QGuiApplication::clipboard()->setText(QStringLiteral("new"));
        QMetaObject::invokeMethod(field, "selectAll");
        openMenu(s, field);
        QObject* menu = s.openPopups().value(0);
        QVERIFY(menu);
        s.click(entries(s).value(QStringLiteral("Paste")));
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, s.center(other));
        QTRY_VERIFY(!menu->property("visible").toBool());
        QVERIFY(other->hasActiveFocus());
        QCOMPARE(s.value("finished").toString(), QStringLiteral("new"));
    }

    // The right button on the open menu itself does not move the menu.
    void aRightClickOnTheMenu()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        QTest::mouseClick(s.window(), Qt::RightButton, {}, field->mapToScene(QPointF(60, 20)).toPoint());
        QTRY_COMPARE(entries(s).size(), 7);
        QObject* menu = s.openPopups().value(0);
        for (const int y : {22, 34}) {
            QTest::mouseClick(s.window(), Qt::RightButton, {}, field->mapToScene(QPointF(200, y)).toPoint());
            QTest::qWait(50);
            QVERIFY(menu->property("opened").toBool());
            QCOMPARE(menu->property("x").toReal(), 60.0);
            QCOMPARE(menu->property("y").toReal(), 20.0);
        }
    }

    // The user holds the right button until the menu is open at the new place.
    void aLongRightPressElsewhere()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        const auto at = [field](int x) {
            return field->mapToScene(QPointF(x, 20)).toPoint();
        };
        QTest::mouseClick(s.window(), Qt::RightButton, {}, at(200));
        QTRY_COMPARE(entries(s).size(), 7);
        QObject* menu = s.openPopups().value(0);
        QTest::mousePress(s.window(), Qt::RightButton, {}, at(40));
        QTRY_COMPARE(menu->property("x").toReal(), 40.0);
        QVERIFY(menu->property("visible").toBool());
        QTest::mouseRelease(s.window(), Qt::RightButton, {}, at(40));
        QTRY_VERIFY(menu->property("opened").toBool());
        QCOMPARE(menu->property("x").toReal(), 40.0);
    }

    void theMenuKey()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        field->forceActiveFocus();
        const QPoint at = s.center(field);
        QContextMenuEvent event(QContextMenuEvent::Keyboard, at, s.window()->mapToGlobal(at));
        QCoreApplication::sendEvent(s.window(), &event);
        QTRY_COMPARE(entries(s).size(), 7);
        QObject* menu = s.openPopups().value(0);
        QCOMPARE(QPointF(menu->property("x").toReal(), menu->property("y").toReal()), cursorPlace(field));
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Return);
        QTRY_VERIFY(s.openPopups().isEmpty());
        QCOMPARE(field->property("selectedText").toString(), QStringLiteral("phosphor"));
    }

    // A popup covers the field. The user clicks a text in the popup, and not the field below it.
    void aFieldBelowAPopup()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

T.ApplicationWindow {
    property alias popupOpen: popup.visible

    width: 600
    height: 500

    InputField {
        objectName: "input"
        width: 300
        text: "phosphor"
    }
    T.Popup {
        id: popup

        width: 300
        height: 200
        focus: true
        contentItem: Text {
            text: "A text in the popup"
        }
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        s.root()->setProperty("popupOpen", true);
        QTRY_COMPARE(s.openPopups().size(), 1);
        s.click(field, Qt::RightButton);
        s.settle();
        // An entry is in the window from the start of the opening, before the popup counts as open.
        QVERIFY(QmlScene::withProperty(s.window()->contentItem(), "iconSpace").isEmpty());
        QCOMPARE(s.openPopups().size(), 1);
        QVERIFY(!field->hasActiveFocus());
        s.root()->setProperty("popupOpen", false);
        QTRY_VERIFY(s.openPopups().isEmpty());
        openMenu(s, field);
    }

    // An item below the field takes each press, as the area behind a panel does. A plain TextInput lets the right
    // button through.
    void aFieldAboveAMouseArea()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

Window {
    property int presses: 0

    width: 400
    height: 400

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: presses++
    }
    TextInput {
        id: input

        objectName: "input"
        width: 200
        height: 30
        text: "phosphor"
        T.ContextMenu.onRequested: position => menu.open(position)

        FieldMenu {
            id: menu

            editor: input
        }
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        openMenu(s, field);
        QCOMPARE(s.value("presses").toInt(), 0);
        s.click(entries(s).value(QStringLiteral("Select all")));
        QTRY_VERIFY(s.openPopups().isEmpty());
        QCOMPARE(field->property("selectedText").toString(), QStringLiteral("phosphor"));
        QVERIFY(field->hasActiveFocus());
        // The menu opens again after a press that ended.
        openMenu(s, field);
    }

    // A field takes a touch as it does without the menu. A touch has no button.
    void aTouchOnTheField()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

Window {
    width: 400
    height: 300

    Flickable {
        objectName: "page"
        anchors.fill: parent
        contentHeight: 1200

        InputField {
            objectName: "input"
            width: 300
            text: "phosphor"
        }
        TextInput {
            id: plain

            objectName: "plain"
            y: 100
            width: 300
            height: 40
            text: "phosphor"
            T.ContextMenu.onRequested: position => menu.open(position)

            FieldMenu {
                id: menu

                editor: plain
            }
        }
    }
}
)"));
        s.settle();
        const std::unique_ptr<QPointingDevice> finger(QTest::createTouchDevice());
        for (const QString& name : {QStringLiteral("input"), QStringLiteral("plain")}) {
            QQuickItem* const field = s.item(name);
            QVERIFY(field);
            const QPoint at = s.center(field);
            QTest::touchEvent(s.window(), finger.get()).press(0, at);
            QTest::touchEvent(s.window(), finger.get()).release(0, at);
            QTRY_VERIFY2(field->hasActiveFocus(), qPrintable(name));
            QVERIFY(entries(s).isEmpty());
        }
        QQuickItem* const page = s.item(QStringLiteral("page"));
        QPoint at = s.center(s.item(QStringLiteral("plain")));
        QTest::touchEvent(s.window(), finger.get()).press(0, at);
        for (int i = 0; i < 8; ++i) {
            at.ry() -= 10;
            QTest::touchEvent(s.window(), finger.get()).move(0, at);
            QTest::qWait(16);
        }
        QTest::touchEvent(s.window(), finger.get()).release(0, at);
        QTRY_VERIFY(page->property("contentY").toReal() > 0);
    }

    void aFieldThatGoesAway_data()
    {
        QTest::addColumn<QByteArray>("property");
        QTest::addColumn<bool>("parent");
        QTest::newRow("hidden") << QByteArray("visible") << false;
        QTest::newRow("disabled") << QByteArray("enabled") << false;
        QTest::newRow("in a hidden item") << QByteArray("visible") << true;
        QTest::newRow("in a disabled item") << QByteArray("enabled") << true;
    }

    // The menu is not a child of the field, so it must close when the field goes away.
    void aFieldThatGoesAway()
    {
        QFETCH(QByteArray, property);
        QFETCH(bool, parent);
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        // The overlay of the menu is an item of the window, so the field gets a parent of its own.
        auto* const holder = new QQuickItem(field->parentItem());
        field->setParentItem(holder);
        openMenu(s, field);
        QQuickItem* const item = parent ? holder : field;
        QVERIFY(item->setProperty(property.constData(), false));
        QTRY_VERIFY(s.openPopups().isEmpty());
        if (property == "enabled") {
            QVERIFY(!field->hasActiveFocus());
            s.key(Qt::Key_X);
        }
        QCOMPARE(field->property("text").toString(), QStringLiteral("phosphor"));

        // The menu opens again when the field is back.
        QVERIFY(item->setProperty(property.constData(), true));
        QVERIFY(s.openPopups().isEmpty());
        choose(s, field, QStringLiteral("Select all"));
        QTRY_VERIFY(field->hasActiveFocus());
        QCOMPARE(field->property("selectedText").toString(), QStringLiteral("phosphor"));
    }

    // An app uses the field for something new while the menu is open.
    void theAppClosesTheMenu()
    {
        QmlScene s;
        QVERIFY(s.load(R"(
import QtQuick
import QtQuick.Templates as T
import Phosphor.Design

Window {
    width: 400
    height: 400

    function closeMenu() {
        menu.close();
    }

    TextInput {
        id: input

        objectName: "input"
        width: 200
        height: 30
        text: "phosphor"
        T.ContextMenu.onRequested: position => menu.open(position)

        FieldMenu {
            id: menu

            editor: input
        }
    }
}
)"));
        QQuickItem* field = s.item(QStringLiteral("input"));
        QVERIFY(field);
        // Without a menu, nothing happens.
        QVERIFY(QMetaObject::invokeMethod(s.root(), "closeMenu"));
        QVERIFY(!field->hasActiveFocus());
        openMenu(s, field);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "closeMenu"));
        QTRY_VERIFY(s.openPopups().isEmpty());
        QVERIFY(field->hasActiveFocus());
    }

    void noEntryIsCut_data()
    {
        QTest::addColumn<double>("textScale");
        QTest::newRow("90 percent") << 0.9;
        QTest::newRow("100 percent") << 1.0;
        QTest::newRow("115 percent") << 1.15;
    }

    void noEntryIsCut()
    {
        QFETCH(double, textScale);
        QmlScene s;
        QVERIFY(s.load(kScene));
        QVERIFY(s.root()->setProperty("textScale", textScale));
        openMenu(s, s.item(QStringLiteral("input")));
        const auto all = entries(s);
        for (QQuickItem* entry : all) {
            for (QQuickItem* part : QmlScene::withProperty(entry, "truncated")) {
                QVERIFY2(!part->property("truncated").toBool(), qPrintable(entry->property("text").toString()));
            }
        }
        // The rows of a ContextMenu with the same widest entry.
        QVERIFY(all.value(QStringLiteral("Redo")));
        const QSizeF row = all.value(QStringLiteral("Redo"))->size();
        s.key(Qt::Key_Escape);
        QTRY_VERIFY(s.openPopups().isEmpty());
        QQuickItem* context = s.item(QStringLiteral("context"));
        QVERIFY(context->setProperty("shown", true));
        s.settle();
        const QList<QQuickItem*> rows = QmlScene::withProperty(context, "itemEnabled");
        QCOMPARE(rows.size(), 3);
        QCOMPARE(rows.at(1)->height(), row.height());
        // Each menu rounds the widths of the texts up in its own way.
        QVERIFY2(qAbs(rows.at(1)->width() - row.width()) <= 2,
                 qPrintable(QStringLiteral("%1 and %2").arg(rows.at(1)->width()).arg(row.width())));
    }
};

QTEST_MAIN(TestTextMenu)
#include "test_text_menu.moc"

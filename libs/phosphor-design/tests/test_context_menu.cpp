// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// ContextMenu flips inside bounds and scrolls on overflow. It supports keyboard
// navigation, single-level submenus, and Motion.reduced.

#include "QmlScene.h"

#include <QSignalSpy>
#include <QtGui/QAccessible>
#include <QtGui/QColor>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/QQmlProperty>

Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)

namespace {

const char* const kScene = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 640
    height: 480

    property var events: []
    property int closedCount: 0
    readonly property color dangerColor: Theme.danger

    function setReduced(value) {
        Motion.reduced = value;
    }
    function setSlow(value) {
        Motion.slow = value;
    }

    ContextMenu {
        id: menu

        objectName: "menu"
        anchors.fill: parent
        items: [
            { section: true, label: "Clipboard" },
            { id: "copy", label: "Copy", icon: "copy", shortcut: "Ctrl+C" },
            { id: "paste", label: "Paste", icon: "paste", shortcut: "Ctrl+V", enabled: false },
            { separator: true },
            {
                actionId: "view",
                label: "View",
                icon: "layers",
                submenu: [
                    { id: "zoomIn", label: "Zoom In", shortcut: "Ctrl++", checkable: true, checked: true },
                    { separator: true },
                    { id: "zoomOff", label: "Disabled Zoom", enabled: false },
                    { id: "zoomReset", label: "Reset Zoom", shortcut: ["Ctrl", "0"] }
                ]
            },
            { id: "delete", label: "<b>Delete</b>", icon: "trash", danger: true }
        ]

        onTriggered: (id, item) => {
            win.events = win.events.concat([id + ":" + (item.label ?? "")]);
        }
        onClosed: win.closedCount += 1
    }
}
)";

// A host that opens the menu with the right button, as a list of apps does. A handler takes a press that an item above
// it accepted, if that item did not get the grab.
const char* const kHost = R"(
import QtQuick
import Phosphor.Design

Window {
    id: win

    width: 640
    height: 480

    property int leftClicks: 0
    property int drags: 0
    property bool within: false
    property bool reduced: false

    onReducedChanged: Motion.reduced = reduced

    Item {
        anchors.fill: parent

        TapHandler {
            gesturePolicy: win.within ? TapHandler.WithinBounds : TapHandler.DragThreshold
            onTapped: win.leftClicks++
        }
        TapHandler {
            acceptedButtons: Qt.RightButton
            gesturePolicy: win.within ? TapHandler.WithinBounds : TapHandler.DragThreshold
            onTapped: point => menu.open(point.position.x, point.position.y)
        }
        DragHandler {
            target: null
            onActiveChanged: if (active)
                win.drags++
        }
    }
    ContextMenu {
        id: menu

        objectName: "menu"
        anchors.fill: parent
        items: [{ label: "Copy" }, { label: "Paste" }]
    }
}
)";

QList<QQuickItem*> visibleMenuItems(QQuickItem* panel)
{
    QList<QQuickItem*> out;
    for (QQuickItem* child : QmlScene::descendants(panel)) {
        if (child->objectName() == QLatin1String("menuItem") && child->isVisible()) {
            out << child;
        }
    }
    return out;
}

bool openMenu(QQuickItem* menu, qreal x, qreal y, const QVariant& items = QVariant())
{
    return QMetaObject::invokeMethod(menu, "open", Q_ARG(qreal, x), Q_ARG(qreal, y), Q_ARG(QVariant, items));
}

} // namespace

class TestContextMenu : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void edgeFlippingAndOverflowScroll()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* panel = s.item(QStringLiteral("menuPanel"));
        QVERIFY(menu && panel);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, true)));

        // Normal placement inside bounds.
        QVERIFY(openMenu(menu, 40, 50));
        s.settle();
        QCOMPARE(panel->x(), 40.0);
        QCOMPARE(panel->y(), 50.0);

        // Near right edge: flips horizontally left of anchor.
        QVERIFY(openMenu(menu, 600, 50));
        s.settle();
        QVERIFY(panel->x() < 600.0);
        QVERIFY(panel->x() + panel->width() <= 640.0);
        QCOMPARE(panel->x(), 600.0 - panel->width());

        // Near bottom edge: flips vertically above anchor.
        QVERIFY(openMenu(menu, 40, 450));
        s.settle();
        QVERIFY(panel->y() < 450.0);
        QVERIFY(panel->y() + panel->height() <= 480.0);
        QCOMPARE(panel->y(), 450.0 - panel->height());

        // Overflow scrolling when maxHeight is smaller than total items.
        QVariantList many;
        for (int i = 0; i < 20; ++i) {
            many << QVariantMap{{QStringLiteral("id"), QStringLiteral("item%1").arg(i)},
                                {QStringLiteral("label"), QStringLiteral("Action %1").arg(i)}};
        }
        menu->setProperty("maxHeight", 160);
        QVERIFY(openMenu(menu, 20, 20, many));
        s.settle();
        QCOMPARE(panel->height(), 160.0);
        QVERIFY(panel->property("scrollable").toBool());
        QCOMPARE(panel->property("scrollY").toReal(), 0.0);

        // End jumps to the last item and scrolls the panel down.
        s.key(Qt::Key_End);
        s.settle();
        QCOMPARE(menu->property("currentIndex").toInt(), 19);
        QVERIFY(panel->property("scrollY").toReal() > 0.0);

        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, false)));
    }

    /// The menu and its submenu stay away from the edges by the margin of the bounds.
    void boundsMargin()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* panel = s.item(QStringLiteral("menuPanel"));
        QQuickItem* subPanel = s.item(QStringLiteral("submenuPanel"));
        QVERIFY(menu && panel && subPanel);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, true)));
        QVERIFY(menu->setProperty("boundsMargin", 8));

        const auto inside = [](const QQuickItem* item) {
            return item->x() >= 8.0 && item->y() >= 8.0 && item->x() + item->width() <= 632.0
                && item->y() + item->height() <= 472.0;
        };
        for (const QPointF& at :
             {QPointF(2, 2), QPointF(638, 478), QPointF(2, 478), QPointF(638, 2), QPointF(300, 330)}) {
            QVERIFY(openMenu(menu, at.x(), at.y()));
            s.settle();
            QVERIFY2(inside(panel), qPrintable(QStringLiteral("the menu at %1, %2").arg(at.x()).arg(at.y())));
            s.key(Qt::Key_Down);
            s.key(Qt::Key_Down);
            s.key(Qt::Key_Right);
            s.settle();
            QVERIFY(subPanel->isVisible());
            QVERIFY2(inside(subPanel), qPrintable(QStringLiteral("the submenu at %1, %2").arg(at.x()).arg(at.y())));
        }

        // The menu is as high as the bounds with the margin, and it scrolls.
        QVERIFY(menu->setProperty("boundsHeight", 100));
        QVERIFY(openMenu(menu, 40, 20));
        s.settle();
        QCOMPARE(panel->y(), 8.0);
        QCOMPARE(panel->height(), 84.0);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, false)));
    }

    void keyboardNavigationAndTrigger()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QVERIFY(menu);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, true)));

        QVERIFY(openMenu(menu, 20, 20));
        s.settle();

        // Down skips section header (0) -> lands on "copy" (1).
        s.key(Qt::Key_Down);
        QCOMPARE(menu->property("currentIndex").toInt(), 1);

        // Down skips disabled "paste" (2) and separator (3) -> lands on "view" (4).
        s.key(Qt::Key_Down);
        QCOMPARE(menu->property("currentIndex").toInt(), 4);

        // Down lands on "delete" (5).
        s.key(Qt::Key_Down);
        QCOMPARE(menu->property("currentIndex").toInt(), 5);

        // Down wraps to first actionable item "copy" (1).
        s.key(Qt::Key_Down);
        QCOMPARE(menu->property("currentIndex").toInt(), 1);

        // Up wraps back to last actionable item "delete" (5).
        s.key(Qt::Key_Up);
        QCOMPARE(menu->property("currentIndex").toInt(), 5);

        // Home jumps to first actionable (1), End jumps to last actionable (5).
        s.key(Qt::Key_Home);
        QCOMPARE(menu->property("currentIndex").toInt(), 1);
        s.key(Qt::Key_End);
        QCOMPARE(menu->property("currentIndex").toInt(), 5);

        // Space activates "delete", closes menu, and emits triggered + closed.
        s.key(Qt::Key_Space);
        s.settle();
        QVERIFY(!menu->property("shown").toBool());
        QCOMPARE(s.value("closedCount").toInt(), 1);
        QCOMPARE(s.value("events").toStringList(), QStringList{QStringLiteral("delete:<b>Delete</b>")});

        // Reopen and press Escape: closes without triggering.
        QVERIFY(openMenu(menu, 20, 20));
        s.settle();
        s.key(Qt::Key_Escape);
        s.settle();
        QVERIFY(!menu->property("shown").toBool());
        QCOMPARE(s.value("closedCount").toInt(), 2);
        QCOMPARE(s.value("events").toStringList().size(), 1);

        // Reopen and click outside the menu panel: closes without triggering.
        QVERIFY(openMenu(menu, 20, 20));
        s.settle();
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(600, 440));
        s.settle();
        QVERIFY(!menu->property("shown").toBool());
        QCOMPARE(s.value("closedCount").toInt(), 3);

        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, false)));
    }

    // A right-click at another place opens the menu there, also while the old one is open or fades out. A left
    // click outside only closes the menu.
    void aClickOutside_data()
    {
        QTest::addColumn<bool>("within");
        QTest::addColumn<bool>("reduced");
        QTest::addColumn<bool>("fades");
        QTest::newRow("open") << false << false << false;
        QTest::newRow("open, WithinBounds") << true << false << false;
        QTest::newRow("open, reduced motion") << false << true << false;
        QTest::newRow("open, reduced motion, WithinBounds") << true << true << false;
        QTest::newRow("fades out") << false << false << true;
        QTest::newRow("fades out, WithinBounds") << true << false << true;
    }

    void aClickOutside()
    {
        QFETCH(bool, within);
        QFETCH(bool, reduced);
        QFETCH(bool, fades);
        QmlScene s;
        QVERIFY(s.load(kHost));
        QVERIFY(s.root()->setProperty("within", within));
        QVERIFY(s.root()->setProperty("reduced", reduced));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* panel = s.item(QStringLiteral("menuPanel"));
        QVERIFY(menu && panel);
        QTest::mouseClick(s.window(), Qt::RightButton, {}, QPoint(300, 100));
        QVERIFY(menu->property("shown").toBool());
        QTRY_COMPARE(panel->opacity(), 1.0);
        if (fades) {
            s.key(Qt::Key_Escape);
            QVERIFY(!menu->property("shown").toBool());
            QVERIFY2(panel->isVisible(), "the menu is gone already, so the click is not early");
        }
        QTest::mouseClick(s.window(), Qt::RightButton, {}, QPoint(40, 200));
        QVERIFY(menu->property("shown").toBool());
        QCOMPARE(menu->property("anchorX").toReal(), 40.0);
        QCOMPARE(menu->property("anchorY").toReal(), 200.0);

        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(600, 440));
        QVERIFY(!menu->property("shown").toBool());
        QCOMPARE(s.value("leftClicks").toInt(), 0);
        // The menu is gone, so the next click goes to the host again.
        QTRY_VERIFY(!menu->isVisible());
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, QPoint(600, 440));
        QCOMPARE(s.value("leftClicks").toInt(), 1);

        QVERIFY(s.root()->setProperty("reduced", false));
    }

    // A drag that starts outside only closes the menu, as a click does.
    void aDragOutside()
    {
        QmlScene s;
        QVERIFY(s.load(kHost));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QVERIFY(menu);
        const auto drag = [&s](QPoint from) {
            QTest::mousePress(s.window(), Qt::LeftButton, {}, from);
            for (int step = 1; step <= 8; ++step) {
                QTest::mouseMove(s.window(), from - QPoint(20 * step, 0));
            }
            QTest::mouseRelease(s.window(), Qt::LeftButton, {}, from - QPoint(160, 0));
        };
        QTest::mouseClick(s.window(), Qt::RightButton, {}, QPoint(300, 100));
        QVERIFY(menu->property("shown").toBool());
        // The edge of the panel is a part of the menu.
        QTRY_COMPARE(s.item(QStringLiteral("menuPanel"))->opacity(), 1.0);
        drag(QPoint(320, 103));
        QVERIFY(menu->property("shown").toBool());
        QCOMPARE(s.value("drags").toInt(), 0);
        drag(QPoint(600, 440));
        QVERIFY(!menu->property("shown").toBool());
        QCOMPARE(s.value("drags").toInt(), 0);
        QTRY_VERIFY(!menu->isVisible());
        drag(QPoint(600, 440));
        QCOMPARE(s.value("drags").toInt(), 1);
    }

    // Two buttons at the same time: the menu goes with the last release, and the next click goes to the host.
    void twoButtonsOutside()
    {
        QmlScene s;
        QVERIFY(s.load(kHost));
        QVERIFY(s.root()->setProperty("reduced", true));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QVERIFY(menu);
        QTest::mouseClick(s.window(), Qt::RightButton, {}, QPoint(300, 100));
        QVERIFY(menu->property("shown").toBool());
        const QPoint outside(600, 440);
        QTest::mousePress(s.window(), Qt::LeftButton, {}, outside);
        QTest::mousePress(s.window(), Qt::RightButton, {}, outside);
        QTest::mouseRelease(s.window(), Qt::RightButton, {}, outside);
        QTest::mouseRelease(s.window(), Qt::LeftButton, {}, outside);
        QVERIFY(!menu->property("shown").toBool());
        QTRY_VERIFY(!menu->isVisible());
        const int clicks = s.value("leftClicks").toInt();
        QTest::mouseClick(s.window(), Qt::LeftButton, {}, outside);
        QCOMPARE(s.value("leftClicks").toInt(), clicks + 1);
        QVERIFY(s.root()->setProperty("reduced", false));
    }

    void submenuKeyboardAndFlip()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* panel = s.item(QStringLiteral("menuPanel"));
        QQuickItem* subPanel = s.item(QStringLiteral("submenuPanel"));
        QVERIFY(menu && panel && subPanel);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, true)));

        QVERIFY(openMenu(menu, 20, 20));
        s.settle();

        // Navigate to "view" (index 4) and press Right to open submenu.
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        QCOMPARE(menu->property("currentIndex").toInt(), 4);
        s.key(Qt::Key_Right);
        s.settle();
        QCOMPARE(menu->property("openSubmenuIndex").toInt(), 4);
        QVERIFY(subPanel->isVisible());
        QCOMPARE(menu->property("submenuCurrentIndex").toInt(), 0);
        QVERIFY(subPanel->x() > panel->x());

        // Down inside submenu skips separator (1) and disabled (2) -> lands on "zoomReset" (3).
        s.key(Qt::Key_Down);
        QCOMPARE(menu->property("submenuCurrentIndex").toInt(), 3);

        // Left closes submenu and keeps main menu open on "view".
        s.key(Qt::Key_Left);
        s.settle();
        QCOMPARE(menu->property("openSubmenuIndex").toInt(), -1);
        QVERIFY(!subPanel->isVisible());
        QVERIFY(menu->property("shown").toBool());
        QCOMPARE(menu->property("currentIndex").toInt(), 4);

        // Enter on submenu parent opens it. Return triggers first submenu item.
        s.key(Qt::Key_Return);
        s.settle();
        QCOMPARE(menu->property("openSubmenuIndex").toInt(), 4);
        QCOMPARE(menu->property("submenuCurrentIndex").toInt(), 0);
        s.key(Qt::Key_Return);
        s.settle();
        QVERIFY(!menu->property("shown").toBool());
        QCOMPARE(s.value("events").toStringList(), QStringList{QStringLiteral("zoomIn:Zoom In")});

        // When main menu is near the right edge, submenu flips to its left.
        QVERIFY(openMenu(menu, 620, 20));
        s.settle();
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Right);
        s.settle();
        QVERIFY(subPanel->isVisible());
        QVERIFY(subPanel->x() < panel->x());
        QVERIFY(subPanel->x() >= 0.0);

        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, false)));
    }

    void openSubmenuOfAnEntry()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* subPanel = s.item(QStringLiteral("submenuPanel"));
        QVERIFY(menu && subPanel);
        const auto openSubmenu = [menu](int index) {
            return QMetaObject::invokeMethod(menu, "openSubmenu", Q_ARG(int, index));
        };
        // Nothing opens in a closed menu.
        QVERIFY(openSubmenu(4));
        QCOMPARE(menu->property("openSubmenuIndex").toInt(), -1);

        QVERIFY(openMenu(menu, 20, 20));
        // A heading, an action with no submenu, a disabled action, and no entry.
        for (const int index : {0, 1, 2, 6, -1}) {
            QVERIFY(openSubmenu(index));
            QCOMPARE(menu->property("openSubmenuIndex").toInt(), -1);
            QCOMPARE(menu->property("currentIndex").toInt(), -1);
        }
        QVERIFY(openSubmenu(4));
        QCOMPARE(menu->property("openSubmenuIndex").toInt(), 4);
        QCOMPARE(menu->property("currentIndex").toInt(), 4);
        QVERIFY(subPanel->isVisible());
        // The keys are in the menu still, and Right goes into the submenu.
        QCOMPARE(menu->property("submenuCurrentIndex").toInt(), -1);
        s.key(Qt::Key_Right);
        QCOMPARE(menu->property("submenuCurrentIndex").toInt(), 0);
    }

    void aSubmenuFadesOutAtItsPlace_data()
    {
        QTest::addColumn<int>("scroll");
        QTest::addColumn<QString>("end");
        QTest::newRow("no scroll, key") << 0 << "key";
        QTest::newRow("no scroll, a key scrolls the menu") << 0 << "end key";
        QTest::newRow("scrolled, key") << 30 << "key";
        QTest::newRow("scrolled, pointer on a row at the edge") << -20 << "pointer";
        QTest::newRow("scrolled, menu closes") << 30 << "menu";
        QTest::newRow("scrolled, menu opens at another place") << 30 << "open";
        QTest::newRow("scrolled, entry goes away") << 30 << "entry";
    }

    /// The submenu fades out where it is, also when the menu scrolls, moves or gets another width.
    void aSubmenuFadesOutAtItsPlace()
    {
        QFETCH(const int, scroll);
        QFETCH(const QString, end);
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* flick = s.item(QStringLiteral("menuFlick"));
        QQuickItem* mainPanel = s.item(QStringLiteral("menuPanel"));
        QQuickItem* subPanel = s.item(QStringLiteral("submenuPanel"));
        QVERIFY(menu && flick && mainPanel && subPanel);
        menu->setProperty("maxHeight", 150);
        // The entry with the submenu is the widest one.
        QVariantList items = menu->property("items").toList();
        QVariantMap view = items.at(4).toMap();
        view.insert(QStringLiteral("label"), QStringLiteral("View with a label that makes the menu wide"));
        items[4] = view;
        QVERIFY(openMenu(menu, 20, 20, items));
        s.settle();
        QVERIFY(QMetaObject::invokeMethod(menu, "openSubmenu", Q_ARG(int, 4)));
        s.settle();
        const qreal opened = subPanel->y();
        const qreal from = flick->property("contentY").toReal();
        flick->setProperty("contentY", from - scroll);
        s.settle();
        QCOMPARE(flick->property("contentY").toReal(), from - scroll);
        // An open submenu follows its entry.
        QCOMPARE(subPanel->y(), opened + scroll);
        QTRY_COMPARE(subPanel->opacity(), 1.0);
        QTRY_COMPARE(mainPanel->scale(), 1.0);
        // The checks below must come before the end of the fade, also on a slow machine.
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setSlow", Q_ARG(QVariant, 5)));

        const QRectF anchor = menu->property("submenuAnchor").toRectF();
        const QPointF place = subPanel->position();
        const qreal width = mainPanel->width();
        const qreal shown = flick->property("contentY").toReal();
        if (end == QLatin1String("key")) {
            s.key(Qt::Key_Left);
        } else if (end == QLatin1String("end key")) {
            s.key(Qt::Key_End);
            QVERIFY(flick->property("contentY").toReal() > shown);
        } else if (end == QLatin1String("pointer")) {
            // The last row is only partly in view.
            const QPointF edge = flick->mapToScene(QPointF(30, flick->height() - 5));
            QTest::mouseMove(s.window(), edge.toPoint() - QPoint(0, 40));
            QTest::mouseMove(s.window(), edge.toPoint());
            QTRY_COMPARE(menu->property("currentIndex").toInt(), 5);
            QVERIFY(flick->property("contentY").toReal() > shown);
        } else if (end == QLatin1String("menu")) {
            QVERIFY(QMetaObject::invokeMethod(menu, "close"));
        } else if (end == QLatin1String("open")) {
            QVERIFY(openMenu(menu, 60, 90));
            QCOMPARE(mainPanel->position(), QPointF(60, 90));
        } else {
            menu->setProperty("items", QVariantList{items.last()});
            QVERIFY(mainPanel->width() < width);
        }
        QCOMPARE(menu->property("openSubmenuIndex").toInt(), -1);
        // The fade starts from here.
        QVERIFY(subPanel->isVisible());
        QCOMPARE(subPanel->position(), place);
        QCOMPARE(menu->property("submenuAnchor").toRectF(), anchor);
        const QSignalSpy movedX(subPanel, &QQuickItem::xChanged);
        const QSignalSpy movedY(subPanel, &QQuickItem::yChanged);
        QTRY_VERIFY(!subPanel->isVisible());
        QCOMPARE(movedX.count(), 0);
        QCOMPARE(movedY.count(), 0);
    }

    /// The submenu can show in another window. The menu keeps the state and the keys.
    void submenuInAnotherWindow()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* panel = s.item(QStringLiteral("menuPanel"));
        QQuickItem* subPanel = s.item(QStringLiteral("submenuPanel"));
        QVERIFY(menu && panel && subPanel);
        QVERIFY(openMenu(menu, 20, 20));
        QVERIFY(QMetaObject::invokeMethod(menu, "openSubmenu", Q_ARG(int, 4)));
        s.settle();
        // The place that the menu itself uses is the top right corner of the area.
        const QRectF anchor = menu->property("submenuAnchor").toRectF();
        QCOMPARE(QPointF(anchor.right(), anchor.top()), subPanel->position());
        QCOMPARE(menu->property("submenuSize").toSizeF(), subPanel->size());
        QVERIFY(menu->property("submenuVisible").toBool());

        QQuickWindow other;
        menu->setProperty("submenuHost", QVariant::fromValue(other.contentItem()));
        QCOMPARE(subPanel->window(), &other);
        QCOMPARE(subPanel->position(), QPointF());
        QCOMPARE(panel->window(), menu->window());
        QCOMPARE(menu->property("submenuAnchor").toRectF(), anchor);
        s.key(Qt::Key_Right);
        QCOMPARE(menu->property("submenuCurrentIndex").toInt(), 0);
        s.key(Qt::Key_Return);
        QCOMPARE(s.value("events").toStringList(), QStringList{QStringLiteral("zoomIn:Zoom In")});
        QTRY_VERIFY(!menu->property("submenuVisible").toBool());

        // The host makes its window only when the submenu asks for it.
        QQuickItem host;
        menu->setProperty("submenuHost", QVariant::fromValue(&host));
        QVERIFY(openMenu(menu, 20, 20));
        QVERIFY(!menu->property("submenuVisible").toBool());
        QVERIFY(QMetaObject::invokeMethod(menu, "openSubmenu", Q_ARG(int, 4)));
        QVERIFY(menu->property("submenuVisible").toBool());
        host.setParentItem(other.contentItem());
        QVERIFY(subPanel->isVisible());

        menu->setProperty("submenuHost", QVariant::fromValue<QQuickItem*>(nullptr));
        QCOMPARE(subPanel->parentItem(), menu);
    }

    void rolesPlainTextAndShortcuts()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* panel = s.item(QStringLiteral("menuPanel"));
        QQuickItem* subPanel = s.item(QStringLiteral("submenuPanel"));
        QVERIFY(menu && panel && subPanel);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, true)));

        QVERIFY(openMenu(menu, 20, 20));
        s.settle();

        QCOMPARE(QQmlProperty::read(panel, QStringLiteral("Accessible.role"), qmlContext(panel)).toInt(),
                 int(QAccessible::PopupMenu));

        const auto items = visibleMenuItems(panel);
        QCOMPARE(items.size(), 4);
        QCOMPARE(QQmlProperty::read(items[0], QStringLiteral("Accessible.role"), qmlContext(items[0])).toInt(),
                 int(QAccessible::MenuItem));
        QCOMPARE(
            QQmlProperty::read(items[0], QStringLiteral("Accessible.description"), qmlContext(items[0])).toString(),
            QStringLiteral("Ctrl+C"));
        QStringList withSubmenu;
        for (QQuickItem* item : items) {
            const auto description =
                QQmlProperty::read(item, QStringLiteral("Accessible.description"), qmlContext(item));
            if (description.toString() == QLatin1String("Submenu")) {
                withSubmenu.append(item->property("text").toString());
            }
        }
        QCOMPARE(withSubmenu, QStringList{QStringLiteral("View")});
        QCOMPARE(items[0]->property("keys").toStringList(), (QStringList{QStringLiteral("Ctrl"), QStringLiteral("C")}));

        // Danger item uses Theme.danger and renders HTML-like text as PlainText.
        QCOMPARE(items[3]->property("labelColor").value<QColor>(), s.value("dangerColor").value<QColor>());
        int matchedLabels = 0;
        for (QQuickItem* desc : QmlScene::descendants(items[3])) {
            if (desc->property("text").toString() == QLatin1String("<b>Delete</b>")) {
                QCOMPARE(desc->property("textFormat").toInt(), 0); // Text.PlainText
                ++matchedLabels;
            }
        }
        QCOMPARE(matchedLabels, 1);

        // Open submenu to verify "Ctrl++" parses cleanly into ["Ctrl", "+"].
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Down);
        s.key(Qt::Key_Right);
        s.settle();
        const auto subItems = visibleMenuItems(subPanel);
        QCOMPARE(subItems.size(), 3);
        QCOMPARE(subItems[0]->property("keys").toStringList(),
                 (QStringList{QStringLiteral("Ctrl"), QStringLiteral("+")}));
        QCOMPARE(subItems[2]->property("keys").toStringList(),
                 (QStringList{QStringLiteral("Ctrl"), QStringLiteral("0")}));
        QCOMPARE(QQmlProperty::read(subItems[0], QStringLiteral("Accessible.description"), qmlContext(subItems[0]))
                     .toString(),
                 QStringLiteral("Ctrl++"));
        QCOMPARE(
            QQmlProperty::read(subItems[0], QStringLiteral("Accessible.checked"), qmlContext(subItems[0])).toBool(),
            true);

        // C++ QStringList shortcut sequences parse without joining into a single string.
        const QVariantList cppItems{
            QVariantMap{{QStringLiteral("id"), QStringLiteral("quit")},
                        {QStringLiteral("label"), QStringLiteral("Quit")},
                        {QStringLiteral("shortcut"), QStringList{QStringLiteral("Alt"), QStringLiteral("F4")}}}};
        QVERIFY(openMenu(menu, 20, 20, cppItems));
        s.settle();
        const auto parsedCppItems = visibleMenuItems(panel);
        QCOMPARE(parsedCppItems.size(), 1);
        QCOMPARE(parsedCppItems[0]->property("keys").toStringList(),
                 (QStringList{QStringLiteral("Alt"), QStringLiteral("F4")}));

        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, false)));
    }

    void nonActionableClicksStayOpen()
    {
        QmlScene s;
        QVERIFY(s.load(kScene));
        QQuickItem* menu = s.item(QStringLiteral("menu"));
        QQuickItem* panel = s.item(QStringLiteral("menuPanel"));
        QVERIFY(menu && panel);
        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, true)));

        QVERIFY(openMenu(menu, 20, 20));
        s.settle();

        const auto items = visibleMenuItems(panel);
        QCOMPARE(items.size(), 4);
        QQuickItem* disabledItem = items[1]; // "Paste" (enabled: false)
        QQuickItem* sectionItem = nullptr;
        QQuickItem* separatorItem = nullptr;
        for (QQuickItem* desc : QmlScene::descendants(panel)) {
            if (desc->objectName() == QLatin1String("menuSection") && desc->isVisible()) {
                sectionItem = desc;
            } else if (desc->objectName() == QLatin1String("menuSeparator") && desc->isVisible()) {
                separatorItem = desc;
            }
        }
        QVERIFY(disabledItem && sectionItem && separatorItem);

        // Clicking a disabled item, section header, or separator keeps the menu open.
        s.click(disabledItem);
        s.click(sectionItem);
        s.click(separatorItem);
        s.settle();
        QVERIFY(menu->property("shown").toBool());
        QCOMPARE(s.value("closedCount").toInt(), 0);
        QVERIFY(s.value("events").toStringList().isEmpty());

        QVERIFY(QMetaObject::invokeMethod(s.root(), "setReduced", Q_ARG(QVariant, false)));
    }
};

QTEST_MAIN(TestContextMenu)
#include "test_context_menu.moc"

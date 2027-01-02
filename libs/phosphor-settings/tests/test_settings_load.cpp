// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Every type of Phosphor.Settings loads and instantiates with zero QML
// warnings, zero org.kde.kirigami imports, and zero legacy org.phosphor.control
// Kirigami QML instantiations.

#include <PhosphorControl/ApplicationController.h>
#include <PhosphorControl/ModulePlaceholderPage.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSet>
#include <QTest>
#include <QThread>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQuickTest/quicktest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

Q_IMPORT_QML_PLUGIN(Phosphor_SettingsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_controlPlugin)

namespace {

class StubPlaceholderPage final : public PhosphorControl::ModulePlaceholderPage
{
    Q_OBJECT
public:
    explicit StubPlaceholderPage(QObject* parent = nullptr)
        : ModulePlaceholderPage(QStringLiteral("mod-a:main"), parent)
    {
    }

    QString moduleName() const override
    {
        return QStringLiteral("Alpha");
    }
    bool failed() const override
    {
        return true;
    }
    bool disabledAfterCrash() const override
    {
        return false;
    }
    QString reason() const override
    {
        return QStringLiteral("Missing dependency");
    }
    bool canRetry() const override
    {
        return true;
    }
    void retry() override
    {
    }
};

} // namespace

class TestSettingsLoad : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
            QQuickStyle::setStyle(QStringLiteral("Phosphor.Style"));
        }
    }

    void load_data()
    {
        QTest::addColumn<QString>("name");
        const QStringList files = QString::fromUtf8(PHOSPHOR_SETTINGS_QML_FILES).split(QLatin1Char('|'));
        QVERIFY(files.size() >= 15);
        for (const QString& file : files) {
            const QString name = QFileInfo(file).completeBaseName();
            QTest::newRow(qPrintable(name)) << name;
        }
    }

    void load()
    {
        QFETCH(QString, name);
        QTest::failOnWarning(QRegularExpression(QStringLiteral("\\.qml:\\d+")));

        PhosphorControl::ApplicationController appController;
        StubPlaceholderPage placeholderPage;
        QObject dummyDomain;

        QQmlEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("testApp"), &appController);
        engine.rootContext()->setContextProperty(QStringLiteral("testPlaceholder"), &placeholderPage);
        engine.rootContext()->setContextProperty(QStringLiteral("testDomain"), &dummyDomain);

        static const QHash<QString, QString> requiredProperties{
            {QStringLiteral("ColumnExtensionSlot"),
             QStringLiteral("settingsApp: testApp; pageId: \"mod-a:main\"; slot: \"columns\"")},
            {QStringLiteral("ExtensionFrame"),
             QStringLiteral("extensionId: \"mod-b:sec\"; moduleName: \"Beta\"; modulePageId: \"mod-b:main\"; "
                            "qmlSource: \"\"; domain: testDomain; failed: false; moduleFailed: false; "
                            "disabledAfterCrash: false; error: \"\"; settingsApp: testApp")},
            {QStringLiteral("ExtensionSlot"),
             QStringLiteral("settingsApp: testApp; pageId: \"mod-a:main\"; slot: \"top\"")},
            {QStringLiteral("ModulePage"), QStringLiteral("controller: testPlaceholder; settingsApp: testApp")},
            {QStringLiteral("PageHost"), QStringLiteral("controller: testApp")},
            {QStringLiteral("SettingsAppWindow"), QStringLiteral("controller: testApp; visible: false")},
            {QStringLiteral("SettingsBreadcrumbs"), QStringLiteral("controller: testApp")},
            {QStringLiteral("SettingsSidebar"), QStringLiteral("controller: testApp")},
            {QStringLiteral("TabExtensionSlot"),
             QStringLiteral("settingsApp: testApp; pageId: \"mod-a:main\"; slot: \"tabs\"")},
            {QStringLiteral("UnsavedChangesFooter"), QStringLiteral("controller: testApp")},
        };

        // Nothing creates a singleton, so an object only reads it.
        const bool isSingleton = name == QLatin1String("Curves");
        const QString source = isSingleton
            ? QStringLiteral("import QtQuick\nimport Phosphor.Settings\nQtObject { property var token: %1 }\n")
                  .arg(name)
            : QStringLiteral("import QtQuick\nimport Phosphor.Settings\n%1 { %2 }\n")
                  .arg(name, requiredProperties.value(name));

        QQmlComponent component(&engine);
        component.setData(source.toUtf8(), QUrl(QStringLiteral("inline.qml")));
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        if (isSingleton) {
            QVERIFY2(object->property("token").value<QObject*>(), "the singleton did not load");
        }
    }

    // The Tab key can go to a control below the edge of a low window.
    void aPageFollowsTheFocus()
    {
        QTest::failOnWarning();
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import Phosphor.Settings
            import Phosphor.Style as Style
            Window {
                width: 400
                height: 100
                Item {
                    objectName: "outside"
                }
                SettingsFlickable {
                    objectName: "page"
                    anchors.fill: parent
                    naturalContentHeight: rows.height
                    Style.Popup {
                        id: popup
                        objectName: "popup"
                        focus: true
                        width: 20
                        height: 20
                    }
                    Column {
                        id: rows
                        Repeater {
                            model: 10
                            Style.Button {
                                required property int index
                                objectName: "button" + index
                                text: String(index)
                                onClicked: popup.open()
                            }
                        }
                        Style.SpinBox {
                            objectName: "number"
                        }
                        Item {
                            objectName: "plain"
                            activeFocusOnTab: true
                            width: 20
                            height: 20
                        }
                    }
                }
            })",
                          QUrl());
        const std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto* const window = qobject_cast<QQuickWindow*>(root.get());
        window->show();
        QVERIFY(QTest::qWaitForWindowActive(window));
        auto* const page = window->findChild<QQuickItem*>(QStringLiteral("page"));
        QVERIFY(QQuickTest::qWaitForPolish(window));

        const auto isInView = [window, page](const char* name) {
            const QQuickItem* const item = window->activeFocusItem();
            const QRectF place = item->mapRectToItem(page, QRectF(0, 0, item->width(), item->height()));
            return item->objectName() == QLatin1String(name) && place.top() >= 0 && place.bottom() <= page->height();
        };
        for (int i = 0; i < 10; ++i) {
            QTest::keyClick(window, Qt::Key_Tab);
        }
        QTRY_VERIFY(isInView("button9"));
        for (int i = 0; i < 9; ++i) {
            QTest::keyClick(window, Qt::Key_Backtab);
        }
        QTRY_VERIFY(isInView("button0"));

        // A press on a button that the lower edge cuts moves nothing, and a window that is active again does not.
        const QList<QQuickItem*> rows =
            window->findChild<QQuickItem*>(QStringLiteral("number"))->parentItem()->childItems();
        const auto button = [&rows](const char* name) {
            return *std::ranges::find(rows, QLatin1String(name), &QQuickItem::objectName);
        };
        const QQuickItem* const cut = button("button4");
        const double place = std::round(cut->y() + cut->height() / 2 - page->height());
        QVERIFY(place > 0);
        page->setProperty("contentY", place);
        QVERIFY(QQuickTest::qWaitForPolish(window));
        QTest::mouseClick(window, Qt::LeftButton, {}, {5, 98});
        QTest::qWait(20);
        // Its popup has the focus now, and gives it back.
        const auto* const popup = window->findChild<QObject*>(QStringLiteral("popup"));
        QTRY_VERIFY(popup->property("opened").toBool());
        QVERIFY(window->activeFocusItem() != cut);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_COMPARE(window->activeFocusItem(), cut);
        QTest::qWait(20);
        QCOMPARE(page->property("contentY").toReal(), place);
        // The Tab key from a different part of the window shows the last control again.
        window->findChild<QQuickItem*>(QStringLiteral("outside"))->forceActiveFocus();
        const_cast<QQuickItem*>(cut)->forceActiveFocus(Qt::TabFocusReason);
        QTRY_VERIFY(isInView("button4"));

        // A number field, the text of which has the focus, and an item that is no control
        for (const char* const name : {"plain", "number"}) {
            page->setProperty("contentY", 0);
            auto* const item = window->findChild<QQuickItem*>(QLatin1String(name));
            item->forceActiveFocus(Qt::TabFocusReason);
            QTRY_VERIFY(page->property("contentY").toReal() > 100);
        }
        page->setProperty("contentY", 0);
        QWindow other;
        other.show();
        other.requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(&other));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QTest::qWait(20);
        QCOMPARE(page->property("contentY").toReal(), 0.0);

        // The search waits for a row that comes later, and the focus does not end its wait.
        QMetaObject::invokeMethod(page, "revealAnchor", Q_ARG(QVariant, QStringLiteral("late")));
        button("button9")->forceActiveFocus(Qt::OtherFocusReason);
        QTest::qWait(20);
        QCOMPARE(page->property("_pendingRevealAnchor"), QVariant(QStringLiteral("late")));
        QCOMPARE(page->property("contentY").toReal(), 0.0);
    }

    void anAddressOpensItsRow_data()
    {
        QTest::addColumn<bool>("isReduced");
        QTest::addColumn<QStringList>("addresses");
        QTest::addColumn<bool>("staysOpen");
        QTest::addColumn<bool>("isSlow");
        for (const bool isReduced : {false, true}) {
            const auto row = [isReduced](const char* name, const QStringList& addresses, bool staysOpen,
                                         bool isSlow = false) {
                QTest::addRow("%s, %s motion", name, isReduced ? "reduced" : "normal")
                    << isReduced << addresses << staysOpen << isSlow;
            };
            row("one address", {QStringLiteral("second")}, true);
            row("one address on a slow computer", {QStringLiteral("second")}, true, true);
            row("two addresses at once", {QStringLiteral("first"), QStringLiteral("second")}, true);
            row("a setting that stays hidden", {QStringLiteral("hidden")}, false);
            row("a hidden setting after another", {QStringLiteral("first"), QStringLiteral("hidden")}, false);
        }
    }

    // The search goes to a setting in a closed row. The rows of it have no height yet when the row opens.
    void anAddressOpensItsRow()
    {
        QFETCH(bool, isReduced);
        QFETCH(QStringList, addresses);
        QFETCH(bool, staysOpen);
        QFETCH(bool, isSlow);
        QTest::failOnWarning();
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import Phosphor.Design
            import Phosphor.Settings
            Window {
                id: root
                required property bool isReduced
                width: 400
                height: 300
                Component.onCompleted: Motion.reduced = root.isReduced
                SettingsFlickable {
                    id: page
                    objectName: "page"
                    anchors.fill: parent
                    naturalContentHeight: rows.height
                    Column {
                        id: rows
                        width: page.width
                        Item {
                            width: 1
                            height: 400
                        }
                        ExpandRow {
                            objectName: "row"
                            text: "Limits"
                            Repeater {
                                model: ["first", "second", "hidden"]
                                Item {
                                    id: setting
                                    required property string modelData
                                    objectName: modelData
                                    visible: modelData !== "hidden"
                                    width: 100
                                    height: 60
                                    Component.onCompleted: page.registerSearchAnchor(modelData, setting)
                                }
                            }
                        }
                        Item {
                            objectName: "below"
                            width: 1
                            height: 40
                        }
                    }
                }
            })",
                          QUrl());
        const std::unique_ptr<QObject> root(
            component.createWithInitialProperties({{QStringLiteral("isReduced"), isReduced}}));
        QVERIFY2(root, qPrintable(component.errorString()));
        auto* const window = qobject_cast<QQuickWindow*>(root.get());
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto* const page = window->findChild<QQuickItem*>(QStringLiteral("page"));
        QVERIFY(QQuickTest::qWaitForPolish(window));
        const auto* const row = window->findChild<QQuickItem*>(QStringLiteral("row"));
        QVERIFY(!row->property("expanded").toBool());

        for (const QString& address : std::as_const(addresses)) {
            QVERIFY(QMetaObject::invokeMethod(page, "revealAnchor", Q_ARG(QVariant, address)));
            QVERIFY(row->property("expanded").toBool());
        }
        const auto items = page->property("_searchAnchors").toMap();
        const auto* const target = items.value(addresses.last()).value<QQuickItem*>();
        QVERIFY(target);
        QCOMPARE(target->isVisible(), staysOpen);
        if (isSlow) {
            // The wait for the row ends while nothing moves.
            QTest::qWait(20);
            QThread::msleep(300);
        }

        QTRY_VERIFY(!page->property("_revealPendingItem").value<QQuickItem*>());
        QCOMPARE(row->property("expanded").toBool(), staysOpen);
        if (staysOpen) {
            const auto placeInPage = [target, page] {
                return target->mapRectToItem(page, QRectF(0, 0, target->width(), target->height()));
            };
            QTRY_VERIFY(placeInPage().top() >= 0 && placeInPage().bottom() <= page->height());
            // The setting is in view, so the page does not move when something below it grows.
            window->findChild<QQuickItem*>(QStringLiteral("below"))->setHeight(400);
            QTest::qWait(400);
            QVERIFY2(placeInPage().top() > 100, qPrintable(QString::number(placeInPage().top())));
            QVERIFY(placeInPage().bottom() <= page->height());
        }
    }

    void anAddressKeepsTheTabsInView_data()
    {
        QTest::addColumn<QString>("address");
        QTest::addColumn<int>("start");
        QTest::addColumn<int>("end");
        // The page is 300 high, and its top margin is above 0.
        QTest::newRow("the first setting, taller than the page") << QStringLiteral("whole") << -1 << -1;
        QTest::newRow("a setting that fits") << QStringLiteral("near") << -1 << -1;
        QTest::newRow("a setting that fits, from below") << QStringLiteral("near") << 600 << -1;
        QTest::newRow("a setting in view of a moved page") << QStringLiteral("far") << 500 << 500;
        QTest::newRow("a setting below the view") << QStringLiteral("far") << -1 << 684;
        QTest::newRow("the second setting, cut by the lower edge") << QStringLiteral("second") << -1 << 54;
        QTest::newRow("a setting that the lower edge cuts") << QStringLiteral("cut") << -1 << 244;
    }

    // The search opens a page with tabs. The user must see them, and a setting in view must not move.
    void anAddressKeepsTheTabsInView()
    {
        QFETCH(QString, address);
        QFETCH(int, start);
        QFETCH(int, end);
        QTest::failOnWarning();
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import Phosphor.Settings
            Window {
                width: 400
                height: 300
                SettingsFlickable {
                    objectName: "page"
                    anchors.fill: parent
                    naturalContentHeight: 1500
                    component Setting: Item {
                        required property string address
                        width: 200
                        height: 60
                    }
                    Setting { address: "whole"; y: 60; height: 1400 }
                    Setting { address: "second"; y: 70; height: 250 }
                    Setting { address: "near"; y: 200 }
                    Setting { address: "cut"; y: 260 }
                    Setting { address: "far"; y: 700 }
                }
            })",
                          QUrl());
        const std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto* const window = qobject_cast<QQuickWindow*>(root.get());
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto* const page = window->findChild<QQuickItem*>(QStringLiteral("page"));
        const auto* const frame = window->findChild<QQuickItem*>(QStringLiteral("revealHighlight"));
        QVERIFY(page && frame);
        const qreal top = -page->property("topMargin").toReal();
        const auto place = [top](int y) {
            return y < 0 ? top : qreal(y);
        };
        const QList<QQuickItem*> items = page->property("contentItem").value<QQuickItem*>()->childItems();
        for (QQuickItem* const item : items) {
            if (const QVariant name = item->property("address"); name.isValid()) {
                QMetaObject::invokeMethod(page, "registerSearchAnchor", Q_ARG(QVariant, name),
                                          Q_ARG(QVariant, QVariant::fromValue(item)));
            }
        }
        QVERIFY(page->setProperty("contentY", place(start)));

        QVERIFY(QMetaObject::invokeMethod(page, "revealAnchor", Q_ARG(QVariant, address)));
        QTRY_VERIFY(frame->isVisible());
        QTRY_VERIFY(!frame->isVisible());
        QCOMPARE(page->property("contentY").toReal(), place(end));
    }

    // An item that stays in view covers a part of the page. A setting behind it is not in view.
    void aPageKeepsItsSettingsClearOfAnItemThatStaysInView()
    {
        QTest::failOnWarning();
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import Phosphor.Settings
            import Phosphor.Style as Style
            Window {
                width: 400
                height: 300
                Item {
                    objectName: "outside"
                }
                SettingsFlickable {
                    id: page
                    objectName: "page"
                    anchors.fill: parent
                    naturalContentHeight: 1500
                    coveredTop: cover.height
                    component Setting: Style.Button {
                        id: setting
                        width: 200
                        height: 60
                        Component.onCompleted: page.registerSearchAnchor(text, setting)
                    }
                    Setting { objectName: "tall"; text: "tall"; y: 160; height: 400 }
                    Setting { objectName: "near"; text: "near"; y: 200 }
                    // This one does not tell why it gets the focus.
                    Item {
                        id: plain
                        objectName: "plain"
                        y: 540
                        width: 20
                        height: 20
                        Component.onCompleted: page.registerSearchAnchor("plain", plain)
                    }
                    Setting { objectName: "far"; text: "far"; y: 700 }
                    Item {
                        id: cover
                        y: Math.max(30, page.contentY)
                        width: 400
                        height: 100
                    }
                }
            })",
                          QUrl());
        const std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto* const window = qobject_cast<QQuickWindow*>(root.get());
        window->show();
        QVERIFY(QTest::qWaitForWindowActive(window));
        auto* const page = window->findChild<QQuickItem*>(QStringLiteral("page"));
        const auto* const frame = window->findChild<QQuickItem*>(QStringLiteral("revealHighlight"));
        auto* const outside = window->findChild<QQuickItem*>(QStringLiteral("outside"));
        QVERIFY(page && frame && outside);
        const qreal start = -page->property("topMargin").toReal();

        struct Case
        {
            const char* setting;
            qreal from;
            qreal byAddress;
            qreal byFocus;
        };
        // The focus leaves 8 above a control and below it, and an address leaves 16 above its setting.
        for (const Case& c :
             {Case{"far", 640, 584, 592}, Case{"far", 500, 500, 500}, Case{"far", 400, 584, 468},
              Case{"far", start, 584, 468}, Case{"near", 600, start, 92}, Case{"near", start, start, start},
              Case{"tall", 600, start, 52}, Case{"plain", 500, 424, 432}}) {
            const QByteArray name = QByteArray(c.setting) + " from " + QByteArray::number(c.from);
            QVERIFY(page->setProperty("contentY", c.from));
            window->findChild<QQuickItem*>(QLatin1String(c.setting))->forceActiveFocus(Qt::BacktabFocusReason);
            QCOMPARE(window->activeFocusItem()->objectName(), QLatin1String(c.setting));
            QTRY_COMPARE_WITH_TIMEOUT(page->property("contentY").toReal(), c.byFocus, 1000);
            QTest::qWait(20);
            QVERIFY2(page->property("contentY").toReal() == c.byFocus, name.constData());
            outside->forceActiveFocus();
            QCOMPARE(window->activeFocusItem(), outside);

            QVERIFY(page->setProperty("contentY", c.from));
            QVERIFY(QMetaObject::invokeMethod(page, "revealAnchor", Q_ARG(QVariant, QLatin1String(c.setting))));
            QTRY_VERIFY(frame->isVisible());
            QTRY_VERIFY(!frame->isVisible());
            QVERIFY2(page->property("contentY").toReal() == c.byAddress, name.constData());
        }
    }

    // A part of the page above the setting can appear while the frame around the setting shows.
    void theFrameStaysAroundItsSetting()
    {
        QTest::failOnWarning();
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import Phosphor.Settings
            Window {
                width: 400
                height: 300
                SettingsFlickable {
                    id: page
                    objectName: "page"
                    anchors.fill: parent
                    naturalContentHeight: rows.height
                    Column {
                        id: rows
                        width: page.width
                        Item {
                            objectName: "above"
                            width: 1
                            height: 100
                        }
                        Item {
                            id: setting
                            objectName: "setting"
                            width: 200
                            height: 60
                            Component.onCompleted: page.registerSearchAnchor("setting", setting)
                        }
                        Item {
                            width: 1
                            height: 900
                        }
                    }
                }
            })",
                          QUrl());
        const std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto* const window = qobject_cast<QQuickWindow*>(root.get());
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto* const page = window->findChild<QQuickItem*>(QStringLiteral("page"));
        const auto* const setting = window->findChild<QQuickItem*>(QStringLiteral("setting"));
        const auto* const frame = window->findChild<QQuickItem*>(QStringLiteral("revealHighlight"));
        QVERIFY(page && setting && frame);

        QVERIFY(QMetaObject::invokeMethod(page, "revealAnchor", Q_ARG(QVariant, QStringLiteral("setting"))));
        QTRY_VERIFY(frame->isVisible());
        QCOMPARE(frame->position(), QPointF(0, 100));
        window->findChild<QQuickItem*>(QStringLiteral("above"))->setHeight(180);
        QTRY_COMPARE(setting->y(), 180.0);
        QTRY_COMPARE(frame->y(), 180.0);
        QCOMPARE(frame->size(), QSizeF(200, 60));
        // The setting is still in view, so the page does not scroll again.
        QTRY_VERIFY(!frame->isVisible());
        QVERIFY(page->property("contentY").toReal() < 100);
    }

    void noKirigamiOrLegacyControlQml()
    {
        const QDir sourceDir(QString::fromUtf8(PHOSPHOR_SETTINGS_SOURCE_DIR));
        const QStringList files = QString::fromUtf8(PHOSPHOR_SETTINGS_QML_FILES).split(QLatin1Char('|'));
        QVERIFY(files.size() >= 15);

        // Only C++ foreign types from org.phosphor.control may be referenced.
        static const QSet<QString> allowedControlTypes{
            QStringLiteral("AccessibleExpansion"),  QStringLiteral("ApplicationController"),
            QStringLiteral("ConfigPageController"), QStringLiteral("ExtensionSlotModel"),
            QStringLiteral("FontFamilies"),         QStringLiteral("LocalizedContext"),
            QStringLiteral("ModuleHost"),           QStringLiteral("ModulePlaceholderPage"),
            QStringLiteral("ModuleReleaseNotes"),   QStringLiteral("Notice"),
            QStringLiteral("PageController"),       QStringLiteral("PageRegistry"),
            QStringLiteral("PageToggle"),           QStringLiteral("ShortcutTableModel"),
            QStringLiteral("SidebarRows"),          QStringLiteral("StagingDomain"),
            QStringLiteral("TabExtensionModel"),
        };
        static const QRegularExpression controlImportRe(
            QStringLiteral("\\bimport\\s+org\\.phosphor\\.control\\b(?:[ \\t]+[\\d.]+)?(?:[ \\t]+as[ \\t]+(\\w+))?"));
        static const QRegularExpression qualifiedTypeRe(QStringLiteral("\\bPhosphorControl\\.([A-Z]\\w*)\\b"));

        for (const QString& relPath : files) {
            QFile file(sourceDir.filePath(relPath));
            QVERIFY2(file.open(QIODevice::ReadOnly | QIODevice::Text), qPrintable(file.fileName()));
            const QString content = QString::fromUtf8(file.readAll());

            QVERIFY2(!content.contains(QLatin1String("org.kde.kirigami"), Qt::CaseInsensitive),
                     qPrintable(relPath + QStringLiteral(" imports org.kde.kirigami")));
            QVERIFY2(!content.contains(QLatin1String("Kirigami.")),
                     qPrintable(relPath + QStringLiteral(" references Kirigami")));
            QVERIFY2(!content.contains(QLatin1String("org.phosphor.animation")),
                     qPrintable(relPath + QStringLiteral(" imports org.phosphor.animation")));
            QVERIFY2(!content.contains(QLatin1String("QtQuick.Controls")),
                     qPrintable(relPath + QStringLiteral(" imports QtQuick.Controls instead of Phosphor.Style")));

            for (const auto& match : controlImportRe.globalMatch(content)) {
                QVERIFY2(match.hasCaptured(1) && match.captured(1) == QLatin1String("PhosphorControl"),
                         qPrintable(relPath + QStringLiteral(" must qualify org.phosphor.control as PhosphorControl")));
            }
            for (const auto& match : qualifiedTypeRe.globalMatch(content)) {
                const QString typeName = match.captured(1);
                QVERIFY2(allowedControlTypes.contains(typeName),
                         qPrintable(relPath + QStringLiteral(" references non-foreign org.phosphor.control type ")
                                    + typeName));
            }
        }
    }
};

QTEST_MAIN(TestSettingsLoad)
#include "test_settings_load.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// End-to-end behavioral tests for the Phosphor.Settings QML shell components
// using real C++ PhosphorControl types on the offscreen platform.

#include "QmlScene.h"

#include <PhosphorControl/ApplicationController.h>
#include <PhosphorControl/ConfigFileEntry.h>
#include <PhosphorControl/ModuleHost.h>
#include <PhosphorControl/ModulePlaceholderPage.h>
#include <PhosphorControl/Notice.h>
#include <PhosphorControl/PageController.h>
#include <PhosphorControl/PageRegistry.h>
#include <PhosphorControl/PageToggle.h>
#include <PhosphorControl/ShortcutTable.h>
#include <PhosphorControl/ShortcutTableModel.h>
#include <PhosphorControl/StagingDomain.h>

#include <QAccessible>
#include <QDir>
#include <QFile>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlIncubationController>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include <atomic>
#include <memory>

Q_IMPORT_QML_PLUGIN(Phosphor_SettingsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_controlPlugin)

namespace {

class TestPageController final : public PhosphorControl::PageController
{
    Q_OBJECT
public:
    explicit TestPageController(const QString& id, QObject* parent = nullptr)
        : PageController(id, parent)
    {
    }

    bool isDirty() const override
    {
        return m_dirty;
    }

    void setDirty(bool dirty)
    {
        if (m_dirty == dirty) {
            return;
        }
        m_dirty = dirty;
        Q_EMIT dirtyChanged();
    }

    void setFailApply(bool fail, const QString& error = {})
    {
        m_failApply = fail;
        m_applyError = error;
    }

    void apply() override
    {
        ++m_applyCalls;
        if (m_failApply) {
            Q_EMIT applyResult(false, m_applyError);
            return;
        }
        setDirty(false);
        Q_EMIT applyResult(true, {});
    }

    void discard() override
    {
        ++m_discardCalls;
        setDirty(false);
        Q_EMIT discardResult(true, {});
    }

    int applyCalls() const
    {
        return m_applyCalls;
    }
    int discardCalls() const
    {
        return m_discardCalls;
    }

private:
    bool m_dirty = false;
    bool m_failApply = false;
    QString m_applyError;
    int m_applyCalls = 0;
    int m_discardCalls = 0;
};

class TestDomain final : public PhosphorControl::StagingDomain
{
    Q_OBJECT
public:
    explicit TestDomain(QObject* parent = nullptr)
        : StagingDomain(parent)
    {
    }

    bool isDirty() const override
    {
        return m_dirty;
    }

    void setDirty(bool dirty)
    {
        if (m_dirty == dirty) {
            return;
        }
        m_dirty = dirty;
        Q_EMIT dirtyChanged();
    }

    void apply() override
    {
        setDirty(false);
        Q_EMIT applyResult(true, {});
    }

    void discard() override
    {
        setDirty(false);
        Q_EMIT discardResult(true, {});
    }

private:
    bool m_dirty = false;
};

class TestPlaceholderPage final : public PhosphorControl::ModulePlaceholderPage
{
    Q_OBJECT
public:
    explicit TestPlaceholderPage(QObject* parent = nullptr)
        : ModulePlaceholderPage(QStringLiteral("mod-a:main"), parent)
    {
    }

    QString moduleName() const override
    {
        return m_name;
    }
    bool failed() const override
    {
        return m_failed;
    }
    bool disabledAfterCrash() const override
    {
        return m_disabled;
    }
    bool incompatible() const override
    {
        return m_incompatible;
    }
    QString hostDisplayName() const override
    {
        return m_hostName;
    }
    QString reason() const override
    {
        return m_reason;
    }
    bool canRetry() const override
    {
        return m_canRetry;
    }
    void retry() override
    {
        ++m_retryCount;
    }

    void setState(bool failed, bool disabled, bool incompatible, bool canRetry, const QString& reason)
    {
        m_failed = failed;
        m_disabled = disabled;
        m_incompatible = incompatible;
        m_canRetry = canRetry;
        m_reason = reason;
        Q_EMIT moduleStateChanged();
    }

    int retryCount() const
    {
        return m_retryCount;
    }

private:
    QString m_name = QStringLiteral("Alpha");
    QString m_hostName = QStringLiteral("Test Host");
    QString m_reason;
    bool m_failed = false;
    bool m_disabled = false;
    bool m_incompatible = false;
    bool m_canRetry = true;
    int m_retryCount = 0;
};

class TestShortcutProvider final : public QObject, public PhosphorControl::IShortcutTableProvider
{
    Q_OBJECT
public:
    explicit TestShortcutProvider(QObject* parent = nullptr)
        : QObject(parent)
    {
        m_entries = {
            PhosphorControl::ShortcutTableEntry{
                .moduleId = QStringLiteral("mod-a"),
                .source = QStringLiteral("Alpha"),
                .subject = QStringLiteral("Windows"),
                .actionId = QStringLiteral("tile-left"),
                .label = QStringLiteral("Move left"),
                .sequence = QStringLiteral("Meta+Left"),
                .defaultSequence = QStringLiteral("Meta+Left"),
                .editable = true,
                .metadata = {},
                .order = 0,
            },
            PhosphorControl::ShortcutTableEntry{
                .moduleId = QStringLiteral("mod-b"),
                .source = QStringLiteral("Beta"),
                .subject = QStringLiteral("Windows"),
                .actionId = QStringLiteral("tile-right"),
                .label = QStringLiteral("Move right"),
                .sequence = QStringLiteral("Meta+Right"),
                .defaultSequence = QStringLiteral("Meta+Right"),
                .editable = true,
                .metadata = {},
                .order = 1,
            },
        };
    }

    QList<PhosphorControl::ShortcutTableEntry> shortcutTableEntries() const override
    {
        return m_entries;
    }

    bool setShortcutSequence(const QString& actionId, const QString& sequence) override
    {
        for (auto& entry : m_entries) {
            if (entry.actionId == actionId) {
                entry.sequence = sequence;
                return true;
            }
        }
        return false;
    }

    bool resetShortcut(const QString& actionId) override
    {
        for (auto& entry : m_entries) {
            if (entry.actionId == actionId) {
                entry.sequence = entry.defaultSequence;
                return true;
            }
        }
        return false;
    }

private:
    QList<PhosphorControl::ShortcutTableEntry> m_entries;
};

QUrl writeTempQml(const QTemporaryDir& dir, const QString& fileName, const QByteArray& content)
{
    QFile file(dir.filePath(fileName));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return {};
    }
    file.write(content);
    file.close();
    return QUrl::fromLocalFile(file.fileName());
}

} // namespace

class TestSettingsShellWindow : public QObject
{
    Q_OBJECT

private:
    // Two open categories with six pages each, and twelve pages below them. Gives the 24 pages.
    static QList<TestPageController*> registerFocusPages(PhosphorControl::ApplicationController& app)
    {
        const QString top = QStringLiteral("@category/all");
        app.registerPage(new TestPageController(top, &app), {}, QStringLiteral("Pages"), {});
        for (const auto& group : {QStringLiteral("group-a"), QStringLiteral("group-b")}) {
            app.registerPage(new TestPageController(group, &app), top, group, {}, {}, true);
        }
        QList<TestPageController*> pages;
        for (int i = 0; i < 24; ++i) {
            const QString id = QStringLiteral("page-%1").arg(i);
            const QString parent = i < 6 ? QStringLiteral("group-a") : i < 12 ? QStringLiteral("group-b") : top;
            pages.append(new TestPageController(id, &app));
            app.registerPage(pages.last(), parent, QStringLiteral("Page %1").arg(i),
                             QUrl(QStringLiteral("qrc:/no-page.qml")));
        }
        app.setCurrentPageId(QStringLiteral("page-0"));
        return pages;
    }

    static QQuickItem* sidebarRow(const QmlScene& scene, const QString& text)
    {
        for (QQuickItem* item : QmlScene::withProperty(scene.item(QStringLiteral("sidebarNavList")), "isCurrent")) {
            if (item->isVisible() && item->property("visualFocus").isValid()
                && item->property("text").toString() == text) {
                return item;
            }
        }
        return nullptr;
    }

    static constexpr const char* focusScene =
        "import QtQuick\n"
        "import Phosphor.Settings\n"
        "Window {\n"
        "    width: 300\n"
        "    height: 240\n"
        "    SettingsSidebar {\n"
        "        objectName: \"testSidebar\"\n"
        "        anchors.fill: parent\n"
        "        controller: testApp\n"
        "        searchEnabled: false\n"
        "        dirtyBadges: true\n"
        "    }\n"
        "}\n";

private Q_SLOTS:
    void initTestCase()
    {
        if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
            QQuickStyle::setStyle(QStringLiteral("Phosphor.Style"));
        }
    }

    void windowNavigationHistoryAndCloseFlow()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QUrl pageAUrl =
            writeTempQml(tempDir, QStringLiteral("PageA.qml"),
                         "import QtQuick\n"
                         "import Phosphor.Settings\n"
                         "SettingsFlickable {\n"
                         "    id: page\n"
                         "    required property QtObject controller\n"
                         "    required property QtObject settingsApp\n"
                         "    property string lastAnchor: \"\"\n"
                         "    property int buildCount: 1\n"
                         "    function revealAnchor(anchor) { lastAnchor = anchor; }\n"
                         "    objectName: \"loadedPageA\"\n"
                         "    contentWidth: width\n"
                         "    naturalContentHeight: 600\n"
                         "    Item { id: target; objectName: \"anchorTarget\"; y: 300; width: 200; height: 40 }\n"
                         "}\n");
        const QUrl pageBUrl = writeTempQml(tempDir, QStringLiteral("PageB.qml"),
                                           "import QtQuick\n"
                                           "Item { objectName: \"loadedPageB\"; property QtObject controller; "
                                           "property QtObject settingsApp }\n");
        QVERIFY(pageAUrl.isValid());
        QVERIFY(pageBUrl.isValid());

        PhosphorControl::ApplicationController app;
        auto* categoryCtrl = new TestPageController(QStringLiteral("@category/general"), &app);
        auto* groupCtrl = new TestPageController(QStringLiteral("group-a"), &app);
        auto* pageACtrl = new TestPageController(QStringLiteral("page-a"), &app);
        auto* pageBCtrl = new TestPageController(QStringLiteral("page-b"), &app);

        app.registerPage(categoryCtrl, {}, QStringLiteral("General"), {});
        app.registerPage(groupCtrl, QStringLiteral("@category/general"), QStringLiteral("Display"), {},
                         QStringLiteral("screen"));
        app.registerPage(pageACtrl, QStringLiteral("group-a"), QStringLiteral("Alpha"), pageAUrl,
                         QStringLiteral("tune"));
        app.registerPage(pageBCtrl, QStringLiteral("group-a"), QStringLiteral("Beta"), pageBUrl,
                         QStringLiteral("window"));
        app.registry()->setPassesContext(QStringLiteral("page-a"), true);
        app.setCurrentPageId(QStringLiteral("page-a"));

        auto* groupToggle = new PhosphorControl::PageToggle(&app);
        groupToggle->setChecked(true);
        QVERIFY(app.setPageToggle(QStringLiteral("group-a"), groupToggle));

        auto* notice = new PhosphorControl::Notice(&app);
        notice->setText(QStringLiteral("Service stopped"));
        notice->setSeverity(PhosphorControl::Notice::Severity::Warning);
        QVERIFY(app.addNotice(notice));

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "SettingsAppWindow {\n"
                       "    id: win\n"
                       "    controller: testApp\n"
                       "    closePromptShowsApply: true\n"
                       "    hostStatusMessage: \"Host service is stopped\"\n"
                       "    width: 1000\n"
                       "    height: 700\n"
                       "    sidebar.badgeCounts: ({ \"page-b\": 2 })\n"
                       "}\n"));

        // Page A loaded asynchronously with passesContext.
        QTRY_VERIFY(scene.item(QStringLiteral("loadedPageA")) != nullptr);
        QQuickItem* loadedA = scene.item(QStringLiteral("loadedPageA"));
        QCOMPARE(loadedA->property("controller").value<QObject*>(), pageACtrl);
        QCOMPARE(loadedA->property("settingsApp").value<QObject*>(), &app);

        // Deep-link anchor reveal reaches PageA.
        app.setPendingAnchor(QStringLiteral("page-a"), QStringLiteral("anchorTarget"));
        QTRY_COMPARE(loadedA->property("lastAnchor").toString(), QStringLiteral("anchorTarget"));

        // Breadcrumbs show parent / current.
        QQuickItem* currentCrumb = scene.item(QStringLiteral("breadcrumbCurrent"));
        QVERIFY(currentCrumb != nullptr);
        QCOMPARE(currentCrumb->property("text").toString(), QStringLiteral("Alpha"));

        // Sidebar initializes into virtual drill parent "group-a" (id !== title "Display"),
        // exposes registry id as currentParentId, and drills out when its PageToggle turns off.
        QObject* sidebarObj = scene.root()->property("sidebar").value<QObject*>();
        QVERIFY(sidebarObj != nullptr);
        QTRY_COMPARE(sidebarObj->property("currentParentId").toString(), QStringLiteral("group-a"));
        groupToggle->setChecked(false);
        QTRY_COMPARE(sidebarObj->property("currentParentId").toString(), QString());
        groupToggle->setChecked(true);
        QMetaObject::invokeMethod(sidebarObj, "drillInto", Q_ARG(QString, QStringLiteral("group-a")));
        QTRY_COMPARE(sidebarObj->property("currentParentId").toString(), QStringLiteral("group-a"));

        // Notice banner and host status banner are visible.
        QQuickItem* noticeItem = scene.item(QStringLiteral("notice"));
        QVERIFY(noticeItem != nullptr);
        QVERIFY(noticeItem->isVisible());
        QQuickItem* hostBanner = scene.item(QStringLiteral("hostStatusNotice"));
        QVERIFY(hostBanner != nullptr);
        QVERIFY(hostBanner->isVisible());

        // Passive toast notification via controller.notify().
        app.notify(QStringLiteral("Saved profile"));
        QQuickItem* toast = scene.item(QStringLiteral("passiveNotificationToast"));
        QVERIFY(toast != nullptr);
        QCOMPARE(toast->property("shown").toBool(), true);
        QCOMPARE(toast->property("text").toString(), QStringLiteral("Saved profile"));

        // Navigate to page-b, then verify Alt+Left/Right and holdHistoryInput.
        app.setCurrentPageId(QStringLiteral("page-b"));
        QTRY_VERIFY(scene.item(QStringLiteral("loadedPageB")) != nullptr);
        QVERIFY(app.canGoBack());

        QObject holdOwner;
        QMetaObject::invokeMethod(scene.root(), "holdHistoryInput", Q_ARG(QObject*, &holdOwner));
        QCOMPARE(scene.root()->property("historyInputHeld").toBool(), true);

        scene.key(Qt::Key_Left, Qt::AltModifier);
        QCOMPARE(app.currentPageId(), QStringLiteral("page-b"));

        QMetaObject::invokeMethod(scene.root(), "releaseHistoryInput", Q_ARG(QObject*, &holdOwner));
        QCOMPARE(scene.root()->property("historyInputHeld").toBool(), false);

        scene.key(Qt::Key_Left, Qt::AltModifier);
        QTRY_COMPARE(app.currentPageId(), QStringLiteral("page-a"));

        scene.key(Qt::Key_Right, Qt::AltModifier);
        QTRY_COMPARE(app.currentPageId(), QStringLiteral("page-b"));

        // Sidebar compact collapse on narrow width.
        scene.window()->resize(600, 700);
        QTRY_COMPARE(scene.root()->property("sidebarCompact").toBool(), true);
        scene.window()->resize(1000, 700);
        QTRY_COMPARE(scene.root()->property("sidebarCompact").toBool(), false);

        // Dirty state reveals UnsavedChangesFooter and updates sidebar dirty count.
        pageACtrl->setDirty(true);
        QTRY_VERIFY(app.isDirty());
        QQuickItem* applyBtn = scene.item(QStringLiteral("applyChangesButton"));
        QVERIFY(applyBtn != nullptr);
        QTRY_VERIFY(applyBtn->isVisible());

        // Async close flow: failed apply keeps window open and emits applyOnCloseFailed.
        pageACtrl->setFailApply(true, QStringLiteral("Disk full"));
        QSignalSpy applyFailSpy(scene.root(), SIGNAL(applyOnCloseFailed(QVariant, QVariant)));
        QVERIFY(applyFailSpy.isValid());

        scene.window()->close();
        QObject* closeDialog = scene.root()->property("closeDialog").value<QObject*>();
        QVERIFY(closeDialog != nullptr);
        QTRY_COMPARE(closeDialog->property("visible").toBool(), true);

        QMetaObject::invokeMethod(closeDialog, "applyConfirmed");
        QTRY_COMPARE(applyFailSpy.count(), 1);
        QVERIFY(scene.window()->isVisible());

        // Successful apply on close closes the window.
        pageACtrl->setFailApply(false);
        QMetaObject::invokeMethod(closeDialog, "applyConfirmed");
        QTRY_COMPARE(scene.window()->isVisible(), false);
        QCOMPARE(app.isDirty(), false);
    }

    void extensionsTabsAndColumns()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QUrl okExtUrl = writeTempQml(tempDir, QStringLiteral("OkExt.qml"),
                                           "import QtQuick\n"
                                           "import Phosphor.Design\n"
                                           "Item {\n"
                                           "    required property QtObject domain\n"
                                           "    property QtObject settingsApp: null\n"
                                           "    property bool sectionShown: true\n"
                                           "    objectName: \"okExtBody\"\n"
                                           "    implicitWidth: 100\n"
                                           "    implicitHeight: 32\n"
                                           "}\n");
        const QUrl colExtUrl = writeTempQml(tempDir, QStringLiteral("ColExt.qml"),
                                            "import QtQuick\n"
                                            "Item {\n"
                                            "    required property QtObject domain\n"
                                            "    property QtObject settingsApp: null\n"
                                            "    property real cellWidth: 0\n"
                                            "    objectName: \"colExtControl\"\n"
                                            "    implicitWidth: 80\n"
                                            "    implicitHeight: 28\n"
                                            "}\n");
        QVERIFY(okExtUrl.isValid());
        QVERIFY(colExtUrl.isValid());

        PhosphorControl::ApplicationController app;
        auto* domainA = new TestDomain(&app);
        auto* domainB = new TestDomain(&app);

        QVERIFY(app.setExtensionProvider(&app, [&](const QString& pageId, const QString& slot) -> QVariantList {
            if (pageId != QLatin1String("mod-a:main")) {
                return {};
            }
            if (slot == QLatin1String("after:anchor")) {
                return {
                    QVariantMap{
                        {QStringLiteral("id"), QStringLiteral("mod-b:sec-ok")},
                        {QStringLiteral("moduleId"), QStringLiteral("mod-b")},
                        {QStringLiteral("moduleName"), QStringLiteral("Beta")},
                        {QStringLiteral("name"), QStringLiteral("Beta section")},
                        {QStringLiteral("modulePageId"), QStringLiteral("mod-b:main")},
                        {QStringLiteral("qmlSource"), okExtUrl},
                        {QStringLiteral("domain"), QVariant::fromValue<QObject*>(domainA)},
                        {QStringLiteral("order"), 0},
                    },
                    QVariantMap{
                        {QStringLiteral("id"), QStringLiteral("mod-c:sec-fail")},
                        {QStringLiteral("moduleId"), QStringLiteral("mod-c")},
                        {QStringLiteral("moduleName"), QStringLiteral("Gamma")},
                        {QStringLiteral("name"), QStringLiteral("Gamma section")},
                        {QStringLiteral("modulePageId"), QStringLiteral("mod-c:main")},
                        {QStringLiteral("error"), QStringLiteral("Failed to load library")},
                        {QStringLiteral("moduleFailed"), true},
                        {QStringLiteral("disabledAfterCrash"), false},
                        {QStringLiteral("order"), 1},
                    },
                };
            }
            if (slot == QLatin1String("tabs")) {
                return {
                    QVariantMap{
                        {QStringLiteral("id"), QStringLiteral("mod-b:tab-ext")},
                        {QStringLiteral("moduleId"), QStringLiteral("mod-b")},
                        {QStringLiteral("moduleName"), QStringLiteral("Beta")},
                        {QStringLiteral("name"), QStringLiteral("Extra Tab")},
                        {QStringLiteral("modulePageId"), QStringLiteral("mod-b:main")},
                        {QStringLiteral("qmlSource"), okExtUrl},
                        {QStringLiteral("domain"), QVariant::fromValue<QObject*>(domainB)},
                        {QStringLiteral("order"), 10},
                    },
                };
            }
            if (slot == QLatin1String("columns")) {
                return {
                    QVariantMap{
                        {QStringLiteral("id"), QStringLiteral("mod-b:col-ok")},
                        {QStringLiteral("moduleId"), QStringLiteral("mod-b")},
                        {QStringLiteral("moduleName"), QStringLiteral("Beta")},
                        {QStringLiteral("name"), QStringLiteral("Mode A")},
                        {QStringLiteral("qmlSource"), colExtUrl},
                        {QStringLiteral("domain"), QVariant::fromValue<QObject*>(domainA)},
                        {QStringLiteral("order"), 0},
                    },
                    QVariantMap{
                        {QStringLiteral("id"), QStringLiteral("mod-c:col-fail")},
                        {QStringLiteral("moduleId"), QStringLiteral("mod-c")},
                        {QStringLiteral("moduleName"), QStringLiteral("Gamma")},
                        {QStringLiteral("name"), QStringLiteral("Mode B")},
                        {QStringLiteral("error"), QStringLiteral("Crashed")},
                        {QStringLiteral("moduleFailed"), true},
                        {QStringLiteral("disabledAfterCrash"), true},
                        {QStringLiteral("order"), 1},
                    },
                };
            }
            return {};
        }));

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import QtQuick.Layouts\n"
                       "import Phosphor.Settings\n"
                       "Window {\n"
                       "    width: 800\n"
                       "    height: 700\n"
                       "    SettingsFlickable {\n"
                       "        id: flick\n"
                       "        anchors.fill: parent\n"
                       "        contentWidth: width\n"
                       "        naturalContentHeight: col.implicitHeight\n"
                       "        ColumnLayout {\n"
                       "            id: col\n"
                       "            width: flick.width\n"
                       "            ExtensionSlot {\n"
                       "                id: extSlot\n"
                       "                objectName: \"extSlot\"\n"
                       "                Layout.fillWidth: true\n"
                       "                settingsApp: testApp\n"
                       "                pageId: \"mod-a:main\"\n"
                       "                slot: \"after:anchor\"\n"
                       "            }\n"
                       "            TabExtensionSlot {\n"
                       "                id: tabSlot\n"
                       "                objectName: \"tabSlot\"\n"
                       "                Layout.fillWidth: true\n"
                       "                settingsApp: testApp\n"
                       "                pageId: \"mod-a:main\"\n"
                       "                slot: \"tabs\"\n"
                       "                builtInTabs: [{\n"
                       "                    tabId: \"builtin-one\",\n"
                       "                    title: \"Built-in\",\n"
                       "                    order: 0,\n"
                       "                    tabComponent: builtInBody\n"
                       "                }]\n"
                       "            }\n"
                       "            ColumnExtensionSlot {\n"
                       "                id: colSlot\n"
                       "                objectName: \"colSlot\"\n"
                       "                Layout.fillWidth: true\n"
                       "                settingsApp: testApp\n"
                       "                pageId: \"mod-a:main\"\n"
                       "                slot: \"columns\"\n"
                       "                text: \"Gap\"\n"
                       "            }\n"
                       "        }\n"
                       "    }\n"
                       "    Component {\n"
                       "        id: builtInBody\n"
                       "        Item { objectName: \"builtInTabBody\"; implicitWidth: 100; implicitHeight: 40 }\n"
                       "    }\n"
                       "}\n"));

        // Verify ExtensionFrame direct-child objectName contract (checked by pagecheck.cpp).
        QTRY_VERIFY(scene.item(QStringLiteral("module-extension:mod-b:sec-ok")) != nullptr);
        QQuickItem* okFrame = scene.item(QStringLiteral("module-extension:mod-b:sec-ok"));
        QQuickItem* okCaption = nullptr;
        QQuickItem* okSection = nullptr;
        QQuickItem* okError = nullptr;
        for (QQuickItem* child : okFrame->childItems()) {
            if (child->objectName() == QLatin1String("module-extension-caption")) {
                okCaption = child;
            } else if (child->objectName() == QLatin1String("module-extension-section")) {
                okSection = child;
            } else if (child->objectName() == QLatin1String("module-extension-error")) {
                okError = child;
            }
        }
        QVERIFY(okCaption != nullptr);
        QVERIFY(okCaption->property("text").toString().contains(QLatin1String("Beta")));
        QVERIFY(okSection != nullptr);
        QTRY_VERIFY(okSection->property("item").value<QQuickItem*>() != nullptr);
        QCOMPARE(okCaption->isVisible(), false);
        QVERIFY(okError != nullptr);
        QCOMPARE(okError->isVisible(), false);

        // Verify failed extension shows fault caption, error card and Open module page button.
        QQuickItem* failFrame = scene.item(QStringLiteral("module-extension:mod-c:sec-fail"));
        QVERIFY(failFrame != nullptr);
        QQuickItem* failCaption = nullptr;
        QQuickItem* failError = nullptr;
        for (QQuickItem* child : failFrame->childItems()) {
            if (child->objectName() == QLatin1String("module-extension-caption")) {
                failCaption = child;
            } else if (child->objectName() == QLatin1String("module-extension-error")) {
                failError = child;
            }
        }
        QVERIFY(failCaption != nullptr);
        QVERIFY(failCaption->property("text").toString().contains(QLatin1String("Gamma")));
        QCOMPARE(failCaption->isVisible(), true);
        QVERIFY(failError != nullptr);
        QVERIFY(failError->isVisible());

        // The button has its own text for a page of the module, and the text of the app for a page of the app.
        QQuickItem* const openModule =
            failError->findChild<QQuickItem*>(QStringLiteral("module-extension-open-module"));
        QVERIFY(openModule != nullptr);
        QCOMPARE(openModule->property("text").toString(), QStringLiteral("Open module page"));
        QVERIFY(failFrame->setProperty("modulePageAction", QStringLiteral("Open About")));
        QCOMPARE(openModule->property("text").toString(), QStringLiteral("Open About"));

        // Setting showCaption to false hides the fault caption while keeping the error card visible.
        QVERIFY(failFrame->setProperty("showCaption", false));
        QCOMPARE(failCaption->isVisible(), false);
        QCOMPARE(failError->isVisible(), true);
        QVERIFY(failFrame->setProperty("showCaption", true));
        QCOMPARE(failCaption->isVisible(), true);

        // Verify TabExtensionSlot merged tabs + activateTabForItem().
        QQuickItem* tabSlot = scene.item(QStringLiteral("tabSlot"));
        QVERIFY(tabSlot != nullptr);
        QCOMPARE(tabSlot->property("count").toInt(), 2);
        QCOMPARE(tabSlot->property("currentTabId").toString(), QStringLiteral("builtin-one"));

        QQuickItem* extTabFrame = scene.item(QStringLiteral("module-extension:mod-b:tab-ext"));
        QVERIFY(extTabFrame != nullptr);
        bool activated = false;
        QMetaObject::invokeMethod(tabSlot, "activateTabForItem", Q_RETURN_ARG(bool, activated),
                                  Q_ARG(QQuickItem*, extTabFrame));
        QVERIFY(activated);
        QCOMPARE(tabSlot->property("currentTabId").toString(), QStringLiteral("mod-b:tab-ext"));

        // Verify ColumnExtensionSlot renders healthy sibling alongside failed column fallback.
        QQuickItem* colSlot = scene.item(QStringLiteral("colSlot"));
        QVERIFY(colSlot != nullptr);
        QCOMPARE(colSlot->property("count").toInt(), 2);
        QCOMPARE(colSlot->property("failedCount").toInt(), 1);
        QTRY_VERIFY(scene.item(QStringLiteral("colExtControl")) != nullptr);
        // The slot is below another item, so it has the line of a row.
        QTRY_VERIFY(colSlot->y() > 0);
        QVERIFY(scene.item(QStringLiteral("columnExtensionRow"))->childItems().constFirst()->isVisible());
        QQuickItem* colCtrl = scene.item(QStringLiteral("colExtControl"));
        QVERIFY(colCtrl->isVisible());
        QQuickItem* colError = scene.item(QStringLiteral("column-extension-error:mod-c:col-fail"));
        QVERIFY(colError != nullptr);
        QVERIFY(colError->isVisible());

        // Live domain.dirty updates toggle the column reset button without recreating delegates.
        QQuickItem* colReset = scene.item(QStringLiteral("resetButton_mod-b:col-ok"));
        QVERIFY(colReset != nullptr);
        QVERIFY(!colReset->isVisible());
        domainA->setDirty(true);
        QTRY_VERIFY(colReset->isVisible());
        QCOMPARE(scene.item(QStringLiteral("colExtControl")), colCtrl);
        domainA->setDirty(false);
        QTRY_VERIFY(!colReset->isVisible());
        QCOMPARE(scene.item(QStringLiteral("colExtControl")), colCtrl);

        // Toggling wide updates targetCellWidth and propagates cellWidth to loaded control.
        QVERIFY(colSlot->setProperty("wide", true));
        QTRY_VERIFY(colCtrl->property("cellWidth").toReal() > 0.0);
    }

    // A retry of a module, or its failure, changes its column. The other one keeps its control and the focus.
    void aColumnFailsAndLoadsAgain()
    {
        QTest::failOnWarning();
        QTemporaryDir dir;
        const QUrl control = writeTempQml(dir, QStringLiteral("Control.qml"),
                                          "import QtQuick\n"
                                          "Item { required property QtObject domain; objectName: \"control:\" + "
                                          "domain.objectName; implicitWidth: 40; implicitHeight: 20 }\n");
        QVERIFY(control.isValid());
        PhosphorControl::ApplicationController app;
        auto* const first = new TestDomain(&app);
        first->setObjectName(QStringLiteral("first"));
        auto* second = new TestDomain(&app);
        second->setObjectName(QStringLiteral("second"));
        bool failed = true;
        const auto column = [&](const QString& name, TestDomain* domain, bool broken) {
            QVariantMap entry{{QStringLiteral("id"), name}, {QStringLiteral("name"), name}};
            if (broken) {
                entry.insert(
                    {{QStringLiteral("error"), QStringLiteral("Crashed")}, {QStringLiteral("moduleFailed"), true}});
            } else {
                entry.insert({{QStringLiteral("qmlSource"), control},
                              {QStringLiteral("domain"), QVariant::fromValue<QObject*>(domain)}});
            }
            return entry;
        };
        QVERIFY(app.setExtensionProvider(&app, [&](const QString&, const QString&) -> QVariantList {
            return {column(QStringLiteral("a"), first, false), column(QStringLiteral("b"), second, failed)};
        }));
        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "Window {\n"
                       "    width: 800\n"
                       "    height: 400\n"
                       "    ColumnExtensionSlot {\n"
                       "        settingsApp: testApp\n"
                       "        pageId: \"mod-a:main\"\n"
                       "        slot: \"columns\"\n"
                       "        text: \"Gap\"\n"
                       "    }\n"
                       "}\n"));
        QTRY_VERIFY(scene.item(QStringLiteral("control:first")));
        const QPointer<QQuickItem> kept = scene.item(QStringLiteral("control:first"));
        kept->forceActiveFocus();
        QVERIFY(kept->hasActiveFocus());
        const auto chipShows = [&] {
            QQuickItem* const chip = scene.item(QStringLiteral("column-extension-error:b"));
            return chip && chip->isVisible();
        };
        QVERIFY(chipShows());

        for (const bool fails : {false, true, false}) {
            failed = fails;
            Q_EMIT app.extensionsChanged(QStringLiteral("mod-a:main"));
            QTRY_COMPARE(chipShows(), fails);
            QTRY_COMPARE(scene.item(QStringLiteral("control:second")) != nullptr, !fails);
            QVERIFY(kept);
            QCOMPARE(scene.item(QStringLiteral("control:first")), kept.data());
            QVERIFY(kept->hasActiveFocus());
        }
        QVERIFY(scene.item(QStringLiteral("control:second"))->isVisible());

        // The module can also come back with another domain at once.
        second = new TestDomain(&app);
        second->setObjectName(QStringLiteral("third"));
        Q_EMIT app.extensionsChanged(QStringLiteral("mod-a:main"));
        QTRY_VERIFY(scene.item(QStringLiteral("control:third")));
        QVERIFY(kept && kept->hasActiveFocus());
    }

    // A slot takes the anchor of a section out of its page when the section goes. When the page closes with the slot,
    // the slot calls nothing: the functions of the page do not work any more.
    void aSlotClosesWithItsPage_data()
    {
        QTest::addColumn<QString>("slot");
        QTest::addColumn<QString>("way");
        for (const char* const slot : {"ExtensionSlot", "TabExtensionSlot", "ColumnExtensionSlot"}) {
            for (const char* const way : {"owner", "loader"}) {
                QTest::addRow("%s, %s", slot, way) << QString::fromLatin1(slot) << QString::fromLatin1(way);
            }
        }
    }
    void aSlotClosesWithItsPage()
    {
        QFETCH(const QString, slot);
        QFETCH(const QString, way);
        QTest::failOnWarning();

        QTemporaryDir dir;
        const QUrl section = writeTempQml(dir, QStringLiteral("Section.qml"),
                                          "import QtQuick\n"
                                          "Item { required property QtObject domain; implicitWidth: 40; "
                                          "implicitHeight: 20 }\n");
        // A page of a module is a type of its own.
        writeTempQml(dir, QStringLiteral("SectionsPage.qml"),
                     "import QtQuick\n"
                     "import Phosphor.Settings\n"
                     "SettingsFlickable {\n"
                     "    default property alias sections: column.data\n"
                     "    width: 400\n"
                     "    height: 300\n"
                     "    Column { id: column; width: parent.width }\n"
                     "}\n");
        const QUrl pageUrl = writeTempQml(dir, QStringLiteral("SlotPage.qml"),
                                          QStringLiteral("import QtQuick\n"
                                                         "import Phosphor.Settings\n"
                                                         "SectionsPage {\n"
                                                         "    %1 { width: 300; settingsApp: testApp; "
                                                         "pageId: \"mod-a:main\"; slot: \"extra\" }\n"
                                                         "}\n")
                                              .arg(slot)
                                              .toUtf8());

        PhosphorControl::ApplicationController app;
        auto* const domain = new TestDomain(&app);
        const QString anchor = QStringLiteral("mod-b:sec");
        bool isThere = true;
        QVERIFY(app.setExtensionProvider(&app, [&](const QString&, const QString&) -> QVariantList {
            if (!isThere) {
                return {};
            }
            return {QVariantMap{{QStringLiteral("id"), anchor},
                                {QStringLiteral("moduleId"), QStringLiteral("mod-b")},
                                {QStringLiteral("moduleName"), QStringLiteral("Beta")},
                                {QStringLiteral("name"), QStringLiteral("Section")},
                                {QStringLiteral("qmlSource"), section},
                                {QStringLiteral("domain"), QVariant::fromValue<QObject*>(domain)}}};
        }));

        QQmlEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        engine.rootContext()->setContextProperty(QStringLiteral("testPage"), pageUrl);
        QQuickWindow window;
        window.resize(500, 400);
        QQmlComponent component(&engine);
        if (way == QLatin1String("loader")) {
            component.setData("import QtQuick\nLoader { source: testPage }\n", QUrl(QStringLiteral("inline.qml")));
        } else {
            component.loadUrl(pageUrl);
        }
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        qobject_cast<QQuickItem*>(object.get())->setParentItem(window.contentItem());
        const QPointer<QObject> page =
            way == QLatin1String("loader") ? object->property("item").value<QObject*>() : object.get();
        QVERIFY(page);
        const auto anchors = [&page] {
            return page->property("_searchAnchors").toMap().keys();
        };
        QTRY_COMPARE(anchors(), QStringList{anchor});

        isThere = false;
        Q_EMIT app.extensionsChanged(QStringLiteral("mod-a:main"));
        QTRY_COMPARE(anchors(), QStringList());
        isThere = true;
        Q_EMIT app.extensionsChanged(QStringLiteral("mod-a:main"));
        QTRY_COMPARE(anchors(), QStringList{anchor});

        if (way == QLatin1String("loader")) {
            QVERIFY(object->setProperty("active", false));
        } else {
            object.reset();
        }
        QTRY_VERIFY(!page);
    }

    // PageHost loads a page asynchronously. Qt can then stop after each part of the page, and it finishes the tabs in
    // any order. The page opens on the tab that it names, or on the first one that the user can open. No other tab
    // opens before it.
    void aPageOpensOnItsFirstTab_data()
    {
        QTest::addColumn<QString>("named");
        QTest::addColumn<QByteArray>("lastTab");
        QTest::addColumn<QString>("expected");
        const QString one = QStringLiteral("one");
        const QString three = QStringLiteral("three");
        QTest::newRow("no name") << QString() << QByteArray() << one;
        QTest::newRow("a tab that is there") << three << QByteArray() << three;
        QTest::newRow("a tab that is gone") << QStringLiteral("gone") << QByteArray() << one;
        QTest::newRow("a hidden tab") << three << QByteArray("visible: false,") << one;
        QTest::newRow("a disabled tab") << three << QByteArray("enabled: false,") << one;
    }
    void aPageOpensOnItsFirstTab()
    {
        QFETCH(const QString, named);
        QFETCH(const QByteArray, lastTab);
        QFETCH(const QString, expected);
        const int shown = lastTab.contains("visible") ? 2 : 3;
        PhosphorControl::ApplicationController app;
        app.registerPage(new TestPageController(QStringLiteral("page-a"), &app), {}, QStringLiteral("Alpha"),
                         QUrl(QStringLiteral("qrc:/a.qml")));
        QQmlIncubationController slices;
        QmlScene scene;
        scene.engine().setIncubationController(&slices);
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "Window { width: 600; height: 400\n"
                       "Loader {\n"
                       "    id: host\n"
                       "    property var opened: []\n"
                       "    objectName: \"host\"\n"
                       "    anchors.fill: parent\n"
                       "    asynchronous: true\n"
                       "    active: false\n"
                       "    sourceComponent: TabExtensionSlot {\n"
                       "        settingsApp: testApp\n"
                       "        pageId: \"page-a\"\n"
                       "        currentTabId: \""
                       + named.toUtf8()
                       + "\"\n"
                         "        onCurrentTabIdChanged: host.opened = host.opened.concat([currentTabId])\n"
                         "        builtInTabs: [\n"
                         "            { tabId: \"one\", title: \"One\", order: 0, tabComponent: body },\n"
                         "            { tabId: \"two\", title: \"Two\", order: 1, tabComponent: body },\n"
                         "            { "
                       + lastTab
                       + " tabId: \"three\", title: \"Three\", order: 2, tabComponent: body }\n"
                         "        ]\n"
                         "    }\n"
                         "    Component { id: body; Text { text: \"Body\" } }\n"
                         "}\n"
                         "}\n"));
        QQuickItem* const host = scene.item(QStringLiteral("host"));
        QVERIFY(host);
        // Each round stops after one more part, and then loads the rest without a stop.
        constexpr int maxStops = 2000;
        int stops = 0;
        for (bool loadedInStops = false; !loadedInStops; ++stops) {
            QVERIFY(stops < maxStops);
            host->setProperty("opened", QVariantList{});
            host->setProperty("active", true);
            for (int i = 0; i < stops && slices.incubatingObjectCount() > 0; ++i) {
                std::atomic<bool> goOn = false;
                slices.incubateWhile(&goOn);
            }
            loadedInStops = slices.incubatingObjectCount() == 0;
            std::atomic<bool> goOn = true;
            slices.incubateWhile(&goOn);
            const QObject* const slot = host->property("item").value<QObject*>();
            QVERIFY(slot);
            QStringList opened = host->property("opened").toStringList();
            // The name that the page gave is no tab that opened.
            if (!opened.isEmpty() && opened.first() == named) {
                opened.removeFirst();
            }
            const QByteArray round =
                QStringLiteral("stops: %1, opened: %2").arg(QString::number(stops), opened.join(u' ')).toUtf8();
            QVERIFY2(slot->property("shownCount").toInt() == shown, round.constData());
            QVERIFY2(slot->property("currentTabId").toString() == expected, round.constData());
            QVERIFY2(opened == (named == expected ? QStringList() : QStringList{expected}), round.constData());
            host->setProperty("active", false);
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
        QVERIFY(stops > 3);
        scene.engine().setIncubationController(nullptr);
    }

    // The distances of the design: 20 from the title to a section, 12 to the tabs, and 20 from the tabs to a section.
    void aPageIsAsFarFromTheTitleAsInTheDesign()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        const QByteArray section = "Loader { sourceComponent: body }\n";
        const QByteArray tabs = R"(TabExtensionSlot {
            width: parent.width
            settingsApp: page.settingsApp
            pageId: "none"
            hideTabBarWhenSingle: true
            builtInTabs: [
                { tabId: "one", title: "One", order: 0, tabComponent: body },
                { tabId: "two", title: "Two", order: 1, visible: page.hasSecondTab, tabComponent: body }
            ]
        }
)";
        PhosphorControl::ApplicationController app;
        const auto addPage = [&](const QString& id, const QByteArray& content) {
            const QByteArray head = R"(import QtQuick
import Phosphor.Settings
SettingsFlickable {
    id: page
    required property QtObject controller
    required property QtObject settingsApp
    property bool hasSecondTab: true
    property bool hasSlot: true
    property bool showsSlot: true
    pageMargin: 0
    naturalContentHeight: column.height
    Component { id: body; Item { objectName: page.objectName + "Section"; implicitWidth: 10; implicitHeight: 40 } }
    Column { id: column; width: page.width
)";
            const QUrl url = writeTempQml(tempDir, id + QStringLiteral(".qml"),
                                          head + content + "}\nobjectName: \"" + id.toUtf8() + "\"\n}\n");
            app.registerPage(new TestPageController(id, &app), {}, id, url);
            app.registry()->setPassesContext(id, true);
        };
        addPage(QStringLiteral("plain"), section);
        addPage(QStringLiteral("tabbed"), tabs);
        addPage(QStringLiteral("below"), section + tabs);
        addPage(QStringLiteral("changing"),
                "Loader { width: parent.width; active: page.hasSlot; visible: page.showsSlot\nsourceComponent: " + tabs
                    + "}\nItem { objectName: \"changingEnd\"; width: 10; height: 40 }\n");
        app.setCurrentPageId(QStringLiteral("plain"));

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "SettingsAppWindow { controller: testApp; width: 1000; height: 700 }\n"));
        const auto top = [&](const char* name) {
            const QQuickItem* const item = scene.item(QLatin1String(name));
            return item ? item->mapToScene(QPointF()).y() : qQNaN();
        };
        const QQuickItem* const title = scene.item(QStringLiteral("windowBreadcrumbs"));
        QVERIFY(title);
        const auto titleBottom = [&] {
            return top("windowBreadcrumbs") + title->height();
        };
        QTRY_COMPARE(top("plainSection") - titleBottom(), 20.0);

        app.setCurrentPageId(QStringLiteral("tabbed"));
        QTRY_VERIFY(scene.item(QStringLiteral("tabbedSection")));
        const QQuickItem* const bar = scene.item(QStringLiteral("tab-extension-bar"));
        QVERIFY(bar);
        QTRY_COMPARE(top("tab-extension-bar") - titleBottom(), 12.0);
        QTRY_COMPARE(top("tabbedSection") - top("tab-extension-bar") - bar->height(), 20.0);

        // With one tab the bar is hidden, so the page starts with its section.
        scene.item(QStringLiteral("tabbed"))->setProperty("hasSecondTab", false);
        QTRY_VERIFY(!bar->isVisible());
        QTRY_COMPARE(top("tabbedSection") - titleBottom(), 20.0);

        // Tabs below a section do not move the page.
        app.setCurrentPageId(QStringLiteral("below"));
        QTRY_COMPARE(top("belowSection") - titleBottom(), 20.0);

        // The page follows a slot that hides or goes.
        app.setCurrentPageId(QStringLiteral("changing"));
        const auto endOfChanging = [&] {
            return top("changingEnd") - titleBottom();
        };
        QTRY_VERIFY(endOfChanging() > 20.0);
        QQuickItem* const changing = scene.item(QStringLiteral("changing"));
        QTRY_COMPARE(changing->property("startsWithTabs"), QVariant(true));
        const double withTabs = endOfChanging();
        changing->setProperty("showsSlot", false);
        QTRY_COMPARE(endOfChanging(), 20.0);
        changing->setProperty("showsSlot", true);
        QTRY_COMPARE(endOfChanging(), withTabs);
        // An empty Loader keeps its height, so the item below it does not tell.
        changing->setProperty("hasSlot", false);
        QTRY_COMPARE(changing->property("startsWithTabs"), QVariant(false));
        app.setCurrentPageId(QStringLiteral("below"));

        // A message comes between the title and the page.
        auto* const notice = new PhosphorControl::Notice(&app);
        QVERIFY(app.addNotice(notice));
        QTRY_COMPARE(top("belowSection") - titleBottom(), 20.0);
        notice->setText(QStringLiteral("Service stopped"));
        const auto messageBottom = [&] {
            const QQuickItem* const message = scene.item(QStringLiteral("notice"));
            return message && message->isVisible() ? top("notice") + message->height() : qQNaN();
        };
        QTRY_COMPARE(top("belowSection") - messageBottom(), 20.0);
    }

    void modulePageAboutShortcutsAndConfigFiles()
    {
        PhosphorControl::ApplicationController app;
        TestPlaceholderPage placeholder;
        placeholder.setState(false, true, false, true, QString());

        PhosphorControl::ShortcutTableModel shortcutModel;
        TestShortcutProvider shortcutProvider;
        QVERIFY(shortcutModel.registerProvider(QStringLiteral("mod-a"), &shortcutProvider));

        PhosphorControl::ConfigFileEntry goodFile{
            .ownerId = QStringLiteral("mod-a"),
            .ownerName = QStringLiteral("Alpha"),
            .filePath = QStringLiteral("/tmp/alpha settings/config.toml"),
            .error = {},
            .hasError = false,
            .canOpen = true,
        };
        PhosphorControl::ConfigFileEntry badFile{
            .ownerId = QStringLiteral("mod-b"),
            .ownerName = QStringLiteral("Beta"),
            .filePath = QStringLiteral("/tmp/beta.toml"),
            .error = QStringLiteral("Parse error on line 4"),
            .hasError = true,
            .canOpen = true,
        };
        QVERIFY(app.registerConfigFile(goodFile));
        QVERIFY(app.registerConfigFile(badFile));

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testPlaceholder"), &placeholder);
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testShortcuts"), &shortcutModel);

        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "Window {\n"
                       "    width: 800\n"
                       "    height: 900\n"
                       "    property string lastRetriedModule: \"\"\n"
                       "    property string lastOpenedFile: \"\"\n"
                       "    property string lastRejectedFile: \"\"\n"
                       "    ModulePage {\n"
                       "        id: modPage\n"
                       "        objectName: \"modPage\"\n"
                       "        width: 700; height: 220\n"
                       "        controller: testPlaceholder\n"
                       "        settingsApp: testApp\n"
                       "    }\n"
                       "    AboutPage {\n"
                       "        id: aboutPage\n"
                       "        objectName: \"aboutPage\"\n"
                       "        y: 220; width: 700; height: 240\n"
                       "        appName: \"Suite Settings\"\n"
                       "        appVersion: \"1.2.3\"\n"
                       "        license: \"LGPL-2.1-or-later\"\n"
                       "        qtVersion: \"6.11.0\"\n"
                       "        desktopInfo: \"Wayland\"\n"
                       "        docsUrl: \"https://example.org/docs\"\n"
                       "        sourceUrl: \"javascript:alert(1)\"\n"
                       "        showWhatsNew: true\n"
                       "        hasUnseenReleases: true\n"
                       "        unseenModuleIds: [\"mod-a\"]\n"
                       "        openLinksExternally: false\n"
                       "        moduleSummaries: [\n"
                       "            { id: \"mod-a\", name: \"Alpha\", version: \"1.0.0\", state: \"loaded\", reason: "
                       "\"\", canRetry: false },\n"
                       "            { id: \"mod-b\", name: \"Beta\", version: \"0.9.0\", state: \"stopped\", reason: "
                       "\"crash\", canRetry: true },\n"
                       "            { id: \"mod-c\", name: \"Gamma\", version: \"2.0.0\", state: \"refused\", reason: "
                       "\"abi\", canRetry: false }\n"
                       "        ]\n"
                       "        onRetryModuleRequested: id => lastRetriedModule = id\n"
                       "    }\n"
                       "    ShortcutTablePage {\n"
                       "        id: shortcutPage\n"
                       "        objectName: \"shortcutPage\"\n"
                       "        y: 460; width: 700; height: 220\n"
                       "        shortcutModel: testShortcuts\n"
                       "    }\n"
                       "    ConfigFilesSection {\n"
                       "        id: configSection\n"
                       "        objectName: \"configSection\"\n"
                       "        y: 680; width: 700\n"
                       "        settingsApp: testApp\n"
                       "        openExternally: false\n"
                       "        onOpenFileRequested: path => lastOpenedFile = path\n"
                       "        onInvalidFilePathRejected: path => lastRejectedFile = path\n"
                       "    }\n"
                       "}\n"));

        // ModulePage: stopped state + retry button + diagnostic reason when failed.
        QQuickItem* retryButton = scene.item(QStringLiteral("moduleRetryButton"));
        QVERIFY(retryButton != nullptr);
        QVERIFY(retryButton->isVisible());
        scene.click(retryButton);
        QCOMPARE(placeholder.retryCount(), 1);

        placeholder.setState(true, false, false, true, QStringLiteral("Plugin symbol missing"));
        QQuickItem* reasonField = scene.item(QStringLiteral("moduleFailureReason"));
        QVERIFY(reasonField != nullptr);
        QTRY_VERIFY(reasonField->isVisible());
        QCOMPARE(reasonField->property("text").toString(), QStringLiteral("Plugin symbol missing"));

        // AboutPage: module summaries, unsafe URL filtered out, retry signal works.
        QVERIFY(scene.item(QStringLiteral("aboutLinkRow:docs")) != nullptr);
        QCOMPARE(scene.item(QStringLiteral("aboutLinkRow:source")), nullptr);
        QQuickItem* aboutPage = scene.item(QStringLiteral("aboutPage"));
        QVERIFY(aboutPage != nullptr);
        for (const QString& safeUrl :
             {QStringLiteral("https://example.org/docs"), QStringLiteral("http://example.org")}) {
            bool safe = false;
            QMetaObject::invokeMethod(aboutPage, "isSafeExternalUrl", Q_RETURN_ARG(bool, safe),
                                      Q_ARG(QString, safeUrl));
            QVERIFY2(safe, qPrintable(QStringLiteral("rejected safe URL: ") + safeUrl));
        }
        for (const QString& badUrl : {QStringLiteral("mailto:user@example.org"), QStringLiteral("https:///etc/passwd"),
                                      QStringLiteral("https://example.org/\nfoo"),
                                      QStringLiteral("https://example.org/a b"), QStringLiteral("https://?query"),
                                      QStringLiteral("file:///etc/passwd"), QStringLiteral("javascript:alert(1)")}) {
            bool safe = true;
            QMetaObject::invokeMethod(aboutPage, "isSafeExternalUrl", Q_RETURN_ARG(bool, safe), Q_ARG(QString, badUrl));
            QVERIFY2(!safe, qPrintable(QStringLiteral("accepted unsafe URL: ") + badUrl));
        }
        QQuickItem* aboutRetry = scene.item(QStringLiteral("aboutModuleRetry:mod-b"));
        QVERIFY(aboutRetry != nullptr);
        QVERIFY(aboutRetry->isVisible());
        scene.click(aboutRetry);
        QCOMPARE(scene.value("lastRetriedModule").toString(), QStringLiteral("mod-b"));

        // ShortcutTablePage: conflict detection when editing row 1 to match row 0.
        QVERIFY(shortcutModel.setSequence(1, QStringLiteral("Meta+Left")));
        QTRY_COMPARE(shortcutModel.conflictCount(), 1);
        QQuickItem* conflictBanner = scene.item(QStringLiteral("conflictBanner"));
        QVERIFY(conflictBanner != nullptr);
        QTRY_VERIFY(conflictBanner->isVisible());
        QVERIFY(shortcutModel.resetShortcut(1));
        QTRY_COMPARE(shortcutModel.conflictCount(), 0);

        // ConfigFilesSection: strict local-file URL validation.
        QQuickItem* configSection = scene.item(QStringLiteral("configSection"));
        QVERIFY(configSection != nullptr);
        QString encodedUrl;
        QMetaObject::invokeMethod(configSection, "localFileUrl", Q_RETURN_ARG(QString, encodedUrl),
                                  Q_ARG(QString, QStringLiteral("/tmp/alpha settings/config.toml")));
        QCOMPARE(encodedUrl, QStringLiteral("file:///tmp/alpha%20settings/config.toml"));

        for (const QString& badPath :
             {QStringLiteral("relative/path.toml"), QStringLiteral("https://example.org/a"),
              QStringLiteral("javascript:alert(1)"), QStringLiteral("/tmp/../etc/passwd"),
              QStringLiteral("/tmp/bad\npath"), QStringLiteral("file:///etc/passwd"),
              QStringLiteral("//evil.host/share/a.toml"), QStringLiteral("/"), QStringLiteral("/tmp/dir/"),
              QStringLiteral("/tmp//a.toml"), QStringLiteral("/tmp/./a.toml")}) {
            QString rejected;
            QMetaObject::invokeMethod(configSection, "localFileUrl", Q_RETURN_ARG(QString, rejected),
                                      Q_ARG(QString, badPath));
            QVERIFY2(rejected.isEmpty(), qPrintable(QStringLiteral("accepted unsafe path: ") + badPath));
        }

        bool opened = false;
        QMetaObject::invokeMethod(configSection, "openLocalFile", Q_RETURN_ARG(bool, opened),
                                  Q_ARG(QString, QStringLiteral("/tmp/alpha settings/config.toml")));
        QVERIFY(opened);
        QCOMPARE(scene.value("lastOpenedFile").toString(), QStringLiteral("/tmp/alpha settings/config.toml"));

        QMetaObject::invokeMethod(configSection, "openLocalFile", Q_RETURN_ARG(bool, opened),
                                  Q_ARG(QString, QStringLiteral("https://example.org/evil")));
        QVERIFY(!opened);
        QCOMPARE(scene.value("lastRejectedFile").toString(), QStringLiteral("https://example.org/evil"));
    }

    /// The button that opens the release notes stays when they are read, so the focus can come back to it.
    void aboutPageKeepsItsRowsWhenTheReleasesAreRead()
    {
        QmlScene scene;
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "Window {\n"
                       "    width: 800\n"
                       "    height: 700\n"
                       "    AboutPage {\n"
                       "        objectName: \"aboutPage\"\n"
                       "        anchors.fill: parent\n"
                       "        showWhatsNew: true\n"
                       "        hasUnseenReleases: true\n"
                       "    }\n"
                       "}\n"));
        QQuickItem* const page = scene.item(QStringLiteral("aboutPage"));
        QVERIFY(page != nullptr);
        const QPointer<QQuickItem> button = scene.item(QStringLiteral("aboutLinkButton:whatsNew"));
        QVERIFY(button);
        QVERIFY(scene.item(QStringLiteral("aboutLinkBadge:whatsNew"))->isVisible());
        button->forceActiveFocus();
        QVERIFY(page->setProperty("hasUnseenReleases", false));
        QVERIFY(!scene.item(QStringLiteral("aboutLinkBadge:whatsNew"))->isVisible());
        QCOMPARE(scene.item(QStringLiteral("aboutLinkButton:whatsNew")), button.data());
        QVERIFY(button->hasActiveFocus());
    }

    /// The rows Community and Credits come after "Report a problem", each only
    /// when the app gives it. Credits opens no URL: the app shows the text.
    void aboutPageShowsCommunityAndCredits()
    {
        QmlScene scene;
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "Window {\n"
                       "    width: 800\n"
                       "    height: 700\n"
                       "    property int creditsCount: 0\n"
                       "    property int whatsNewCount: 0\n"
                       "    property string openedKind: \"\"\n"
                       "    property string openedUrl: \"\"\n"
                       "    AboutPage {\n"
                       "        objectName: \"aboutPage\"\n"
                       "        anchors.fill: parent\n"
                       "        issueUrl: \"https://example.org/issues\"\n"
                       "        openLinksExternally: false\n"
                       "        onCreditsRequested: ++creditsCount\n"
                       "        onWhatsNewRequested: ++whatsNewCount\n"
                       "        onLinkActivated: (kind, url) => { openedKind = kind; openedUrl = url }\n"
                       "    }\n"
                       "}\n"));
        QQuickItem* page = scene.item(QStringLiteral("aboutPage"));
        QVERIFY(page != nullptr);
        QVERIFY(scene.item(QStringLiteral("aboutLinkRow:issue")) != nullptr);
        QCOMPARE(scene.item(QStringLiteral("aboutLinkRow:community")), nullptr);
        QCOMPARE(scene.item(QStringLiteral("aboutLinkRow:credits")), nullptr);

        // An address that is not a web address gives no row.
        page->setProperty("communityUrl", QStringLiteral("javascript:alert(1)"));
        QCOMPARE(scene.item(QStringLiteral("aboutLinkRow:community")), nullptr);

        page->setProperty("communityUrl", QStringLiteral("https://example.org/chat"));
        page->setProperty("showCredits", true);
        QTRY_VERIFY(scene.item(QStringLiteral("aboutLinkButton:community")) != nullptr);
        QTRY_VERIFY(scene.item(QStringLiteral("aboutLinkButton:credits")) != nullptr);
        QQuickItem* issue = scene.item(QStringLiteral("aboutLinkRow:issue"));
        QQuickItem* community = scene.item(QStringLiteral("aboutLinkRow:community"));
        QQuickItem* credits = scene.item(QStringLiteral("aboutLinkRow:credits"));
        QTRY_VERIFY(issue->y() < community->y() && community->y() < credits->y());
        QCOMPARE(community->property("text").toString(), QStringLiteral("Community"));
        QCOMPARE(credits->property("text").toString(), QStringLiteral("Credits"));

        scene.click(scene.item(QStringLiteral("aboutLinkButton:community")));
        QCOMPARE(scene.value("openedKind").toString(), QStringLiteral("community"));
        QCOMPARE(scene.value("openedUrl").toString(), QStringLiteral("https://example.org/chat"));

        scene.click(scene.item(QStringLiteral("aboutLinkButton:credits")));
        QCOMPARE(scene.value("creditsCount").toInt(), 1);
        QCOMPARE(scene.value("whatsNewCount").toInt(), 0);
        QCOMPARE(scene.value("openedKind").toString(), QStringLiteral("community"));
    }

    /// A page that shows a task keeps its place: the title bar names the page and the task, and each way back ends
    /// the task first.
    void pageTaskShowsInTitleBarAndEnds()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        const QUrl taskUrl = writeTempQml(
            tempDir, QStringLiteral("TaskPage.qml"),
            "import QtQuick\n"
            "Item {\n"
            "    property QtObject controller\n"
            "    property QtObject settingsApp\n"
            "    property string task: \"\"\n"
            "    property int ended: 0\n"
            "    property string lastAnchor: \"\"\n"
            "    property string taskAtReveal: \"\"\n"
            "    function endTask(takesFocus) { task = \"\"; ++ended; if (takesFocus) start.forceActiveFocus() }\n"
            "    function revealAnchor(anchor) { taskAtReveal = task; lastAnchor = anchor }\n"
            "    objectName: \"taskPage\"\n"
            "    Item { id: start; objectName: \"taskStart\"; width: 20; height: 20 }\n"
            "}\n");
        const QUrl plainUrl = writeTempQml(tempDir, QStringLiteral("PlainPage.qml"),
                                           "import QtQuick\n"
                                           "Item { objectName: \"plainPage\"; property QtObject controller; "
                                           "property QtObject settingsApp }\n");
        QVERIFY(taskUrl.isValid());
        QVERIFY(plainUrl.isValid());

        PhosphorControl::ApplicationController app;
        app.registerPage(new TestPageController(QStringLiteral("plain"), &app), {}, QStringLiteral("Plain"), plainUrl);
        app.registerPage(new TestPageController(QStringLiteral("rules"), &app), {}, QStringLiteral("Rules"), taskUrl);
        app.setCurrentPageId(QStringLiteral("plain"));

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "SettingsAppWindow {\n"
                       "    controller: testApp\n"
                       "    width: 1000\n"
                       "    height: 700\n"
                       "}\n"));
        QTRY_VERIFY(scene.item(QStringLiteral("plainPage")) != nullptr);
        app.setCurrentPageId(QStringLiteral("rules"));
        QTRY_VERIFY(scene.item(QStringLiteral("taskPage")) != nullptr);
        QQuickItem* const page = scene.item(QStringLiteral("taskPage"));
        QQuickItem* const host = scene.item(QStringLiteral("windowPageHost"));
        QQuickItem* const navList = scene.item(QStringLiteral("sidebarNavList"));
        QVERIFY(host != nullptr);
        QVERIFY(navList != nullptr);

        const auto title = [&scene] {
            const QQuickItem* const crumb = scene.item(QStringLiteral("breadcrumbCurrent"));
            return crumb ? crumb->property("text").toString() : QString();
        };
        int ended = 0;
        const auto start = [&] {
            page->setProperty("task", QStringLiteral("New rule"));
            return host->property("currentTask").toString() == QLatin1String("New rule");
        };
        const auto endedOnce = [&] {
            return page->property("ended").toInt() == ++ended && page->property("task").toString().isEmpty()
                && host->property("currentTask").toString().isEmpty();
        };
        const auto focusInPage = [&] {
            const QQuickItem* const start = scene.item(QStringLiteral("taskStart"));
            return start != nullptr && start->hasActiveFocus();
        };

        // The title is the task, after a link to the page. The full title names both, and the sidebar keeps the page.
        QCOMPARE(title(), QStringLiteral("Rules"));
        QCOMPARE(scene.item(QStringLiteral("breadcrumbSegment:rules")), nullptr);
        QVERIFY(start());
        QTRY_COMPARE(title(), QStringLiteral("New rule"));
        QAccessibleInterface* const heading =
            QAccessible::queryAccessibleInterface(scene.item(QStringLiteral("breadcrumbCurrent")));
        QVERIFY(heading != nullptr);
        QCOMPARE(heading->text(QAccessible::Name), QStringLiteral("Rules, New rule"));
        QTRY_VERIFY(scene.item(QStringLiteral("breadcrumbSegment:rules")) != nullptr);
        QCOMPARE(navList->property("current").toString(), QStringLiteral("rules"));

        // The link to the page.
        scene.click(scene.item(QStringLiteral("breadcrumbSegment:rules")));
        QVERIFY(endedOnce());
        QCOMPARE(app.currentPageId(), QStringLiteral("rules"));
        QVERIFY(focusInPage());
        QTRY_COMPARE(title(), QStringLiteral("Rules"));

        // The Back button, the Back key and the Back button of the mouse. None of them leaves the page.
        QVERIFY(start());
        scene.click(scene.item(QStringLiteral("breadcrumbBackButton")));
        QVERIFY(endedOnce());
        QCOMPARE(app.currentPageId(), QStringLiteral("rules"));
        QVERIFY(start());
        scene.key(Qt::Key_Left, Qt::AltModifier);
        QVERIFY(endedOnce());
        QCOMPARE(app.currentPageId(), QStringLiteral("rules"));

        QVERIFY(start());
        scene.click(page, Qt::BackButton);
        QVERIFY(endedOnce());
        QCOMPARE(app.currentPageId(), QStringLiteral("rules"));

        // The page in the sidebar, where it is already selected, and an address or a search result. The focus stays
        // where the user has it.
        QQuickItem* const elsewhere = scene.item(QStringLiteral("breadcrumbBackButton"));
        elsewhere->forceActiveFocus();
        QVERIFY(start());
        QVERIFY(QMetaObject::invokeMethod(navList, "picked", Q_ARG(QString, QStringLiteral("rules"))));
        QVERIFY(endedOnce());
        QVERIFY(start());
        app.setCurrentPageId(QStringLiteral("rules"));
        QVERIFY(endedOnce());
        QVERIFY(elsewhere->hasActiveFocus());

        // An address in the page shows the settings first.
        QVERIFY(start());
        app.setPendingAnchor(QStringLiteral("rules"), QStringLiteral("first"));
        QTRY_COMPARE(page->property("lastAnchor").toString(), QStringLiteral("first"));
        QVERIFY(endedOnce());
        QCOMPARE(page->property("taskAtReveal").toString(), QString());

        // Another page ends the task.
        QVERIFY(start());
        app.setCurrentPageId(QStringLiteral("plain"));
        QVERIFY(endedOnce());
        QVERIFY(elsewhere->hasActiveFocus());
        QTRY_COMPARE(title(), QStringLiteral("Plain"));

        // With no task, Back goes to the page before.
        app.setCurrentPageId(QStringLiteral("rules"));
        QTRY_COMPARE(title(), QStringLiteral("Rules"));
        scene.key(Qt::Key_Left, Qt::AltModifier);
        QTRY_COMPARE(app.currentPageId(), QStringLiteral("plain"));
    }

    /// The Back and Forward keys work from a control that has a use for Left and Right, and do not change it. A field
    /// that records a shortcut gets them.
    void historyKeysWorkFromEachControl()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        const QUrl controlsUrl = writeTempQml(
            tempDir, QStringLiteral("ControlsPage.qml"),
            "import QtQuick\n"
            "import Phosphor.Design\n"
            "Item {\n"
            "    property QtObject controller\n"
            "    property QtObject settingsApp\n"
            "    Column {\n"
            "        Segmented {\n"
            "            objectName: \"choice\"\n"
            "            options: [{ value: \"a\", text: \"A\" }, { value: \"b\", text: \"B\" }, "
            "{ value: \"c\", text: \"C\" }]\n"
            "            value: \"b\"\n"
            "        }\n"
            "        BigSlider { objectName: \"slider\"; width: 200; from: 0; to: 1; stepSize: 0.1; value: 0.5 }\n"
            "        ShortcutField { objectName: \"record\" }\n"
            "        SearchField { objectName: \"search\"; text: \"abc\" }\n"
            "        TriggerList { objectName: \"triggers\"; triggers: [[\"Alt\"]] }\n"
            "    }\n"
            "    objectName: \"controlsPage\"\n"
            "    function openMenu() { menu.open(20, 20) }\n"
            "    ContextMenu { id: menu; objectName: \"menu\"; anchors.fill: parent; items: [{ id: \"copy\", label: "
            "\"Copy\" }] }\n"
            "}\n");
        const QUrl plainUrl = writeTempQml(tempDir, QStringLiteral("PlainPage.qml"),
                                           "import QtQuick\n"
                                           "Item { property QtObject controller; property QtObject settingsApp }\n");
        QVERIFY(controlsUrl.isValid());
        QVERIFY(plainUrl.isValid());
        const QString plain = QStringLiteral("plain");
        const QString controls = QStringLiteral("controls");

        PhosphorControl::ApplicationController app;
        app.registerPage(new TestPageController(plain, &app), {}, QStringLiteral("Plain"), plainUrl);
        app.registerPage(new TestPageController(controls, &app), {}, QStringLiteral("Controls"), controlsUrl);
        app.setCurrentPageId(plain);

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "SettingsAppWindow {\n"
                       "    controller: testApp\n"
                       "    width: 1000\n"
                       "    height: 700\n"
                       "}\n"));
        app.setCurrentPageId(controls);
        QTRY_VERIFY(scene.item(QStringLiteral("choice")) != nullptr);
        QQuickItem* const choice = scene.item(QStringLiteral("choice"));
        QQuickItem* const slider = scene.item(QStringLiteral("slider"));
        QQuickItem* const record = scene.item(QStringLiteral("record"));
        QVERIFY(slider != nullptr);
        QVERIFY(record != nullptr);

        QQuickItem* const search = scene.item(QStringLiteral("search"));
        QQuickItem* const triggers = scene.item(QStringLiteral("triggers"));
        QQuickItem* const menu = scene.item(QStringLiteral("menu"));
        QVERIFY(search != nullptr);
        QVERIFY(triggers != nullptr);
        QVERIFY(menu != nullptr);

        for (QQuickItem* const control : {choice, slider, record, search, triggers}) {
            QTRY_VERIFY(control->isEnabled());
            control->forceActiveFocus();
            QVERIFY(control->hasActiveFocus());
            scene.key(Qt::Key_Left, Qt::AltModifier);
            QCOMPARE(app.currentPageId(), plain);
            scene.key(Qt::Key_Right, Qt::AltModifier);
            QCOMPARE(app.currentPageId(), controls);
        }
        QCOMPARE(choice->property("value").toString(), QStringLiteral("b"));
        QCOMPARE(slider->property("value").toReal(), 0.5);
        QCOMPARE(search->property("text").toString(), QStringLiteral("abc"));

        // The keys without Alt belong to the control.
        QTRY_VERIFY(choice->isEnabled());
        choice->forceActiveFocus();
        scene.key(Qt::Key_Left);
        QCOMPARE(choice->property("value").toString(), QStringLiteral("a"));

        record->forceActiveFocus();
        scene.key(Qt::Key_Space);
        QVERIFY(record->property("capturing").toBool());
        scene.key(Qt::Key_Left, Qt::AltModifier);
        QCOMPARE(record->property("sequence").toString(), QStringLiteral("Alt+Left"));
        QCOMPARE(app.currentPageId(), controls);

        // The app reads the keys of a trigger.
        triggers->setProperty("capturing", 0);
        triggers->forceActiveFocus();
        scene.key(Qt::Key_Left, Qt::AltModifier);
        QCOMPARE(app.currentPageId(), controls);
        triggers->setProperty("capturing", -1);

        // An open menu and an open dialog keep the page.
        QVERIFY(QMetaObject::invokeMethod(scene.item(QStringLiteral("controlsPage")), "openMenu"));
        QVERIFY(menu->property("shown").toBool());
        QVERIFY(menu->hasActiveFocus());
        scene.key(Qt::Key_Left, Qt::AltModifier);
        QCOMPARE(app.currentPageId(), controls);
        QVERIFY(QMetaObject::invokeMethod(menu, "close"));

        QObject* const dialog = scene.root()->findChild<QObject*>(QStringLiteral("windowDiscardDialog"));
        QVERIFY(dialog != nullptr);
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        scene.key(Qt::Key_Left, Qt::AltModifier);
        QCOMPARE(app.currentPageId(), controls);
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        scene.key(Qt::Key_Left, Qt::AltModifier);
        QCOMPARE(app.currentPageId(), plain);
    }

    void breadcrumbsFlattenTreeInitialAndAsyncRegistration()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QUrl leafUrl = writeTempQml(tempDir, QStringLiteral("Leaf.qml"),
                                          "import QtQuick\n"
                                          "Item { property QtObject controller; property QtObject settingsApp }\n");
        QVERIFY(leafUrl.isValid());

        // Regression test: opening SettingsAppWindow directly in Simple mode
        // (`flattenTree: true`) with `currentPageId` already set must show the
        // first page's breadcrumb title immediately instead of empty `< >`.
        {
            PhosphorControl::ApplicationController app;
            auto* categoryCtrl = new TestPageController(QStringLiteral("@category/general"), &app);
            auto* groupCtrl = new TestPageController(QStringLiteral("group-a"), &app);
            auto* pageACtrl = new TestPageController(QStringLiteral("page-a"), &app);

            app.registerPage(categoryCtrl, {}, QStringLiteral("General"), {});
            app.registerPage(groupCtrl, QStringLiteral("@category/general"), QStringLiteral("Display"), {},
                             QStringLiteral("screen"));
            app.registerPage(pageACtrl, QStringLiteral("group-a"), QStringLiteral("Alpha"), leafUrl,
                             QStringLiteral("tune"));
            app.registry()->setShowAdvanced(false);
            app.setCurrentPageId(QStringLiteral("page-a"));

            QmlScene scene;
            scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
            QVERIFY(
                scene.load("import QtQuick\n"
                           "import Phosphor.Settings\n"
                           "SettingsAppWindow {\n"
                           "    controller: testApp\n"
                           "    width: 900\n"
                           "    height: 600\n"
                           "    sidebar.flattenTree: !controller.registry.showAdvanced\n"
                           "    sidebar.flatTitleOverrides: ({ \"page-a\": \"Alpha Flat\" })\n"
                           "}\n"));

            QTRY_VERIFY(scene.item(QStringLiteral("breadcrumbCurrent")) != nullptr);
            QQuickItem* currentCrumb = scene.item(QStringLiteral("breadcrumbCurrent"));
            QVERIFY(currentCrumb->isVisible());
            QCOMPARE(currentCrumb->property("text").toString(), QStringLiteral("Alpha Flat"));
        }

        // Regression test: pages registered asynchronously after SettingsBreadcrumbs
        // is instantiated in `flattenTree: true` mode populate the title once registered.
        {
            PhosphorControl::ApplicationController app;
            app.registry()->setShowAdvanced(false);

            QmlScene scene;
            scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
            QVERIFY(
                scene.load("import QtQuick\n"
                           "import Phosphor.Settings\n"
                           "Window {\n"
                           "    width: 600\n"
                           "    height: 120\n"
                           "    SettingsBreadcrumbs {\n"
                           "        id: crumbs\n"
                           "        objectName: \"testBreadcrumbs\"\n"
                           "        anchors.left: parent.left\n"
                           "        anchors.right: parent.right\n"
                           "        controller: testApp\n"
                           "        flattenTree: true\n"
                           "        flatTitleOverrides: ({ \"late-page\": \"Late Override\" })\n"
                           "    }\n"
                           "}\n"));

            QCOMPARE(scene.item(QStringLiteral("breadcrumbCurrent")), nullptr);

            auto* lateCtrl = new TestPageController(QStringLiteral("late-page"), &app);
            app.registerPage(lateCtrl, {}, QStringLiteral("Late Raw"), leafUrl);
            app.setCurrentPageId(QStringLiteral("late-page"));

            QTRY_VERIFY(scene.item(QStringLiteral("breadcrumbCurrent")) != nullptr);
            QQuickItem* currentCrumb = scene.item(QStringLiteral("breadcrumbCurrent"));
            QVERIFY(currentCrumb->isVisible());
            QCOMPARE(currentCrumb->property("text").toString(), QStringLiteral("Late Override"));
        }
    }

    void sidebarPreservesScrollOnDirtyUpdates()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QUrl leafUrl = writeTempQml(tempDir, QStringLiteral("ScrollLeaf.qml"),
                                          "import QtQuick\n"
                                          "Item { property QtObject controller; property QtObject settingsApp }\n");
        QVERIFY(leafUrl.isValid());

        PhosphorControl::ApplicationController app;
        QList<TestPageController*> leaves;
        auto* catCtrl = new TestPageController(QStringLiteral("@category/all"), &app);
        app.registerPage(catCtrl, {}, QStringLiteral("Pages"), {});

        auto* groupCtrl = new TestPageController(QStringLiteral("group-scroll"), &app);
        app.registerPage(groupCtrl, QStringLiteral("@category/all"), QStringLiteral("Section"), {}, {}, true);

        auto* drillCtrl = new TestPageController(QStringLiteral("group-drill"), &app);
        app.registerPage(drillCtrl, QStringLiteral("@category/all"), QStringLiteral("Drill Section"), {}, {}, false);

        for (int i = 0; i < 24; ++i) {
            const QString id = QStringLiteral("page-%1").arg(i);
            auto* ctrl = new TestPageController(id, &app);
            const QString parentId = i < 6 ? QStringLiteral("group-scroll")
                                           : (i < 12 ? QStringLiteral("group-drill") : QStringLiteral("@category/all"));
            app.registerPage(ctrl, parentId, QStringLiteral("Page %1").arg(i), leafUrl);
            leaves.append(ctrl);
        }
        app.setCurrentPageId(QStringLiteral("page-0"));

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "Window {\n"
                       "    width: 300\n"
                       "    height: 240\n"
                       "    SettingsSidebar {\n"
                       "        id: sidebar\n"
                       "        objectName: \"testSidebar\"\n"
                       "        anchors.fill: parent\n"
                       "        controller: testApp\n"
                       "        searchEnabled: false\n"
                       "        dirtyBadges: true\n"
                       "    }\n"
                       "}\n"));

        QQuickItem* flick = scene.item(QStringLiteral("sidebarFlickable"));
        QVERIFY(flick != nullptr);
        QTRY_VERIFY(flick->property("contentHeight").toReal() > flick->height() + 200.0);
        // Let initial startup reveal settle before scrolling manually.
        QTest::qWait(50);

        // Scroll away from currentPageId ("page-0" at y == 0).
        const qreal targetY = 180.0;
        QVERIFY(flick->setProperty("contentY", targetY));
        QCOMPARE(flick->property("contentY").toReal(), targetY);

        // Marking a page dirty triggers dirtyPagesChanged -> _refreshNavModel();
        // sidebar scroll position must NOT snap back to 0.
        QSignalSpy dirtySpy(&app, &PhosphorControl::ApplicationController::dirtyPagesChanged);
        QVERIFY(dirtySpy.isValid());
        leaves.at(12)->setDirty(true);
        QTRY_VERIFY(dirtySpy.count() >= 1);
        QTest::qWait(250);
        QCOMPARE(flick->property("contentY").toReal(), targetY);

        // Marking the page clean again (Apply/Discard) must also preserve contentY.
        const int beforeClean = dirtySpy.count();
        leaves.at(12)->setDirty(false);
        QTRY_VERIFY(dirtySpy.count() > beforeClean);
        QTest::qWait(250);
        QCOMPARE(flick->property("contentY").toReal(), targetY);

        // Real navigation to a page outside the viewport must still reveal it.
        app.setCurrentPageId(QStringLiteral("page-23"));
        QTRY_VERIFY(flick->property("contentY").toReal() > targetY + 50.0);
        const qreal bottomY = flick->property("contentY").toReal();

        // Dirty update while scrolled near the bottom must preserve bottomY.
        const int beforeBottomDirty = dirtySpy.count();
        leaves.at(23)->setDirty(true);
        QTRY_VERIFY(dirtySpy.count() > beforeBottomDirty);
        QTest::qWait(250);
        QCOMPARE(flick->property("contentY").toReal(), bottomY);

        // Navigating back to the first page reveals the top again.
        app.setCurrentPageId(QStringLiteral("page-0"));
        QTRY_VERIFY(flick->property("contentY").toReal() < targetY);

        // Repeat in flattened (Simple) mode with a multi-leaf drill parent
        // rendered as an inline category.
        QObject* sidebarObj = scene.item(QStringLiteral("testSidebar"));
        QVERIFY(sidebarObj != nullptr);
        QVERIFY(sidebarObj->setProperty("flattenTree", true));
        QTRY_VERIFY(flick->property("contentHeight").toReal() > flick->height() + 200.0);
        QTest::qWait(50);

        QVERIFY(flick->setProperty("contentY", targetY));
        QCOMPARE(flick->property("contentY").toReal(), targetY);

        const int beforeFlatDirty = dirtySpy.count();
        leaves.at(12)->setDirty(true);
        QTRY_VERIFY(dirtySpy.count() > beforeFlatDirty);
        QTest::qWait(350);
        QCOMPARE(flick->property("contentY").toReal(), targetY);

        const int beforeFlatClean = dirtySpy.count();
        leaves.at(12)->setDirty(false);
        QTRY_VERIFY(dirtySpy.count() > beforeFlatClean);
        QTest::qWait(350);
        QCOMPARE(flick->property("contentY").toReal(), targetY);
    }

    // The list follows the focus of the keyboard. A click keeps the list where it is.
    void sidebarFollowsTheKeyboardFocus()
    {
        PhosphorControl::ApplicationController app;
        const QList<TestPageController*> pages = registerFocusPages(app);
        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(scene.load(focusScene));
        QQuickItem* flick = scene.item(QStringLiteral("sidebarFlickable"));
        QVERIFY(flick != nullptr);
        QTRY_VERIFY(flick->property("contentHeight").toReal() > flick->height() + 200.0);
        // The scroll to the current page at the start must be over.
        QTest::qWait(50);
        QCOMPARE(flick->property("contentY").toReal(), 0.0);
        const auto top = [&](QQuickItem* row) {
            return row->mapToItem(flick, QPointF()).y();
        };
        const auto isInView = [&](QQuickItem* row) {
            return top(row) >= 0 && top(row) + row->height() <= flick->height();
        };

        // Goes through the list with the key, up to the row with this text. Gives the first row that is not in view.
        const auto walk = [&](Qt::Key key, const QString& end) -> QString {
            for (int step = 0; step < 40; ++step) {
                QTest::keyClick(scene.window(), key);
                QQuickItem* const row = scene.window()->activeFocusItem();
                const QString text = row->property("text").toString();
                if (!isInView(row)) {
                    return QStringLiteral("not in view: ") + text;
                }
                if (text == end) {
                    return QString();
                }
            }
            return QStringLiteral("the walk does not come to ") + end;
        };

        QQuickItem* first = nullptr;
        QTRY_VERIFY((first = sidebarRow(scene, QStringLiteral("Page 0"))) != nullptr);
        first->forceActiveFocus(Qt::TabFocusReason);
        QCOMPARE(walk(Qt::Key_Tab, QStringLiteral("Page 23")), QString());
        QVERIFY(flick->property("contentY").toReal() > 200.0);
        // The current page is above the view now. A change of the badges must not bring it back.
        const qreal bottom = flick->property("contentY").toReal();
        pages.at(3)->setDirty(true);
        QTest::qWait(250);
        QCOMPARE(flick->property("contentY").toReal(), bottom);
        QQuickItem* last = nullptr;
        QTRY_VERIFY((last = sidebarRow(scene, QStringLiteral("Page 23"))) != nullptr);
        // The scroll to a new current page still waits when the user moves in the list. It must not follow.
        app.setCurrentPageId(QStringLiteral("page-1"));
        last->forceActiveFocus(Qt::TabFocusReason);
        QTest::qWait(100);
        QCOMPARE(flick->property("contentY").toReal(), bottom);
        QCOMPARE(walk(Qt::Key_Backtab, QStringLiteral("Page 0")), QString());

        // A click on a row that the edge of the view cuts.
        QQuickItem* const cut = sidebarRow(scene, QStringLiteral("Page 12"));
        QVERIFY(cut != nullptr);
        const qreal cutY = flick->property("contentY").toReal() + top(cut) + cut->height() - 6.0;
        QVERIFY(flick->setProperty("contentY", cutY));
        cut->forceActiveFocus(Qt::MouseFocusReason);
        QTest::qWait(50);
        QCOMPARE(flick->property("contentY").toReal(), cutY);

        // A new current page still comes into the view while the focus is in the list.
        app.setCurrentPageId(QStringLiteral("page-23"));
        QTRY_VERIFY(isInView(sidebarRow(scene, QStringLiteral("Page 23"))));
    }

    // The focus can go to a row of the last category while the category opens. The list is too short for it then.
    void sidebarFollowsTheFocusIntoAnOpeningCategory()
    {
        PhosphorControl::ApplicationController app;
        const QString top = QStringLiteral("@category/all");
        const QString group = QStringLiteral("group-z");
        app.registerPage(new TestPageController(top, &app), {}, QStringLiteral("Pages"), {});
        for (int i = 0; i < 16; ++i) {
            if (i == 8) {
                app.registerPage(new TestPageController(group, &app), top, group, {}, {}, true);
            }
            const QString id = QStringLiteral("page-%1").arg(i);
            app.registerPage(new TestPageController(id, &app), i < 8 ? top : group, QStringLiteral("Page %1").arg(i),
                             QUrl(QStringLiteral("qrc:/no-page.qml")));
        }
        app.setCurrentPageId(QStringLiteral("page-1"));
        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(scene.load(focusScene));
        QQuickItem* flick = scene.item(QStringLiteral("sidebarFlickable"));
        QVERIFY(flick != nullptr);
        QQuickItem* last = nullptr;
        QTRY_VERIFY((last = sidebarRow(scene, QStringLiteral("Page 15"))) != nullptr);
        QQuickItem* const header = sidebarRow(scene, group);
        QVERIFY(header != nullptr);
        QTest::qWait(50);
        const qreal fullHeight = flick->property("contentHeight").toReal();
        const auto isInView = [&](QQuickItem* row) {
            const qreal y = row->mapToItem(flick, QPointF()).y();
            return y >= 0 && y + row->height() <= flick->height();
        };

        for (const bool changesPage : {false, true}) {
            header->forceActiveFocus(Qt::TabFocusReason);
            QVERIFY(QMetaObject::invokeMethod(header, "click"));
            QTRY_VERIFY(!last->isVisible());
            QTRY_VERIFY(flick->property("contentHeight").toReal() < fullHeight - 200.0);

            bool wasCut = false;
            QObject context;
            connect(
                last, &QQuickItem::visibleChanged, &context,
                [&] {
                    last->forceActiveFocus(Qt::TabFocusReason);
                    wasCut = !isInView(last);
                    if (changesPage) {
                        app.setCurrentPageId(QStringLiteral("page-0"));
                    }
                },
                Qt::QueuedConnection);
            QVERIFY(QMetaObject::invokeMethod(header, "click"));
            QTRY_COMPARE(flick->property("contentHeight").toReal(), fullHeight);
            QTest::qWait(50);
            QVERIFY(wasCut);
            QCOMPARE(scene.window()->activeFocusItem(), last);
            // A new current page goes before the row with the focus.
            QCOMPARE(isInView(last), !changesPage);
            if (!changesPage) {
                // The focus ring needs 4 pixels below the row.
                QVERIFY(last->mapToItem(flick, QPointF(0, last->height())).y() + 4.0 <= flick->height());
            }
            QCOMPARE(isInView(sidebarRow(scene, QStringLiteral("Page 0"))), changesPage);
        }
    }

    // The ring is outside its row. No item above it in the tree may cut it.
    void sidebarShowsTheFullFocusRing()
    {
        PhosphorControl::ApplicationController app;
        registerFocusPages(app);
        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(scene.load(focusScene));
        const qreal ringOffset = 4.0;
        // The name of the item that cuts the ring of the row, or an empty text.
        const auto cutter = [&](QQuickItem* row) -> QString {
            const QRectF ring =
                QRectF(0, 0, row->width(), row->height()).adjusted(-ringOffset, -ringOffset, ringOffset, ringOffset);
            for (QQuickItem* above = row->parentItem(); above != nullptr; above = above->parentItem()) {
                if (above->clip()
                    && !QRectF(0, 0, above->width(), above->height()).contains(row->mapRectToItem(above, ring))) {
                    return QStringLiteral("cut by ") + QLatin1String(above->metaObject()->className());
                }
            }
            return QString();
        };
        for (const int page : {0, 5, 11, 12, 23}) {
            const QString text = QStringLiteral("Page %1").arg(page);
            QQuickItem* row = nullptr;
            QTRY_VERIFY2((row = sidebarRow(scene, text)) != nullptr, qPrintable(text));
            row->forceActiveFocus(Qt::TabFocusReason);
            QTRY_COMPARE(cutter(row), QString());
        }
    }

    void sidebarCrossScopeDrillFlattenAndAsyncReveal()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QUrl leafUrl = writeTempQml(tempDir, QStringLiteral("RevealLeaf.qml"),
                                          "import QtQuick\n"
                                          "Item { property QtObject controller; property QtObject settingsApp }\n");
        QVERIFY(leafUrl.isValid());

        // Findings 1, 2, 4, 5: cross-scope reveal across the 110ms NavList swap,
        // virtual drill parent without currentPageId, flattenTree inline category
        // sizing without FlowSpring drift, and simultaneous showAdvancedChanged +
        // visibleSetChanged.
        {
            PhosphorControl::ApplicationController app;
            auto* catCtrl = new TestPageController(QStringLiteral("@category/all"), &app);
            app.registerPage(catCtrl, {}, QStringLiteral("Pages"), {});

            auto* inlineCtrl = new TestPageController(QStringLiteral("group-inline"), &app);
            app.registerPage(inlineCtrl, QStringLiteral("@category/all"), QStringLiteral("Inline Group"), {}, {}, true);
            for (int i = 0; i < 6; ++i) {
                auto* ctrl = new TestPageController(QStringLiteral("inline-%1").arg(i), &app);
                app.registerPage(ctrl, QStringLiteral("group-inline"), QStringLiteral("Inline %1").arg(i), leafUrl);
            }

            // Short drill parent (2 leaves < 240px viewport) reproduces the cross-scope race
            // where contentHeight <= height used to clear _revealPending before the 110ms swap.
            auto* shortDrillCtrl = new TestPageController(QStringLiteral("group-short-drill"), &app);
            app.registerPage(shortDrillCtrl, QStringLiteral("@category/all"), QStringLiteral("Short Drill"), {}, {},
                             false);
            for (int i = 0; i < 2; ++i) {
                auto* ctrl = new TestPageController(QStringLiteral("sdrill-%1").arg(i), &app);
                app.registerPage(ctrl, QStringLiteral("group-short-drill"), QStringLiteral("Short %1").arg(i), leafUrl);
            }

            // Tall virtual drill parent (12 leaves > 240px viewport) does not contain top-* pages.
            auto* tallDrillCtrl = new TestPageController(QStringLiteral("group-tall-drill"), &app);
            app.registerPage(tallDrillCtrl, QStringLiteral("@category/all"), QStringLiteral("Tall Drill"), {}, {},
                             false);
            for (int i = 0; i < 12; ++i) {
                auto* ctrl = new TestPageController(QStringLiteral("tdrill-%1").arg(i), &app);
                app.registerPage(ctrl, QStringLiteral("group-tall-drill"), QStringLiteral("Tall %1").arg(i), leafUrl);
            }

            // Bottom top-level pages below the inline category and drill parents.
            for (int i = 0; i < 16; ++i) {
                auto* ctrl = new TestPageController(QStringLiteral("top-%1").arg(i), &app);
                app.registerPage(ctrl, QStringLiteral("@category/all"), QStringLiteral("Top %1").arg(i), leafUrl);
            }
            app.setCurrentPageId(QStringLiteral("inline-0"));

            QmlScene scene;
            scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
            QVERIFY(
                scene.load("import QtQuick\n"
                           "import Phosphor.Settings\n"
                           "Window {\n"
                           "    width: 300\n"
                           "    height: 240\n"
                           "    SettingsSidebar {\n"
                           "        id: sidebar\n"
                           "        objectName: \"testSidebar\"\n"
                           "        anchors.fill: parent\n"
                           "        controller: testApp\n"
                           "        searchEnabled: false\n"
                           "        flattenTree: !controller.registry.showAdvanced\n"
                           "    }\n"
                           "}\n"));

            QQuickItem* sidebar = scene.item(QStringLiteral("testSidebar"));
            QQuickItem* flick = scene.item(QStringLiteral("sidebarFlickable"));
            QQuickItem* navList = scene.item(QStringLiteral("sidebarNavList"));
            QVERIFY(sidebar != nullptr);
            QVERIFY(flick != nullptr);
            QVERIFY(navList != nullptr);

            auto isCurrentRowInViewport = [&]() -> bool {
                QQuickItem* row = navList->property("currentItem").value<QQuickItem*>();
                if (!row || row->height() <= 0.0) {
                    return false;
                }
                const qreal top = row->mapToItem(navList, QPointF(0.0, 0.0)).y();
                const qreal bottom = top + row->height();
                const qreal viewTop = flick->property("contentY").toReal();
                const qreal viewBottom = viewTop + flick->height();
                return top >= viewTop && bottom <= viewBottom;
            };

            QTRY_VERIFY(flick->property("contentHeight").toReal() > flick->height() + 200.0);
            QTRY_VERIFY(!flick->property("_revealPending").toBool());

            // 1. Navigate into the short drill scope, wait for the 110ms swap to finish.
            app.setCurrentPageId(QStringLiteral("sdrill-0"));
            QTRY_COMPARE(navList->property("shownScope").toString(), QStringLiteral("group-short-drill"));
            QTRY_VERIFY(flick->property("contentHeight").toReal() <= flick->height());
            QTRY_VERIFY(!flick->property("_revealPending").toBool());

            // Navigate directly back out to the bottom top-level page; reveal must wait for
            // shownScope === scope after the 110ms fade-out and scroll the item into view.
            app.setCurrentPageId(QStringLiteral("top-15"));
            QTRY_COMPARE(navList->property("shownScope").toString(), QString());
            QTRY_VERIFY(!flick->property("_revealPending").toBool());
            QVERIFY(flick->property("contentY").toReal() > 100.0);
            QVERIFY(isCurrentRowInViewport());

            // 4. Drilling into a tall virtual drill parent that does not contain currentPageId
            // must reset contentY to 0 and clear _revealPending after the swap.
            QMetaObject::invokeMethod(sidebar, "drillInto", Q_ARG(QString, QStringLiteral("group-tall-drill")));
            QTRY_COMPARE(navList->property("shownScope").toString(), QStringLiteral("group-tall-drill"));
            QTRY_VERIFY(flick->property("contentHeight").toReal() > flick->height());
            QTRY_VERIFY(!flick->property("_revealPending").toBool());
            QCOMPARE(flick->property("contentY").toReal(), 0.0);

            // Leave the drill scope back to top-level so top-15 is revealed below inline categories.
            QMetaObject::invokeMethod(sidebar, "drillOut");
            QTRY_COMPARE(navList->property("shownScope").toString(), QString());
            QTRY_VERIFY(!flick->property("_revealPending").toBool());
            QVERIFY(flick->property("contentY").toReal() > 100.0);
            QVERIFY(isCurrentRowInViewport());

            // 2 & 5. Toggle flattenTree via setShowAdvanced(false) (emitting showAdvancedChanged +
            // visibleSetChanged together) while currentPageId sits below inline categories.
            // Fresh inline category delegates must size immediately instead of springing from 0
            // over 350ms, and holdContentHeight() must not fight the in-flight reveal.
            app.registry()->setShowAdvanced(false);
            QTRY_COMPARE(sidebar->property("flattenTree").toBool(), true);
            QTest::qWait(450);
            QCOMPARE(flick->property("_contentHeightFloor").toReal(), 0.0);
            QCOMPARE(flick->property("_revealPending").toBool(), false);
            QVERIFY(flick->property("contentY").toReal() > 100.0);
            QVERIFY(isCurrentRowInViewport());

            // Direct flattenTree toggle back and forth also keeps the current row in view.
            app.registry()->setShowAdvanced(true);
            QTRY_COMPARE(sidebar->property("flattenTree").toBool(), false);
            QTest::qWait(450);
            QVERIFY(isCurrentRowInViewport());
        }

        // Finding 3: pages registered asynchronously after an initially empty SettingsSidebar
        // must still trigger the startup reveal for the initial currentPageId.
        {
            PhosphorControl::ApplicationController app;

            QmlScene scene;
            scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
            QVERIFY(
                scene.load("import QtQuick\n"
                           "import Phosphor.Settings\n"
                           "Window {\n"
                           "    width: 300\n"
                           "    height: 240\n"
                           "    SettingsSidebar {\n"
                           "        id: sidebar\n"
                           "        objectName: \"asyncSidebar\"\n"
                           "        anchors.fill: parent\n"
                           "        controller: testApp\n"
                           "        searchEnabled: false\n"
                           "    }\n"
                           "}\n"));

            QQuickItem* flick = scene.item(QStringLiteral("sidebarFlickable"));
            QQuickItem* navList = scene.item(QStringLiteral("sidebarNavList"));
            QVERIFY(flick != nullptr);
            QVERIFY(navList != nullptr);

            // Let initial empty-model reveal clear _revealPending before pages arrive.
            QTRY_VERIFY(!flick->property("_revealPending").toBool());
            QTest::qWait(50);

            auto* catCtrl = new TestPageController(QStringLiteral("@category/async"), &app);
            app.registerPage(catCtrl, {}, QStringLiteral("Async"), {});
            for (int i = 0; i < 20; ++i) {
                auto* ctrl = new TestPageController(QStringLiteral("async-%1").arg(i), &app);
                app.registerPage(ctrl, QStringLiteral("@category/async"), QStringLiteral("Async %1").arg(i), leafUrl);
            }
            app.setCurrentPageId(QStringLiteral("async-19"));

            QTRY_VERIFY(flick->property("contentHeight").toReal() > flick->height() + 200.0);
            QTRY_VERIFY(!flick->property("_revealPending").toBool());
            QVERIFY(flick->property("contentY").toReal() > 100.0);

            QQuickItem* row = navList->property("currentItem").value<QQuickItem*>();
            QVERIFY(row != nullptr);
            const qreal top = row->mapToItem(navList, QPointF(0.0, 0.0)).y();
            const qreal viewTop = flick->property("contentY").toReal();
            QVERIFY(top >= viewTop);
            QVERIFY(top + row->height() <= viewTop + flick->height());
        }
    }

    /// Two groups can have the same title. Each one opens its own list, and it closes alone.
    void groupsWithTheSameTitleStayApart()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        const QUrl leafUrl = writeTempQml(tempDir, QStringLiteral("SameTitleLeaf.qml"),
                                          "import QtQuick\n"
                                          "Item { property QtObject controller; property QtObject settingsApp }\n");
        QVERIFY(leafUrl.isValid());

        PhosphorControl::ApplicationController app;
        const auto add = [&app, &leafUrl](const QString& id, const QString& parent, const QString& title,
                                          bool page = false) {
            app.registerPage(new TestPageController(id, &app), parent, title, page ? leafUrl : QUrl());
        };
        const QString zones = QStringLiteral("Zones");
        const QString top = QStringLiteral("zones");
        const QString manager = QStringLiteral("manager");
        const QString inner = QStringLiteral("manager-zones");
        const QString innermost = QStringLiteral("manager-zones-zones");
        add(top, {}, zones);
        // A heading in a group can have the title of the group too.
        add(QStringLiteral("@category/zones"), top, zones);
        add(QStringLiteral("top-a"), QStringLiteral("@category/zones"), QStringLiteral("Top A"), true);
        add(QStringLiteral("top-b"), QStringLiteral("@category/zones"), QStringLiteral("Top B"), true);
        add(manager, {}, QStringLiteral("Manager"));
        add(inner, manager, zones);
        add(innermost, inner, zones);
        add(QStringLiteral("inner-a"), innermost, QStringLiteral("Inner A"), true);
        add(QStringLiteral("inner-b"), innermost, QStringLiteral("Inner B"), true);
        add(QStringLiteral("inner-c"), inner, QStringLiteral("Inner C"), true);
        add(QStringLiteral("manager-a"), manager, QStringLiteral("Manager A"), true);
        const QString other = QStringLiteral("other-zones");
        add(other, {}, zones);
        add(QStringLiteral("other-a"), other, QStringLiteral("Other A"), true);
        add(QStringLiteral("other-b"), other, QStringLiteral("Other B"), true);
        // The list shows a group with one page as that page, with the title of the group.
        const QString folded = QStringLiteral("folded-zones");
        add(folded, {}, zones);
        add(QStringLiteral("folded-inner"), folded, zones);
        add(QStringLiteral("folded-a"), QStringLiteral("folded-inner"), QStringLiteral("Folded A"), true);
        add(QStringLiteral("folded-b"), folded, QStringLiteral("Folded B"), true);
        app.setCurrentPageId(QStringLiteral("top-a"));

        QmlScene scene;
        scene.engine().rootContext()->setContextProperty(QStringLiteral("testApp"), &app);
        QVERIFY(
            scene.load("import QtQuick\n"
                       "import Phosphor.Settings\n"
                       "Window {\n"
                       "    width: 300\n"
                       "    height: 600\n"
                       "    SettingsSidebar {\n"
                       "        objectName: \"testSidebar\"\n"
                       "        anchors.fill: parent\n"
                       "        controller: testApp\n"
                       "        flattenTree: !controller.registry.showAdvanced\n"
                       "    }\n"
                       "}\n"));
        QQuickItem* const sidebar = scene.item(QStringLiteral("testSidebar"));
        QQuickItem* const navList = scene.item(QStringLiteral("sidebarNavList"));
        QVERIFY(sidebar != nullptr);
        QVERIFY(navList != nullptr);
        const auto rows = [navList] {
            QList<QQuickItem*> out = QmlScene::withProperty(navList, "isDrill");
            out.removeIf([](QQuickItem* row) {
                return !row->property("text").isValid();
            });
            return out;
        };
        const auto texts = [&rows] {
            QStringList out;
            for (QQuickItem* row : rows()) {
                out << row->property("text").toString();
            }
            return out;
        };
        const auto scope = [sidebar] {
            return sidebar->property("currentParentId").toString();
        };
        const auto shown = [navList] {
            return navList->property("shownScope").toString();
        };

        QTRY_COMPARE(shown(), top);
        QCOMPARE(scope(), top);
        QTRY_COMPARE(texts(), (QStringList{zones, QStringLiteral("Top A"), QStringLiteral("Top B")}));

        // A click on the other group with that title shows its own pages.
        QVERIFY(QMetaObject::invokeMethod(sidebar, "drillInto", Q_ARG(QString, manager)));
        QTRY_COMPARE(texts(), (QStringList{QStringLiteral("Manager"), zones, QStringLiteral("Manager A")}));
        scene.click(rows().at(1));
        QTRY_COMPARE(texts(), (QStringList{zones, zones, QStringLiteral("Inner C")}));
        QCOMPARE(scope(), inner);
        scene.click(rows().at(1));
        QTRY_COMPARE(texts(), (QStringList{zones, QStringLiteral("Inner A"), QStringLiteral("Inner B")}));
        QCOMPARE(scope(), innermost);
        QVERIFY(QMetaObject::invokeMethod(sidebar, "drillOut"));
        QTRY_COMPARE(shown(), inner);
        QVERIFY(QMetaObject::invokeMethod(sidebar, "drillOut"));
        QTRY_COMPARE(shown(), manager);

        // The list goes to the group of the current page.
        app.setCurrentPageId(QStringLiteral("inner-c"));
        QTRY_COMPARE(shown(), inner);
        app.setCurrentPageId(QStringLiteral("top-b"));
        QTRY_COMPARE(shown(), top);
        QVERIFY(QMetaObject::invokeMethod(sidebar, "drillInto", Q_ARG(QString, folded)));
        QTRY_COMPARE(texts(), (QStringList{zones, zones, QStringLiteral("Folded B")}));
        QCOMPARE(scope(), folded);

        // The flat list has the groups as categories, and one closes alone.
        app.registry()->setShowAdvanced(false);
        QTRY_COMPARE(sidebar->property("flattenTree").toBool(), true);
        QTRY_VERIFY(texts().contains(QStringLiteral("Top A")) && texts().contains(QStringLiteral("Other A")));
        QVERIFY(QMetaObject::invokeMethod(sidebar, "toggleCategory", Q_ARG(QString, top)));
        QTRY_VERIFY(!texts().contains(QStringLiteral("Top A")));
        QVERIFY(texts().contains(QStringLiteral("Other A")));
    }
};

QTEST_MAIN(TestSettingsShellWindow)
#include "test_settings_shell_window.moc"

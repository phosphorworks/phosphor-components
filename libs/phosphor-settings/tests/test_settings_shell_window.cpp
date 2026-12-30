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

#include <QDir>
#include <QFile>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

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

private Q_SLOTS:
    void initTestCase()
    {
        QQuickStyle::setStyle(QStringLiteral("Phosphor.Style"));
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
        QVERIFY(okError != nullptr);
        QCOMPARE(okError->isVisible(), false);

        // Verify failed extension shows error card and Open module page button.
        QQuickItem* failFrame = scene.item(QStringLiteral("module-extension:mod-c:sec-fail"));
        QVERIFY(failFrame != nullptr);
        QQuickItem* failError = nullptr;
        for (QQuickItem* child : failFrame->childItems()) {
            if (child->objectName() == QLatin1String("module-extension-error")) {
                failError = child;
            }
        }
        QVERIFY(failError != nullptr);
        QVERIFY(failError->isVisible());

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
};

QTEST_MAIN(TestSettingsShellWindow)
#include "test_settings_shell_window.moc"

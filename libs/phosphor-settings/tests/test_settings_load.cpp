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
#include <QQuickStyle>
#include <QRegularExpression>
#include <QSet>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include <memory>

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

        const QString source = QStringLiteral("import QtQuick\nimport Phosphor.Settings\n%1 { %2 }\n")
                                   .arg(name, requiredProperties.value(name));

        QQmlComponent component(&engine);
        component.setData(source.toUtf8(), QUrl(QStringLiteral("inline.qml")));
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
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

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// Every component of Phosphor.Components loads and instantiates with no QML
// warnings and no org.kde.kirigami imports. In this repository's tree
// org.phosphor.animation (phosphor-libs) is linked in, so every load error
// fails. Only a configure of this library on its own, without phosphor-libs,
// skips the components that import it.

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QRegularExpression>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include <memory>

Q_IMPORT_QML_PLUGIN(Phosphor_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
#ifdef PHOSPHOR_COMPONENTS_WITH_ANIMATION
Q_IMPORT_QML_PLUGIN(org_phosphor_animationPlugin)
#endif

class TestComponentsLoad : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void load_data()
    {
        QTest::addColumn<QString>("name");
        const QStringList files = QString::fromUtf8(PHOSPHOR_COMPONENTS_QML_FILES).split(QLatin1Char('|'));
        QVERIFY(files.size() > 1);
        for (const QString& file : files) {
            const QString name = QFileInfo(file).completeBaseName();
            QTest::newRow(qPrintable(name)) << name;
        }
    }

    void load()
    {
        QFETCH(QString, name);
        // A QML warning names its file and line. A binding that reads a name
        // that does not exist gives one.
        QTest::failOnWarning(QRegularExpression(QStringLiteral("\\.qml:\\d+")));

        QQmlEngine engine;
        QQmlComponent component(&engine);
        // Components with required properties get what a host passes: real
        // shapes, so their delegates (zones, parameter rows) are built too.
        static const QString kZone =
            QStringLiteral("{ relativeGeometry: { x: 0, y: 0, width: 0.5, height: 1 }, zoneNumber: 1 }");
        static const QString kParameters = QStringLiteral(
            "parameters: [{ id: \"speed\", name: \"Speed\", type: \"float\", group: \"Motion\", "
            "default: 1.0, min: 0, max: 2, step: 0.1 }]; currentValues: ({ speed: 1.0 })");
        static const QHash<QString, QString> requiredProperties{
            {QStringLiteral("AlgorithmPreview"),
             QStringLiteral("zones: [") + kZone + QStringLiteral("]; capabilities: ({ supportsMasterCount: true })")},
            {QStringLiteral("AlgorithmPreviewCard"),
             QStringLiteral("title: \"Columns\"; description: \"Side by side\"; zones: [") + kZone
                 + QStringLiteral("]; capabilities: ({ supportsMemory: true, reflowsOnResize: true })")},
            {QStringLiteral("AxisChevron"),
             QStringLiteral("direction: 0; arm: 6; thickness: 1; strokeColor: \"white\"")},
            {QStringLiteral("CapabilityBadgeRow"),
             QStringLiteral("layoutData: ({ supportsMemory: true, reflowsOnResize: true, "
                            "supportsScriptState: true, supportsSingleWindow: true, reflowsOnFocus: true })")},
            {QStringLiteral("CategoryMenuButton"), QStringLiteral("items: [{ id: \"a\", name: \"Alpha\" }]")},
            {QStringLiteral("CurveEditorPanel"),
             QStringLiteral("curve: \"cubic-bezier(0.33, 1.00, 0.68, 1.00)\"; showDuration: true")},
            {QStringLiteral("CurveThumbnail"),
             QStringLiteral("curve: \"cubic-bezier(0.33, 1.00, 0.68, 1.00)\"; timingMode: 0")},
            {QStringLiteral("DisplayMap"),
             QStringLiteral("screens: [{ name: \"DP-1\", x: 0, y: 0, width: 1920, height: 1080, "
                            "label: \"Primary\", overrideCount: 2, hasOverrides: true }]")},
            {QStringLiteral("PackPreview"), QStringLiteral("previewKind: \"zone\"; active: true")},
            {QStringLiteral("ParameterRow"),
             QStringLiteral("paramData: ({ id: \"p\", name: \"P\", type: \"float\" }); currentValues: ({ p: 0.5 })")},
            {QStringLiteral("ParameterSection"), QStringLiteral("title: \"Colours\"")},
            {QStringLiteral("ParameterEditor"), kParameters},
            {QStringLiteral("ProfileDiffView"),
             QStringLiteral("rows: [{ section: \"General\", label: \"Gap\", oldValue: \"4\", newValue: \"8\", "
                            "source: ({ key: \"gap\" }) }]; revertable: true")},
            {QStringLiteral("ShaderErrorBanner"), QStringLiteral("errorLog: \"compile error\"")},
            {QStringLiteral("ShaderParamsEditor"), kParameters},
            {QStringLiteral("ZonePreview"), QStringLiteral("zones: [") + kZone + QStringLiteral("]")},
            {QStringLiteral("LayoutCard"),
             QStringLiteral("previewWidth: 160; previewHeight: 90; layoutData: ({ displayName: \"Halves\", "
                            "category: 0, zones: [")
                 + kZone + QStringLiteral("] })")},
        };
        const QString source = name == QLatin1String("ZoneColorDefaults")
            ? QStringLiteral(
                  "import QtQuick\nimport Phosphor.Components\nQtObject { property var c: ZoneColorDefaults }\n")
            : QStringLiteral("import QtQuick\nimport Phosphor.Components\n%1 { %2 }\n")
                  .arg(name, requiredProperties.value(name));
        component.setData(source.toUtf8(), QUrl(QStringLiteral("inline.qml")));
        if (component.isError()) {
            const QString errors = component.errorString();
#ifndef PHOSPHOR_COMPONENTS_WITH_ANIMATION
            if (errors.contains(QLatin1String("org.phosphor.animation")) && !animationAvailable(engine)) {
                QSKIP("needs org.phosphor.animation (phosphor-libs), which this build does not have");
            }
#endif
            QFAIL(qPrintable(errors));
        }
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        if (name == QLatin1String("ZoneColorDefaults")) {
            auto* defaults = object->property("c").value<QObject*>();
            QVERIFY2(defaults, "ZoneColorDefaults singleton did not load");
            QVERIFY(defaults->property("activeZoneColor").value<QColor>().isValid());
            QVERIFY(defaults->property("inactiveZoneColor").value<QColor>().isValid());
            QVERIFY(defaults->property("zoneBorderColor").value<QColor>().isValid());
            QVERIFY(defaults->property("previewActiveZoneColor").value<QColor>().isValid());
            QVERIFY(defaults->property("previewInactiveZoneColor").value<QColor>().isValid());
            QVERIFY(defaults->property("previewZoneBorderColor").value<QColor>().isValid());
            QVERIFY(defaults->property("tabActiveColor").value<QColor>().isValid());
            QVERIFY(defaults->property("tabInactiveBarColor").value<QColor>().isValid());
            QVERIFY(defaults->property("tabUrgentColor").value<QColor>().isValid());
        }
    }

    // LayoutCard accepts both a Phosphor.Design Icons name and a freedesktop
    // theme icon name for placeholderIcon without QML warnings, dispatching
    // each to its corresponding renderer.
    void layoutCardPlaceholderIcon_data()
    {
        QTest::addColumn<QString>("iconName");
        QTest::addColumn<bool>("expectDesignIcon");
        QTest::newRow("design-icon") << QStringLiteral("zones") << true;
        QTest::newRow("freedesktop-icon") << QStringLiteral("edit-none") << false;
    }

    void layoutCardPlaceholderIcon()
    {
        QFETCH(QString, iconName);
        QFETCH(bool, expectDesignIcon);
        QTest::failOnWarning(QRegularExpression(QStringLiteral("\\.qml:\\d+")));

        QQmlEngine engine;
        QQmlComponent component(&engine);
        const QString source = QStringLiteral(
                                   "import QtQuick\nimport Phosphor.Components\n"
                                   "LayoutCard { previewWidth: 160; previewHeight: 90; "
                                   "placeholderIcon: \"%1\"; layoutData: ({ displayName: \"None\", zones: [] }) }\n")
                                   .arg(iconName);
        component.setData(source.toUtf8(), QUrl(QStringLiteral("placeholder.qml")));
#ifndef PHOSPHOR_COMPONENTS_WITH_ANIMATION
        if (component.isError() && component.errorString().contains(QLatin1String("org.phosphor.animation"))
            && !animationAvailable(engine)) {
            QSKIP("needs org.phosphor.animation (phosphor-libs), which this build does not have");
        }
#endif
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));

        // The item of a Loader is a visual child, and not a child object.
        QHash<QString, QQuickItem*> placeholders;
        QList<QQuickItem*> left{qobject_cast<QQuickItem*>(object.get())};
        while (!left.isEmpty()) {
            QQuickItem* const item = left.takeFirst();
            left.append(item->childItems());
            if (item->objectName().startsWith(QLatin1String("placeholder"))) {
                placeholders.insert(item->objectName(), item);
            }
        }
        const QQuickItem* const designIcon = placeholders.value(QStringLiteral("placeholderDesignIcon"));
        const QQuickItem* const themeIcon = placeholders.value(QStringLiteral("placeholderThemeIcon"));
        QVERIFY2(designIcon, "placeholderDesignIcon child not found");
        QCOMPARE(designIcon->property("visible").toBool(), expectDesignIcon);
        // Each image asks the icon theme, so a symbol of the design system makes none.
        QCOMPARE(themeIcon != nullptr, !expectDesignIcon);
        QCOMPARE((expectDesignIcon ? designIcon : themeIcon)->property("name").toString(), iconName);
        if (themeIcon) {
            QVERIFY(themeIcon->property("visible").toBool());
            QVERIFY(themeIcon->width() > 0.0);
        }
    }

    // No QML file in Phosphor.Components imports org.kde.kirigami.
    void noKirigamiImports()
    {
        const QDir sourceDir(QString::fromUtf8(PHOSPHOR_COMPONENTS_SOURCE_DIR));
        const QStringList files = QString::fromUtf8(PHOSPHOR_COMPONENTS_QML_FILES).split(QLatin1Char('|'));
        QVERIFY(files.size() > 1);
        for (const QString& relPath : files) {
            QFile file(sourceDir.filePath(relPath));
            QVERIFY2(file.open(QIODevice::ReadOnly | QIODevice::Text), qPrintable(file.fileName()));
            const QString content = QString::fromUtf8(file.readAll());
            QVERIFY2(!content.contains(QLatin1String("org.kde.kirigami"), Qt::CaseInsensitive),
                     qPrintable(relPath + QStringLiteral(" still imports org.kde.kirigami")));
            QVERIFY2(!content.contains(QLatin1String("Kirigami.")),
                     qPrintable(relPath + QStringLiteral(" still references Kirigami")));
        }
    }

    // A mark of true says "Changed here". A string mark is the text the row says
    // instead, for a value that an ancestor of the assignment stores.
    void overrideHint()
    {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(
            "import QtQuick\nimport Phosphor.Components\n"
            "ParameterEditor { parameters: []; currentValues: ({}); "
            "overriddenParams: ({ own: true, inherited: \"Changed on All Windows.\", off: false }) }\n",
            QUrl(QStringLiteral("inline.qml")));
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> editor(component.create());
        QVERIFY2(editor, qPrintable(component.errorString()));
        const auto hint = [&editor](const QString& paramId) {
            QVariant result;
            QMetaObject::invokeMethod(editor.get(), "overrideHint", Q_RETURN_ARG(QVariant, result),
                                      Q_ARG(QVariant, paramId));
            return result.toString();
        };
        QCOMPARE(hint(QStringLiteral("own")), QStringLiteral("Changed here, on top of the selected preset."));
        QCOMPARE(hint(QStringLiteral("inherited")), QStringLiteral("Changed on All Windows."));
        QCOMPARE(hint(QStringLiteral("off")), QString());
        QCOMPARE(hint(QStringLiteral("absent")), QString());
    }

private:
    static bool animationAvailable(QQmlEngine& engine)
    {
        QQmlComponent probe(&engine);
        probe.setData("import org.phosphor.animation\nimport QtQuick\nQtObject {}\n",
                      QUrl(QStringLiteral("probe.qml")));
        return !probe.isError();
    }
};

QTEST_MAIN(TestComponentsLoad)
#include "test_components_load.moc"

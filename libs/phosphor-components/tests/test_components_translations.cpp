// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The compiled catalogs resolve the components' qsTr() strings under their
// component contexts, and the English one supplies the plural forms that the
// source text alone cannot.

#include <QCoreApplication>
#include <QTest>
#include <QTranslator>

class TestComponentsTranslations : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void englishCarriesThePluralForms()
    {
        QTranslator translator;
        QVERIFY(translator.load(QStringLiteral("phosphor-components_en"), QStringLiteral(PHOSPHOR_COMPONENTS_QM_DIR)));
        QCoreApplication::installTranslator(&translator);
        QCOMPARE(QCoreApplication::translate("ParameterSection", "%n parameter. Click to expand.",
                                             "@info:tooltip collapsed section", 3),
                 QStringLiteral("3 parameters. Click to expand."));
        QCOMPARE(QCoreApplication::translate("ParameterSection", "%n parameter. Click to expand.",
                                             "@info:tooltip collapsed section", 1),
                 QStringLiteral("1 parameter. Click to expand."));
        QCOMPARE(QCoreApplication::translate("DisplayMap", "%n override", "@label:badge", 1),
                 QStringLiteral("1 override"));
        QCOMPARE(QCoreApplication::translate("DisplayMap", "%n override", "@label:badge", 3),
                 QStringLiteral("3 overrides"));
        QCOMPARE(
            QCoreApplication::translate("DisplayMap", "%1: %n override", "@label:badge", 2).arg(QStringLiteral("DP-1")),
            QStringLiteral("DP-1: 2 overrides"));
        QCOMPARE(QCoreApplication::translate("LayoutPicker", "%n zone", "@info:status", 1), QStringLiteral("1 zone"));
        QCOMPARE(QCoreApplication::translate("LayoutPicker", "%n zone", "@info:status", 4), QStringLiteral("4 zones"));
        QCoreApplication::removeTranslator(&translator);
    }

    void germanTranslatesUnderTheComponentContext()
    {
        QTranslator translator;
        QVERIFY(translator.load(QStringLiteral("phosphor-components_de"), QStringLiteral(PHOSPHOR_COMPONENTS_QM_DIR)));
        QCoreApplication::installTranslator(&translator);
        QCOMPARE(
            QCoreApplication::translate("ShaderErrorBanner", "Shader failed to load", "@info:status shader preview"),
            QStringLiteral("Shader konnte nicht geladen werden"));
        QCoreApplication::removeTranslator(&translator);
    }
};

QTEST_GUILESS_MAIN(TestComponentsTranslations)
#include "test_components_translations.moc"

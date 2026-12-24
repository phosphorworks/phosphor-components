// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A plugin that links the shared library of Phosphor.Design, and the QML module
// that the program loads, use the same copy of the fonts.

#include "ModuleFonts.h"

#include <QLibrary>
#include <QSignalSpy>

class TestFontsShared : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void aPluginAndTheModuleRegisterTheFontsOneTime()
    {
        QLibrary plugin(QStringLiteral(PHOSPHOR_DESIGN_TEST_PLUGIN));
        QVERIFY2(plugin.load(), qPrintable(plugin.errorString()));
        const auto usesFonts = reinterpret_cast<bool (*)()>(plugin.resolve("phosphorDesignPluginUsesFonts"));
        QVERIFY(usesFonts);
        QVERIFY(usesFonts());

        QSignalSpy spy(qGuiApp, &QGuiApplication::fontDatabaseChanged);
        checkModuleFonts(QStringLiteral(PHOSPHOR_DESIGN_IMPORT_DIR));
        QCOMPARE(spy.count(), 0);
    }
};

QTEST_MAIN(TestFontsShared)
#include "test_fonts_shared.moc"

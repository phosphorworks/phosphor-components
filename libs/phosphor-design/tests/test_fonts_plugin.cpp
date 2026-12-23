// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The installed plugin of Phosphor.Design brings the bundled fonts to a program
// that links nothing of the module.

#include "ModuleFonts.h"

class TestFontsPlugin : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void thePluginBringsItsFonts()
    {
        checkModuleFonts(QStringLiteral(PHOSPHOR_DESIGN_IMPORT_DIR));
    }
};

QTEST_MAIN(TestFontsPlugin)
#include "test_fonts_plugin.moc"

// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// The QML files of the source tree with the bundled fonts compiled into the
// program (phosphor_design_add_fonts with SOURCES), as the storybook loads them.

#include "ModuleFonts.h"

#include <DesignFonts.h>

class TestFontsSource : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void theProgramBringsTheFonts()
    {
        qmlRegisterType<PhosphorDesign::DesignFonts>("Phosphor.Design", 1, 0, "DesignFonts");
        checkModuleFonts(QStringLiteral(PHOSPHOR_DESIGN_IMPORT_DIR));
    }
};

QTEST_MAIN(TestFontsSource)
#include "test_fonts_source.moc"

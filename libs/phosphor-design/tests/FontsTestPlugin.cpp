// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

// A plugin that calls each function of Fonts.h from the shared library.

#include <PhosphorDesign/Fonts.h>

#include <QLocale>
#include <QStringList>

extern "C" Q_DECL_EXPORT bool phosphorDesignPluginUsesFonts()
{
    PhosphorDesign::registerFonts();
    return PhosphorDesign::uiFontFamily() == QStringLiteral("Manrope")
        && PhosphorDesign::monoFontFamily() == QStringLiteral("JetBrains Mono")
        && PhosphorDesign::strongFontWeight(QStringLiteral("Manrope")) == 600
        && PhosphorDesign::interfaceFontFamilies(QLocale(QLocale::English)).contains(QStringLiteral("Manrope"));
}

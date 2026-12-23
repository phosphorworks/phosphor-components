// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "PhosphorDesign/Fonts.h"

#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QStringList>

namespace PhosphorDesign {
namespace {

Q_LOGGING_CATEGORY(lcFonts, "phosphor.design.fonts", QtWarningMsg)

// @p selected, else @p bundled, else an empty string.
QString firstAvailable(const QString& selected, const QString& bundled)
{
    if (!selected.isEmpty() && QFontDatabase::hasFamily(selected)) {
        return selected;
    }
    return QFontDatabase::hasFamily(bundled) ? bundled : QString();
}

// The weight of strong text in the type scale.
constexpr int kStrong = QFont::DemiBold;

// The weight of the lightest upright face of @p family with kStrong or more, or
// 0 when it has none.
int lightestStrongFace(const QString& family)
{
    int found = 0;
    const QStringList styles = QFontDatabase::styles(family);
    for (const QString& style : styles) {
        const int weight = QFontDatabase::weight(family, style);
        if (weight >= kStrong && (found == 0 || weight < found) && !QFontDatabase::italic(family, style)) {
            found = weight;
        }
    }
    return found;
}

} // namespace

bool registerFonts()
{
    static const bool registered = [] {
        // The static files, and not the variable ones: Qt Quick draws each
        // weight of a variable font that is registered by its path with the
        // default instance, which is ExtraLight in Manrope (Qt 6.12.1).
        const QString files[] = {
            QStringLiteral(":/phosphor-design/fonts/manrope/manrope-medium.ttf"),
            QStringLiteral(":/phosphor-design/fonts/manrope/manrope-semibold.ttf"),
            QStringLiteral(":/phosphor-design/fonts/jetbrains-mono/JetBrainsMono-Medium.ttf"),
            QStringLiteral(":/phosphor-design/fonts/jetbrains-mono/JetBrainsMono-SemiBold.ttf"),
        };
        bool all = true;
        for (const QString& file : files) {
            if (QFontDatabase::addApplicationFont(file) < 0) {
                qCWarning(lcFonts) << "cannot use the bundled font" << file;
                all = false;
            }
        }
        return all;
    }();
    return registered;
}

QString uiFontFamily(const QString& selected)
{
    registerFonts();
    const QString family = firstAvailable(selected, QStringLiteral("Manrope"));
    return family.isEmpty() ? QGuiApplication::font().family() : family;
}

QString monoFontFamily(const QString& selected)
{
    registerFonts();
    const QString family = firstAvailable(selected, QStringLiteral("JetBrains Mono"));
    return family.isEmpty() ? QFontDatabase::systemFont(QFontDatabase::FixedFont).family() : family;
}

int strongFontWeight(const QString& family)
{
    registerFonts();
    // The font that Qt draws for the name: a generic name such as "monospace"
    // has no faces of its own.
    const int weight = lightestStrongFace(QFontInfo(QFont(family)).family());
    return weight != 0 ? weight : QFont::Bold;
}

} // namespace PhosphorDesign

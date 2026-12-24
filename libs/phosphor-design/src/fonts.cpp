// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "PhosphorDesign/Fonts.h"

#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QRawFont>
#include <QSet>
#include <QStringList>

#include <algorithm>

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

// The letters that text in @p language needs. Qt has no list of them, so they
// come from the names of the months, the days and the language itself. A
// language with Latin letters needs A to Z too, for the letters that these
// names do not use.
QSet<char32_t> lettersOf(const QLocale& locale)
{
    // The system locale takes these names from LC_TIME, which can be another
    // language than the one of the interface.
    const QLocale language(locale.language(), locale.script(), locale.territory());
    QString text = language.nativeLanguageName();
    for (int month = 1; month <= 12; ++month) {
        text += language.standaloneMonthName(month) + language.monthName(month);
    }
    for (int day = 1; day <= 7; ++day) {
        text += language.standaloneDayName(day) + language.dayName(day);
    }
    const QLocale::Script script = language.script();
    if (script == QLocale::LatinScript) {
        text += QStringLiteral("abcdefghijklmnopqrstuvwxyz");
    }
    // Only these scripts have capitals in normal text. Unicode has capitals for
    // Georgian too, which most Georgian fonts do not have.
    if (script == QLocale::LatinScript || script == QLocale::CyrillicScript || script == QLocale::GreekScript) {
        text += language.toUpper(text);
    }
    QSet<char32_t> letters;
    const QList<uint> characters = text.toUcs4();
    for (const uint character : characters) {
        // Not a modifier letter: some languages write one as an apostrophe, such as
        // U+02BC in Ukrainian, and most fonts do not have it.
        if (QChar::isLetter(character) && QChar::category(character) != QChar::Letter_Modifier) {
            letters.insert(character);
        }
    }
    return letters;
}

// Whether the file of @p font says that it has symbols on the places of the
// letters: the class 12 of the field sFamilyClass in its OS/2 table.
bool isSymbolic(const QRawFont& font)
{
    constexpr qsizetype kClassOffset = 30;
    constexpr char kSymbolicClass = 12;
    const QByteArray table = font.fontTable("OS/2");
    return table.size() > kClassOffset && table.at(kClassOffset) == kSymbolicClass;
}

// Whether text with @p letters can use the installed @p family.
bool drawsLetters(const QString& family, const QSet<char32_t>& letters)
{
    if (QFontDatabase::isPrivateFamily(family)) {
        return false;
    }
    const QRawFont font = QRawFont::fromFont(QFont(family));
    return !isSymbolic(font) && std::ranges::all_of(letters, [&font](char32_t letter) {
        return font.supportsCharacter(letter);
    });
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

bool isInterfaceFont(const QString& family, const QLocale& language)
{
    registerFonts();
    // The names of interfaceFontFamilies(). hasFamily() would also accept an
    // empty name or an alias that is in no list, for which fontconfig gives
    // another family. The list has "Name [Foundry]" for a family with faces of
    // two foundries.
    const QStringList families = QFontDatabase::families();
    const bool installed = !family.isEmpty() && std::ranges::any_of(families, [&family](const QString& entry) {
        return entry.startsWith(family, Qt::CaseInsensitive)
            && (entry.size() == family.size()
                || (entry.endsWith(QLatin1Char(']'))
                    && entry.indexOf(QLatin1String(" ["), family.size()) == family.size()));
    });
    if (!installed) {
        return false;
    }
    const QSet<char32_t> letters = lettersOf(language);
    if (drawsLetters(family, letters)) {
        return true;
    }
    // A letter that the bundled font does not have either is no reason to
    // prefer that font: both take it from another font.
    const QRawFont bundled = QRawFont::fromFont(QFont(QStringLiteral("Manrope")));
    QSet<char32_t> needed = lettersOf(QLocale(QLocale::English));
    for (const char32_t letter : letters) {
        if (bundled.supportsCharacter(letter)) {
            needed.insert(letter);
        }
    }
    return drawsLetters(family, needed);
}

QStringList interfaceFontFamilies(const QLocale& language)
{
    registerFonts();
    const QSet<char32_t> letters = lettersOf(language);
    QStringList families = QFontDatabase::families();
    families.removeIf([&letters](const QString& family) {
        return !drawsLetters(family, letters);
    });
    return families;
}

} // namespace PhosphorDesign

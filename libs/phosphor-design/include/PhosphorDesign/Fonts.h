// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <QLocale>
#include <QString>
#include <QStringList>
#include <QtGlobal>

// The build of the shared library defines the first name, and each target that
// links it gets the second one. The static library needs neither.
#if defined(PHOSPHORDESIGN_BUILD_SHARED)
#define PHOSPHORDESIGN_EXPORT Q_DECL_EXPORT
#elif defined(PHOSPHORDESIGN_USE_SHARED)
#define PHOSPHORDESIGN_EXPORT Q_DECL_IMPORT
#else
#define PHOSPHORDESIGN_EXPORT
#endif

// The fonts of the design, for C++ code that draws text. QML code reads
// `Metrics` of Phosphor.Design, which uses these functions.
//
// Each function needs a QGuiApplication, and is for its thread. The shared library
// of the module exports them, for a plugin of a program that loads that library.

namespace PhosphorDesign {

/// Makes the bundled fonts, Manrope and JetBrains Mono, available to this
/// process. They are application fonts of Qt: no file is written, and no other
/// program sees them. The first call registers them, and each later call does
/// nothing. The functions below call it. Call it directly before code that asks
/// for one of the two fonts by name.
///
/// A copy that the user installed stays available beside the bundled one. The
/// bundled files add the weights 500 and 600 where that copy has none.
///
/// False when Qt did not accept a file.
PHOSPHORDESIGN_EXPORT bool registerFonts();

/// The font for UI text: @p selected, the family that the user chose, when it is
/// available. For an empty or a missing family it is the bundled Manrope, or
/// the font of the application when that one is not available.
[[nodiscard]] PHOSPHORDESIGN_EXPORT QString uiFontFamily(const QString& selected = {});

/// The font for values, keys and code: @p selected when it is available, else
/// the bundled JetBrains Mono, or the fixed-width font of the system when that
/// one is not available.
[[nodiscard]] PHOSPHORDESIGN_EXPORT QString monoFontFamily(const QString& selected = {});

/// The weight for strong text in @p family: 600 when the family has it, else
/// its next heavier weight. For a family with nothing heavier than 500 it is
/// 700, because Qt then makes an artificial bold. Without this, Qt can draw
/// 600 with the face of 500, and strong text looks like body text.
///
/// The faces of the family decide, so the value can change when a font is
/// added (QGuiApplication::fontDatabaseChanged).
[[nodiscard]] PHOSPHORDESIGN_EXPORT int strongFontWeight(const QString& family);

/// Whether the interface can show its text with @p family: the family is
/// installed, is not a private one of the system, has the letters of
/// @p language, and is not a symbol font. For a family that comes from outside,
/// such as the font of the desktop.
///
/// A letter that the bundled Manrope does not have either does not count. The
/// family must then have A to Z.
///
/// It accepts the names that interfaceFontFamilies() gives. With fontconfig
/// these include "Sans Serif", "Serif" and "Monospace", which a user can select.
///
/// It opens the font. The value can change when the application adds or removes
/// a font (QGuiApplication::fontDatabaseChanged).
[[nodiscard]] PHOSPHORDESIGN_EXPORT bool isInterfaceFont(const QString& family, const QLocale& language);

/// The families that a list of interface fonts offers, in the order of the font
/// database. @p language is the language that the interface shows.
///
/// A family is in the list when it has the letters of @p language: cursor and
/// icon fonts, and the fonts of other scripts, are not. A family whose file says
/// that it is symbolic is not in the list either: it draws pictures or other
/// letters for A to Z. The private families of the system are left out.
///
/// The list does not know the font that the user selected before. An app shows
/// that one also when the list does not have it.
///
/// It opens each font of the system, which takes about 0.4 s for 700 families
/// at the first call. Call it when a list is about to show, and not at start.
[[nodiscard]] PHOSPHORDESIGN_EXPORT QStringList interfaceFontFamilies(const QLocale& language);

} // namespace PhosphorDesign

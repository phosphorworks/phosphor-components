// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <QString>

// The fonts of the design, for C++ code that draws text. QML code reads
// `Metrics` of Phosphor.Design, which uses these functions.
//
// Each function needs a QGuiApplication, and is for its thread.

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
bool registerFonts();

/// The font for UI text: @p selected, the family that the user chose, when it is
/// available. For an empty or a missing family it is the bundled Manrope, or
/// the font of the application when that one is not available.
[[nodiscard]] QString uiFontFamily(const QString& selected = {});

/// The font for values, keys and code: @p selected when it is available, else
/// the bundled JetBrains Mono, or the fixed-width font of the system when that
/// one is not available.
[[nodiscard]] QString monoFontFamily(const QString& selected = {});

/// The weight for strong text in @p family: 600 when the family has it, else
/// its next heavier weight. For a family with nothing heavier than 500 it is
/// 700, because Qt then makes an artificial bold. Without this, Qt can draw
/// 600 with the face of 500, and strong text looks like body text.
///
/// The faces of the family decide, so the value can change when a font is
/// added (QGuiApplication::fontDatabaseChanged).
[[nodiscard]] int strongFontWeight(const QString& family);

} // namespace PhosphorDesign

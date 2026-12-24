#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
"""Writes the fonts that test_fonts reads, beside this file. Needs fontTools.

Each font draws a box for the letters A to Z, a to z and the digits. A heavier font has a wider
box, so a test can measure which face Qt draws. The tests read the fonts from the repository,
and no build runs this program.
"""

import pathlib

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

# Family, and its styles: the name and the weight.
FAMILIES = {
    # As the Noto Sans of some distributions: 500 and 700, and no 600.
    "Phosphor Test Sans": {"Medium": 500, "Bold": 700},
    # The next heavier weight after 600 is 900.
    "Phosphor Test Black": {"Medium": 500, "Black": 900},
    # As DejaVu Sans: 400 and 700, and nothing between them.
    "Phosphor Test Plain": {"Regular": 400, "Bold": 700},
    # Nothing heavier than 400.
    "Phosphor Test Light": {"Regular": 400},
    # A real 600.
    "Phosphor Test Semi": {"Medium": 500, "SemiBold": 600, "Bold": 700},
}
# As D050000L: the file says that it draws symbols for the letters.
SYMBOLIC = "Phosphor Test Symbols"
# As cursor and icon fonts: no letters.
NO_LETTERS = "Phosphor Test Icons"
LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"


def box(right: int, top: int):
    pen = TTGlyphPen(None)
    pen.moveTo((50, 0))
    pen.lineTo((50, top))
    pen.lineTo((right, top))
    pen.lineTo((right, 0))
    pen.closePath()
    return pen.glyph()


def write(family: str, style: str, weight: int, path: pathlib.Path, letters: str = LETTERS, family_class: int = 0) -> None:
    builder = FontBuilder(1000, isTTF=True)
    names = [f"letter{ord(letter)}" for letter in letters]
    builder.setupGlyphOrder([".notdef", "space", *names])
    builder.setupCharacterMap({32: "space"} | {ord(l): n for l, n in zip(letters, names)})
    builder.setupGlyf({".notdef": box(550, 700), "space": TTGlyphPen(None).glyph()} | {n: box(50 + weight // 2, 700) for n in names})
    builder.setupHorizontalMetrics({name: (600, 50) for name in [".notdef", "space", *names]})
    builder.setupHorizontalHeader(ascent=900, descent=-200)
    plain = style in ("Regular", "Bold")
    builder.setupNameTable(
        {
            "copyright": "2026 Phosphor Works Team",
            "familyName": family if plain else f"{family} {style}",
            "styleName": style if plain else "Regular",
            "uniqueFontIdentifier": f"{family} {style}",
            "fullName": f"{family} {style}",
            "psName": f"{family}-{style}".replace(" ", ""),
            "version": "Version 1.0",
            "typographicFamily": family,
            "typographicSubfamily": style,
        }
    )
    # The range bit and the code page of Latin, which Qt reads as the writing system.
    builder.setupOS2(sTypoAscender=900, sTypoDescender=-200, usWinAscent=900, usWinDescent=200, usWeightClass=weight, sFamilyClass=family_class,
                     fsSelection=0x20 if style == "Bold" else 0x40, ulUnicodeRange1=1, ulCodePageRange1=1)
    builder.setupPost()
    builder.setupHead(unitsPerEm=1000, macStyle=1 if style == "Bold" else 0, created=0, modified=0)
    builder.font.recalcTimestamp = False
    builder.save(path)


def main() -> None:
    here = pathlib.Path(__file__).resolve().parent
    for family, styles in FAMILIES.items():
        for style, weight in styles.items():
            write(family, style, weight, here / f"{family}-{style}.ttf".replace(" ", ""))
    write(SYMBOLIC, "Regular", 400, here / "PhosphorTestSymbols-Regular.ttf", family_class=12 << 8)
    write(NO_LETTERS, "Regular", 400, here / "PhosphorTestIcons-Regular.ttf", letters="0123456789")


if __name__ == "__main__":
    main()

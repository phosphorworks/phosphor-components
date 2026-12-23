<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

# Fonts of phosphor-design

This directory holds the two fonts of the design language, which `Phosphor.Design` has in its resources. Manrope is
the font of the interface. JetBrains Mono is the font of values, keys and code. The files are unchanged copies.

## Contents

| File | Version | Source | SHA-256 |
| --- | --- | --- | --- |
| `manrope/manrope-medium.ttf` | 4.505 | [googlefonts/manrope](https://github.com/googlefonts/manrope) at commit `468c0dbe38efa331b80bfe9448256abe27be44c3`, `fonts/ttf/` | `502ee33a6e140ad6ef10ef8b762a8e5cf01f33316f318800795725f4cfd539d9` |
| `manrope/manrope-semibold.ttf` | 4.505 | The same commit, `fonts/ttf/` | `f43edb46a08e1538413ea2383ef01ed93cdab191a2c57d2489d9590985858cf7` |
| `jetbrains-mono/JetBrainsMono-Medium.ttf` | 2.304 | [JetBrainsMono-2.304.zip](https://github.com/JetBrains/JetBrainsMono/releases/tag/v2.304), `fonts/ttf/` | `31c92d01a8a08528b718a43addf0ad3df0af2ca4b7b3290a452f70f358e14d3d` |
| `jetbrains-mono/JetBrainsMono-SemiBold.ttf` | 2.304 | The same archive, `fonts/ttf/` | `1b3bfa1ed5665a4ce3f9feb68d2d4e40e70bf8b4b7d9a3edd418f321b4e166a0` |

The SHA-256 of `JetBrainsMono-2.304.zip` is `6f6376c6ed2960ea8a963cd7387ec9d76e3f629125bc33d1fdcd7eb7012f7bbf`.
The Manrope project publishes no releases, so its source is a commit.

## Choice of the files

The type scale has the weights 500 and 600, so there is one static file for each. The variable fonts are smaller
(468 KB against 841 KB), but Qt 6.12.1 does not draw them reliably. When a program registers a variable font by its
path, Qt Quick draws each weight with the default instance. In Manrope that is ExtraLight.

## License

Both fonts have the SIL Open Font License 1.1. The `OFL.txt` beside each font has the copyright line of its project.
The two texts install as `LICENSE.Manrope` and `LICENSE.JetBrainsMono`. A font that you change must get another name.

<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

# phosphor-components

phosphor-components holds the LGPL QML that the Phosphor apps share, as four modules. `Phosphor.Design` has the
tokens and the components of the design language. `Phosphor.Style` is its Qt Quick Controls style.
`Phosphor.Components` has layout cards, zone previews, badges, popup frames and the shader parameter editor, for the
overlays, the settings and the editor of an app. `Phosphor.Settings` is the window of a settings application. The
[design-language](https://github.com/phosphorworks/design-language) repository is the storybook that shows them.
The modules use [phosphor-libs](https://github.com/phosphorworks/phosphor-libs).

## Libraries

Each library is in `libs/`.

| Library | What it is |
| --- | --- |
| `phosphor-design` | The `Phosphor.Design` QML module: the tokens, the motion types and the components of the design language, with its translation catalog |
| `phosphor-style` | The `Phosphor.Style` QML module: the Qt Quick Controls style that uses the tokens |
| `phosphor-components` | The `Phosphor.Components` QML module and its translation catalog |
| `phosphor-settings` | The `Phosphor.Settings` QML module: the window, the navigation and the shared pages of a settings application, with its translation catalog |

## Build

The build needs the packages that phosphor-libs needs, and also the Qt Linguist tools:

- CMake 3.24, or 3.25 for the presets below
- Qt 6.11 with its private headers
- extra-cmake-modules
- Wayland

The first configure downloads the phosphor-libs commit that `cmake/PhosphorComponentsDependencies.cmake` pins. It
also downloads the archives that this commit pins. The downloads go into `.cache/cpm`.

```sh
cmake --workflow --preset dev
```

This command configures into `build/`, builds phosphor-libs and the modules, and runs the tests. To build against a
local phosphor-libs checkout, add `-DCPM_phosphor-libs_SOURCE=/path/to/phosphor-libs` to the configure.

## Use from an app

An app adds phosphor-libs first, then this repository. It adds both with [CPM](https://github.com/cpm-cmake/CPM.cmake)
and pins each one to one commit by archive URL and SHA-256. The app's phosphor-libs pin is then the one in use, and
this tree downloads nothing of its own:

```cmake
CPMAddPackage(NAME phosphor-components
              URL "https://github.com/phosphorworks/phosphor-components/archive/<commit>.tar.gz"
              URL_HASH SHA256=<sha256>)
```

To build the app against a local checkout, configure the app with
`-DCPM_phosphor-components_SOURCE=/path/to/phosphor-components`.

The app embeds this tree's libraries as it embeds phosphor-libs': with `PHOSPHOR_EMBED_APP` set, the install holds only
what the app runs, in the app's own directories. See "Use from an app" in the [phosphor-libs
README](https://github.com/phosphorworks/phosphor-libs#use-from-an-app). Every install rule here goes through the
functions of phosphor-libs' `cmake/PhosphorSuite.cmake`. The catalogs of `phosphor-components`
and `phosphor-settings` install to `share/phosphor-works/translations` either way. An app that embeds `phosphor-design`
installs the catalogs of that library itself, when it loads them.

## Contributing

[CONTRIBUTING.md](CONTRIBUTING.md) tells how to propose a change, which licenses apply, and how to sign off your
commits. `CLAUDE.md` gives the layout and the rules of this repository. To set up the shared Git hooks, run
`lefthook install`.

## License

phosphor-components is licensed under LGPL-2.1-or-later. The license text is in `COPYING.LESSER`.
The library `phosphor-design` contains the fonts Manrope and JetBrains Mono under the SIL Open Font License 1.1.
[Their README](libs/phosphor-design/fonts/README.md) gives the version and the source of each file.

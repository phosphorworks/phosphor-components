<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

<!-- BEGIN shared: tools/sync writes this block from workspace/sync/claude-header.md. Change it there. -->
# phosphor-components

This file has two parts. The rules that every phosphor-works repository follows come first, from the conventions of
the workspace repository, imported below. The sections after them belong to this repository only: what it is, its
layout, how to build and test it, and its own rules, code, skills and agents, and links to the other repositories.
A section here does not repeat a convention. When a section and the conventions disagree, change one of them so
that they agree.

The Claude Code tooling comes from the plugins that `.claude/settings.json` enables and `workspace/tools/setup`
installs. The `phosphor-works` plugin has the command guard, the shared skills (`phosphor-works:build`, `debug`,
`code-audit`, `record-lesson`, `new-repo`), the shared reviewers, and the lesson index, which adds the lessons that
fit each prompt.

@../workspace/claude/conventions.md
<!-- END shared -->

## Overview

The QML that the Phosphor apps share, as four modules. There is no C++ library. `Phosphor.Design` has three C++ types
that QML registers, and one public header for the fonts. An app links a module as a static module, or uses the installed
plugin. The tree builds on phosphor-libs.

| Module | What it holds |
| --- | --- |
| `Phosphor.Design` | The tokens (`Theme`, `Metrics`, `Motion`, `Icons`), the motion types and the components of the design language |
| `Phosphor.Style` | A Qt Quick Controls style on `Phosphor.Design`. An app calls `QQuickStyle::setStyle("Phosphor.Style")` to use it |
| `Phosphor.Components` | The components that came from an app: layout cards and zone previews, badges, popup frames and the shader parameter editor. They use `Phosphor.Design` |
| `Phosphor.Settings` | The window, the navigation, the page host and the shared pages of a settings application |

The storybook of these modules is the design-language repository. It shows each component in each state. Downstream
apps and shell libraries use `Phosphor.Design` and `Phosphor.Style`.

## Layout

- Each module is one library in `libs/`: `phosphor-design`, `phosphor-style`, `phosphor-components` and
  `phosphor-settings`. The build adds the last one only when it has `PhosphorControl` of phosphor-libs. A library
  has its QML in `qml/Phosphor/<Module>/`, its tests in `tests/` and its own `README.md` with the type table and
  the host instructions. `phosphor-design`, `phosphor-components` and `phosphor-settings` also have
  their catalogs in `translations/`.
- `qml/Phosphor/Design/` and `qml/Phosphor/Style/` each hold a `qmldir` that a person writes. The storybook loads
  the two modules from those directories, so that a saved file shows without a build. The build does not read it.
- `cmake/PhosphorComponentsQmlModule.cmake` makes the targets of `phosphor-design` and `phosphor-style`.
  `cmake/PhosphorDesignFonts.cmake` compiles the fonts into a target. `cmake/PhosphorComponentsTesting.cmake` adds a
  test.
- The root CMakeLists.txt adds phosphor-libs, includes phosphor-libs' `PhosphorSuite.cmake` (for
  `PHOSPHOR_SUITE_DIRECTORY_NAME`), then the four libraries.
- `cmake/PhosphorComponentsDependencies.cmake` pins phosphor-libs. `nix/package.nix` repeats that pin.
- The Nix package builds the pinned phosphor-libs as a derivation of its own (`nix/phosphor-libs.nix`), links it
  with `-DPHOSPHOR_LIBS_INSTALLED=ON` and propagates it. The tree is then only unpacked, for its CMake modules. A
  target here that links a phosphor-libs target finds its package first (`find_package(... CONFIG)` when the target
  does not exist), or that build fails.

### Targets and modules

| Target | What it is |
| --- | --- |
| `PhosphorComponentsQml` (alias `PhosphorComponents::PhosphorComponentsQml`) | The STATIC module, URI `Phosphor.Components`, version 1.0 |
| `PhosphorComponentsQmlplugin` | Its generated static plugin. A host links it together with `PhosphorDesignQmlplugin` and calls `Q_IMPORT_QML_PLUGIN(Phosphor_ComponentsPlugin)` and `Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)` |
| `PhosphorComponentsQmlShared` and `PhosphorComponentsQmlSharedplugin` | The same module as a plugin that a program loads from an import directory, built when `PHOSPHOR_COMPONENTS_QML_INSTALL` is ON (the default). phosphor-libs' `phosphor_install_qml_module()` installs it to `${KDE_INSTALL_QMLDIR}/Phosphor/Components`, or into the import directory of an app that embeds the libraries and names the module |
| `PhosphorDesignQml` (alias `PhosphorDesign::PhosphorDesignQml`) and `PhosphorDesignQmlplugin` | The STATIC module `Phosphor.Design` and its plugin, installed and exported as `PhosphorDesignConfig.cmake`. A host calls `Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)` |
| `PhosphorStyleQml` (alias `PhosphorStyle::PhosphorStyleQml`) and `PhosphorStyleQmlplugin` | The STATIC module `Phosphor.Style` and its plugin (`Phosphor_StylePlugin`), installed and exported as `PhosphorStyleConfig.cmake`. It links `PhosphorDesignQml`. A host also links `PhosphorDesignQmlplugin` |
| `PhosphorDesignQmlShared`, `PhosphorStyleQmlShared` and their `plugin` targets | The two modules as plugins that install the same way, to `${KDE_INSTALL_QMLDIR}/Phosphor/Design` and `.../Style`, built when `PHOSPHOR_COMPONENTS_QML_INSTALL` is ON |
| `PhosphorSettingsQml` (alias `PhosphorSettings::PhosphorSettingsQml`), `PhosphorSettingsQmlplugin` and `PhosphorSettingsQmlShared` | The module `Phosphor.Settings`: the STATIC module, its plugin and the plugin that a program loads from an import directory |
| `phosphor_components_translations`, `phosphor_settings_translations`, `phosphor_design_translations` | The compiled catalogs, installed to `share/phosphor-works/translations`. Those of `phosphor-design` install only with the library, so an app that embeds it installs them itself |
| `phosphor-components-update-ts`, `phosphor-settings-update-ts`, `phosphor-design-update-ts` | Each runs `lupdate -no-obsolete` over the QML of its module into every `.ts` |

The only public header is `<PhosphorDesign/Fonts.h>` of `Phosphor.Design`. Its functions have the export macro
`PHOSPHORDESIGN_EXPORT`, which that header defines.
`Phosphor.Components` and `Phosphor.Style` have QML files only. `Phosphor.Design` also has `DesktopAppearance`,
`DesignFonts` and `ReturnKey` (`libs/phosphor-design/src/`, namespace `PhosphorDesign`), which QML registers, and
`DesktopAppearanceSource`. The headers of these four are private to the module and its tests.

## Build and test

```sh
../workspace/tools/run-slot cmake --workflow --preset dev     # configure into build/, build, test
../workspace/tools/run-slot ctest --test-dir build -R <name>  # one test
```

Run builds and test runs through `../workspace/tools/run-slot` for the slot lock and 15 GB memory cap.
`phosphor-works:build` has the rest: the job counts, the warning check and the offline archives. The first configure
downloads the pinned phosphor-libs into `.cache/cpm`. CI is the shared C++ CI of the workspace
repository (`cpp-ci.yml`): the `dev` preset on Arch and on Fedora 44, with `QT_QPA_PLATFORM=offscreen`, and the Nix flake.

- `test_components_load` loads every file of the module in a plain engine with the static plugin linked, and with
  `org.phosphor.animation` when phosphor-libs is in the tree. It reads the file list from CMake.
- `test_design_load` and `test_style_load` do the same for `Phosphor.Design` and `Phosphor.Style`. They also fail on
  a QML warning, for example a name that does not exist. A token that does not exist gives no warning where the
  property is a color, so these tests do not find it.
- These tests show that a type loads. They do not show its appearance. Render its stories in the design-language
  repository, in the two schemes, before you complete a change to `Phosphor.Design` or `Phosphor.Style`.
- The behavior tests of a type (`test_dialog_card`, `test_menu_item` and the others) load a small
  scene with `libs/phosphor-design/tests/QmlScene.h`. The helper fails on a QML warning and finds items in the
  visual tree and in open popups. Before a click, it waits until Qt Quick lays out the items (the polish). These
  tests do not show the appearance either.
- `test_text_weight` fails when a text in a QML file sets no weight, because such a text shows at 400. It also
  fails for bold and for each other weight of a font that is not 500 or 600, in a text or not. It cannot see the value
  of a property. It fails when a text sets no font family too, because such a text shows in the font of the system. The
  other repositories add the same check with `libs/phosphor-design/tests/TextWeightTest.cmake`.
- `test_hover` fails when a button, a field, a slider or another such control of `QtQuick.Templates` or
  `QtQuick.Controls.Basic` in a QML file does not use `hovered`, because the user then sees no change below the
  pointer. It does not find an item with only a `TapHandler` or a `MouseArea`. The other repositories add the same
  check with `libs/phosphor-design/tests/HoverTest.cmake`.
- `test_components_translations` checks that the catalogs resolve, the English plural forms included. It exists only
  when the Qt Linguist tools are found.
- `test_components_catalogs`, `test_settings_catalogs` and `test_design_catalogs` check every catalog of their library
  against its QML. They have one source, `cmake/PhosphorComponentsCatalogTest.cpp`, and need the Qt Linguist tools too.

## Rules

### Layers

- phosphor-libs is the only suite dependency. The files of `Phosphor.Components` import `Phosphor.Design` and
  `org.phosphor.animation` at run time, and `Phosphor.Design` links `PhosphorIpc` for `DesktopAppearance`.
  `Phosphor.Components` links `PhosphorDesign::PhosphorDesignQml` and also imports QtQuick.Controls, QtQuick.Layouts and
  QtQuick.Dialogs, which the host engine resolves.
- **The QML files of `Phosphor.Design` and `Phosphor.Style` use only Qt.** A file there imports `QtQuick`,
  `QtQuick.Templates`, `QtQuick.Shapes`, `QtQuick.Effects`, `QtQuick.Controls.impl` and these two modules. It does not
  import a phosphor library, Kirigami or a KDE Framework. Thus the storybook can load the two modules with only Qt.
- **`Phosphor.Design` has three C++ types that QML registers, `DesktopAppearance`, `DesignFonts` and `ReturnKey`.**
  `ReturnKey` lets Return press a button, for `HeldKeys`. `DesignFonts` gives `Metrics` the faces and weights of the
  fonts, and `PhosphorDesign/Fonts.h` is the one owner of that choice.
  `DesktopAppearance` reads the appearance of the desktop shell over phosphor-ipc. `DesktopAppearanceSource` holds the
  one connection of the process. It names no app: the socket is `IpcRouter::socketPathForApp("phosphor-appearance")`. A
  QML file never names one of these types in a declaration. `Theme`, `Metrics` and `HeldKeys` create them with
  `Qt.createComponent` and keep their own values when the type is not there, so the module still loads from its source
  files. `test_theme_source` checks this. Add another C++ type only for what QML cannot do.
- **`Phosphor.Design` does not import `QtQuick.Controls`.** Controls loads the style, and the style imports
  `Phosphor.Design`. Thus that import is a loop. For a button in a component, use `QtQuick.Templates`.
- Nothing here links or imports phosphor-shell-libs, phosphor-engine-libs or an app. A component takes plain values
  and reports user actions as signals. It reads no app state. A host injects settings, as `ZoneColorDefaults`
  takes a host object through `settingsSource`.
- Nothing here names an app: not in code, tests, CMake, documents or comments. An app supplies what is its own,
  as it registers its logo with `Icons.register()`. `tools/check-app-names.py` (from `workspace/tools/sync`) fails
  the CI on an app name. The release history of `CHANGELOG.md` is the only exception.

### Design language and tokens

Token rules, design language principles, QML conventions and the file map for `Phosphor.Design` and
`Phosphor.Style` live in `.claude/rules/design-language.md`.

### License

Every file, tests included, is `LGPL-2.1-or-later`, except the bundled fonts, which are `OFL-1.1`. The components came
from an app under the GPL. Code that moves in from an app is a relicense (see the conventions).

## Code

### QML

- List every QML file in `_phosphor_components_qml` and shared JavaScript helper libraries in `_phosphor_components_js`.
  The STATIC module, the installed plugin, lupdate and `test_components_load` read those lists. Each file gets
  `QT_RESOURCE_ALIAS` set to its basename so the resource path matches the URI.
- A singleton (`ZoneColorDefaults`) also needs `QT_QML_SINGLETON_TYPE TRUE` on its file.
- Strings use `qsTr()`, so the file name is the context. Do not use `i18n()` here. After a string change, run
  `cmake --build build --target phosphor-components-update-ts` and commit the `.ts` files. `-no-obsolete` drops a
  string that left the QML from every catalog.
- The English catalog is compiled too, for the plural forms of strings that take a count.
- In `Phosphor.Components`, colors, spacing, typography, icons and motion come from `Phosphor.Design`.
- For `Phosphor.Design` and `Phosphor.Style` QML rules (`qmldir` lists, `_` private APIs, `Accessible.name`,
  `FocusRing` and the `icon` property rule), see `.claude/rules/design-language.md`.

## Other repositories

### How apps consume it

- An app pins one commit in its `cmake/<Project>Dependencies.cmake` and repeats it in its Nix recipe. The app adds
  this tree with CPM after phosphor-libs. A program of the app links the static module. A program that loads plugins
  links no QML module: it loads the shared module from the app's import directory, where
  `phosphor_install_embedded(FOR <program> QML_MODULES Phosphor.Components Phosphor.Design)` installs it.
- Build an app against a local checkout with `-DCPM_phosphor-components_SOURCE=<dir>`, or use the workspace
  superbuild (the preset of the app in `../workspace`), which sets that for every library.
- After a change merges here, move the app's pin: VERSION, URL, FILE and SHA256 together, in both files.
- A host loads the `phosphor-components` catalog itself with a `QTranslator`. The library's `README.md` has the
  snippet.
- The `design-language` repository is the storybook for `Phosphor.Design` and `Phosphor.Style`. See
  `.claude/rules/design-language.md` for storybook pins, branding palette sync and spring choices.

### As a subproject

- The root CMakeLists.txt sets `PHOSPHOR_COMPONENTS_TOP_LEVEL`. Only the top level sets the C++ standard, ccache,
  ECM and the KDE settings, `QT_NO_CAST_FROM_ASCII`, `BUILD_TESTING` and the feature summary. As a subproject the
  app's values are in force. `PHOSPHOR_COMPONENTS_QML_INSTALL` is a cache option in the app's tree too.
- `phosphor_components_add_phosphor_libs()` uses the app's phosphor-libs when `PhosphorIpc` already exists, and
  fetches nothing.
- The tests include `PhosphorTestIsolation.cmake` from `PHOSPHOR_LIBS_CMAKE_DIR` with an `EXISTS` guard, and apply
  it per target in `phosphorcomponents_add_test()`. Without phosphor-libs in the tree, a stand-in keeps the
  `QT_QPA_PLATFORM=offscreen` environment and drops the isolation.
- This tree defines no `ENABLE_PCH` or unity option and does not call `phosphor_share_test_pch()`. Its tests are two
  small executables. An app's `phosphor_share_test_pch()` call walks every directory below it, so it attaches
  the app's shared test PCH to them too.

## Where things are

| Area | Files |
| --- | --- |
| Design tokens, components and style | See `.claude/rules/design-language.md` for `libs/phosphor-design/` and `libs/phosphor-style/` |
| Layout cards | `LayoutCard.qml`, `ZonePreview.qml`, `ZoneColorDefaults.qml` |
| Display and algorithm previews | `DisplayMap.qml`, `AlgorithmPreview.qml`, `AlgorithmPreviewCard.qml` |
| Curves and springs | `CurveThumbnail.qml`, `CurveEditorPanel.qml`, `CurveMath.js` |
| Profile diffs | `ProfileDiffView.qml` |
| Badges | `CategoryBadge.qml`, `CapabilityBadgeRow.qml`, `AspectRatioBadge.qml` |
| Popup frame | `PopupFrame.qml` |
| Shader parameter editor | `ParameterEditor.qml`, `ParameterSection.qml`, `ParameterRow.qml`, `ShaderParamsEditor.qml` |
| Shader preview states | `PackPreview.qml`, `ShaderErrorBanner.qml`, `ShaderPreviewPlaceholder.qml`, `DecorationPreviewCard.qml` |
| Small pieces | `StripEmptyState.qml`, `CategoryMenuButton.qml`, `AxisChevron.qml` |
| Module, catalogs, install | `libs/phosphor-components/CMakeLists.txt` |
| Tests | `libs/<library>/tests/`, and `cmake/PhosphorComponentsTesting.cmake` |
| phosphor-libs pin | `cmake/PhosphorComponentsDependencies.cmake`, `nix/package.nix` |

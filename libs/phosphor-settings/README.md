<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

# phosphor-settings

The `Phosphor.Settings` QML module provides the Kirigami-free settings application shell built on `Phosphor.Design`,
`Phosphor.Style` and the C++ foreign types of `PhosphorControl` (`org.phosphor.control`).

## Responsibility

The module holds the window chrome, navigation, page hosting, extension slots, module placeholder pages and shared
settings pages for settings applications in the suite.

- **No Kirigami dependency.** Every component uses Qt Quick, QtQuick.Templates, `Phosphor.Style` and
  `Phosphor.Design`. It imports `org.phosphor.control` only for its C++ foreign types.
- **Preserves host contracts.** Extension frames keep the `module-extension:<id>`, `module-extension-caption`,
  `module-extension-section` and `module-extension-error` object names. `PageHost` keeps lazy-build caching,
  `passesContext` injection and `revealAnchor()` dispatch.
- **Translated by its own catalog.** Strings use `qsTr()` and live in `translations/phosphor-settings_<lang>.ts`.
  After a change of a text, build the target `phosphor-settings-update-ts`. `test_settings_catalogs` fails when a
  catalog misses an entry.

## Key types

| Type | Purpose |
|------|---------|
| `SettingsAppWindow` | Top-level `ApplicationWindow` wiring `ApplicationController` to sidebar, breadcrumbs, notices, `PageHost`, `UnsavedChangesFooter`, `Toast` and `DiscardChangesDialog` |
| `SettingsSidebar` | Scrollable sidebar wrapping `Phosphor.Design.NavList` over `SidebarRows.navModel()`, with search, compact rail and header/footer slots |
| `SettingsBreadcrumbs` | Clickable ancestor trail and current page title with optional Back/Forward buttons and trailing slot. During a task of the page, the trail is the page and the task |
| `PageHost` | Lazy-build page cache with `passesContext` injection, `revealAnchor()`, `top`/`bottom` extension slots, loading spinner and empty states. A page with `task` and `endTask(takesFocus)` shows a task in place of its settings, such as a form for a new entry |
| `UnsavedChangesFooter` | `Theme.card` footer bar with `FlowSpring` height reveal, optional context message, and Discard/Apply actions |
| `DiscardChangesDialog` | Modal confirmation popup hosting `DialogCard` over `Theme.shade`, supporting 2-button and 3-button flows |
| `ModulePage` | Placeholder page for loading, crashed/stopped, failed or version-mismatched control modules |
| `AboutPage` | Standard About page with app header, `Modules` section from `ModuleHost.moduleSummaries`, external links, and system details. The app shows its own credits at `creditsRequested` |
| `ExtensionSlot`, `ExtensionFrame` | Module-contributed section slot and framed section with fault caption, error fallback and search anchor registration |
| `TabExtensionSlot` | Merged built-in and extension tab bar using `TabExtensionModel`, keyboard navigation and `activateTabForItem()` |
| `ColumnExtensionSlot` | Feeds `ExtensionSlotModel` entries into `SettingColumnsRow` with per-column failure fallback |
| `SettingsFlickable` | Kirigami-free `Flickable` implementing search anchor registration, deep-link reveal and model-swap scroll preservation |
| `CurveDialog` | Dialog that changes an easing curve or a spring, with a graph and presets |
| `Curves` | Singleton that reads and names the curves of PhosphorAnimation |
| `OwnValueList` | List of values that also takes a value of the user in a field below it |
| `ChipList` | Set of short words with a remove button at each and a field for a new word |
| `PairList` | Rows of names with a value, and a row that adds a pair |
| `ShortcutTablePage` | Wrapper connecting `ShortcutTableModel` to `Phosphor.Design.ShortcutTable` |
| `ConfigFilesSection` | Wrapper connecting `configFiles` to `Phosphor.Design.ConfigFilesList` with validated local file opening |

## Use

An app that links static QML modules links `PhosphorSettings::PhosphorSettingsQml` and imports its plugin together with
`Phosphor.Design`, `Phosphor.Style` and `org.phosphor.control`:

```cmake
target_link_libraries(myapp PRIVATE
    PhosphorSettings::PhosphorSettingsQml
    PhosphorSettingsQmlplugin
    PhosphorDesignQmlplugin
    PhosphorStyleQmlplugin
    PhosphorControlQmlplugin
)
```

```cpp
Q_IMPORT_QML_PLUGIN(Phosphor_SettingsPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
Q_IMPORT_QML_PLUGIN(Phosphor_StylePlugin)
Q_IMPORT_QML_PLUGIN(org_phosphor_controlPlugin)
```

A program that loads plugins loads the shared module from its QML import directory:

```cmake
phosphor_install_embedded(FOR myapp QML_MODULES Phosphor.Settings Phosphor.Design Phosphor.Style org.phosphor.control)
```

## Dependencies

- `QtCore`, `QtQml`, `QtQuick`, `QtQuickControls2`, `PhosphorDesign::PhosphorDesignQml`,
  `PhosphorStyle::PhosphorStyleQml`, `PhosphorControl::PhosphorControlQml` and optional Qt Linguist tools
- At run time: `Phosphor.Design`, `Phosphor.Style`, QtQuick.Layouts, QtQuick.Templates and
  `org.phosphor.control` (C++ foreign types)

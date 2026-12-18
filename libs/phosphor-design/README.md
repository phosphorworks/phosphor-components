<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

# phosphor-design

The `Phosphor.Design` QML module holds the design language of the Phosphor suite. It has the tokens, the motion
types and the components that Qt Quick Controls does not have. It uses only Qt. The storybook in the
[design-language](https://github.com/phosphorworks/design-language) repository shows each type in each state.

## Responsibility

The module gives one appearance and one motion to each Phosphor app.

- **Tokens, not values.** A component reads `Theme`, `Metrics` and `Motion`. It contains no color, radius, font
  size, gap or duration. A palette or a preset changes the tokens, and each component follows.
- **Springs move, fades color.** A position, a size or a shape moves on `SnapSpring`, `FlowSpring` or
  `TrailSpring`. A color uses `Tint`, and an opacity uses `Fade`.
- **Data in, signals out.** A component takes plain values and reports the actions of the user as signals. It
  reads no application state.
- **Only Qt.** The files import no phosphor library and no KDE Framework, so a tool can load them from the source
  tree with only Qt.

## Key types

| Type | Purpose |
|------|---------|
| `Theme` | A singleton with the colors: the dark, light and system schemes, the roles, the state colors, the accent and the material of the shell |
| `Metrics` | A singleton with space, size, shape and type: the space ramp, the radii, the heights and the type scale |
| `Motion` | A singleton with the values of the springs and the fades |
| `SnapSpring`, `FlowSpring`, `TrailSpring`, `Fade`, `Tint` | The motion types. A component puts one in a `Behavior` |
| `Icons`, `Icon` | The set of symbolic icons as path data, and the item that draws one |
| `FocusRing`, `StretchIndicator` | The keyboard focus ring, and the selection indicator of each list, tab bar and segmented control |
| `ShellBody`, `Surface`, `PanelPage`, `PanelHeader` | The bar and its open panel as one shape, a shell surface that does not touch the bar, and the pages of a panel |
| `BarChip`, `WorkspaceStrip`, `Tile`, `BigSlider`, `NotificationCard` | The controls of the bar and of the shell panels |
| `AppButton`, `AppStrip`, `Dock` | The apps that the user pinned and the apps that run: one app, the row of apps for the bar, and the dock |
| `Palette`, `FindBar`, `StatusMark` | The list of commands of an app, the bar that finds text and the mark for the state of a task. The list has groups while its field is empty |
| `TabStrip`, `WindowTab`, `WindowRow` | The tabs of a window, one tab, and the row below the title bar. The row holds one or two strips and the controls of the app. The user can drag a tab to another strip |
| `DialogCard`, `PushButton` | A question as an item in a pane, with the accent on the safe answer. `PushButton` is the button of the card and of the `Button` of `Phosphor.Style` |
| `TaskRow`, `PathList` | One task or transfer, as a queue row or a card. A list of paths that the user reads before an answer |
| `PathBar`, `InputField`, `ListPopup` | The path of a folder as buttons or as text. `InputField` is the field with an error and completions, and the `TextField` of `Phosphor.Style` is this field. `ListPopup` is the list below them |
| `FilePicker` | A model-driven file picker with open, save and folder modes, places, breadcrumbs, filters, search and a 4-column thumbnail grid |
| `ReleaseNotes` | The changes of each release of an app, with a search and a filter for the kind of change. Each app shows its release notes with it |
| `Osd`, `LayoutCard`, `ZoneFrame`, `WindowThumb` | The surfaces of window placement: the on-screen display, one layout in a list, a zone on the screen and a window that the user selects |
| `NavList`, `ListRow`, `SettingGroup`, `SettingRow`, `Segmented`, `SwatchPicker` | The sidebar list with its headings and lists below a parent, a list row, the settings rows and the small choice controls |
| `SettingSection`, `ExpandRow`, `ReorderList`, `SearchField`, `ShortcutField`, `ColorButton`, `ColorPicker` | A named part of a settings page, a row that opens and a list that the user orders. Three fields, and the picker that the color button opens |
| `InlineMessage`, `EmptyState`, `DropZone`, `Stepper` | A message about the state of a page, a list with no items, an area that takes files and the steps of a task |
| `CurveEditor` | The curve of an animation as a graph, with two handles for a bezier curve |
| `ParamRow`, `TriggerList`, `PickerStrip`, `SplitHandle`, `ResizeHandles` | A parameter with a lock, the triggers of an action and a row of pictures to select from. The handle of a divider, and the handles that change the size of an item |
| `Chip`, `Toast`, `PreviewFrame`, `SummaryTree` | A word on an item, a short message, the frame of a preview and a tree that the user reads |
| `ScreenMap` | The monitors in their real positions, and the user selects one |
| `IconButton`, `Badge`, `Avatar`, `Keycap`, `Meter`, `Sparkline`, `Spinner`, `Bars`, `Visualizer` | Small parts that show an action, a state or a value |
| `Artwork`, `MonthGrid`, `LayoutPreview`, `WindowFrame` | A picture with round corners, one month, the windows of one workspace, and the window of a Phosphor app |

## Use

An app that builds this tree with its own tree links the static module and imports its plugin:

```cmake
target_link_libraries(myapp PRIVATE PhosphorDesign::PhosphorDesignQml PhosphorDesignQmlplugin)
```

```cpp
Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)
```

An installed build puts the module into the QML directory of Qt. In both cases, QML imports the module with
`import Phosphor.Design`.

A tool can also load the files from this source tree, as the storybook does. Add
`libs/phosphor-design/qml` to the import path of the engine. The `qmldir` in `qml/Phosphor/Design/` lists the types
for this use. When you add a file, add it to that `qmldir` and to `_phosphor_design_qml` in `CMakeLists.txt`. The
configure fails when the two lists differ.

Eight strings go through `qsTr()`. The module has no catalog yet, so they show in English.

## Dependencies

- `QtCore`, `QtQml`, `QtQuick`
- At run time: QtQuick.Templates, QtQuick.Shapes and QtQuick.Effects

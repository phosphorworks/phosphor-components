<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

# phosphor-design

The `Phosphor.Design` QML module holds the design language of the Phosphor suite. It has the tokens, the motion
types and the components that Qt Quick Controls does not have. Its QML files use only Qt. The storybook in the
[design-language](https://github.com/phosphorworks/design-language) repository shows each type in each state.

## Responsibility

The module gives one appearance and one motion to each Phosphor app.

- **Tokens, not values.** A component reads `Theme`, `Metrics` and `Motion`. It contains no color, radius, font
  size, gap or duration. A palette or a preset changes the tokens, and each component follows.
- **Springs move, fades color.** A position, a size or a shape moves on `SnapSpring`, `FlowSpring` or
  `TrailSpring`. A color uses `Tint`, and an opacity uses `Fade`.
- **Data in, signals out.** A component takes plain values and reports the actions of the user as signals. It
  reads no application state.
- **Only Qt in the QML files.** The files import no phosphor library and no KDE Framework, so a tool can load them
  from the source tree with only Qt. The module has three C++ types that QML registers. `DesktopAppearance` links
  phosphor-ipc, `DesignFonts` has the fonts, and `ReturnKey` lets Return press a button. `Theme`, `Metrics` and
  `HeldKeys` load them only when they are there.

## Key types

| Type | Purpose |
|------|---------|
| `Theme` | A singleton with the colors: the dark, light and system schemes, the roles, the state colors, the accent and the material of the shell. It follows the desktop shell when `followDesktop` is true |
| `DesktopAppearance` | The reader of the appearance that the desktop shell publishes. `Theme` owns one. An app does not use it directly |
| `Metrics` | A singleton with space, size, shape and type: the space ramp, the radii, the heights, the type scale and the fonts |
| `ReturnKey` | The part of `HeldKeys` that gives Return to a button. An app does not use it directly |
| `DesignFonts` | The faces and the weights of the fonts. `Metrics` owns one. An app does not use it directly |
| `Motion` | A singleton with the values of the springs and the fades |
| `SnapSpring`, `FlowSpring`, `TrailSpring`, `Fade`, `Tint` | The motion types. A component puts one in a `Behavior` |
| `Icons`, `Icon` | The set of symbolic icons as path data, and the item that draws one |
| `FocusRing`, `StretchIndicator` | The keyboard focus ring, and the selection indicator of each list, tab bar and segmented control |
| `ShellBody`, `Surface`, `PanelPage`, `PanelHeader` | The bar and its open panel as one shape, a shell surface that does not touch the bar, and the pages of a panel |
| `BarChip`, `WorkspaceStrip`, `Tile`, `BigSlider`, `NotificationCard` | The controls of the bar and of the shell panels |
| `AppButton`, `AppStrip`, `Dock` | The apps that the user pinned and the apps that run: one app, the row of apps for the bar, and the dock |
| `Palette`, `FindBar`, `StatusMark` | The list of commands of an app, the bar that finds text and the mark for the state of a task. The list supports groups, query or range match highlights, a description of the current item and optional footer key hints |
| `TabStrip`, `WindowTab`, `WindowRow` | The tabs of a window, one tab, and the row below the title bar. The row holds one or two strips and the controls of the app. The user can drag a tab to another strip |
| `DialogCard`, `FileConflict`, `PushButton`, `AnswerButton`, `HeldKeys`, `Scrim`, `ContextMenu` | A question as an item in a pane, with the accent on the safe answer. `FileConflict` shows the files of a question about a name that is not free. `PushButton` is the button of the card and of the `Button` of `Phosphor.Style`. `AnswerButton` is a `PushButton` that gives `taken`. `HeldKeys` is the rule for the keys of a button: Return and Enter press it as Space does, and a held key is one click. `Scrim` is a translucent overlay backdrop that blocks input and dismisses on click or Escape. `ContextMenu` is an in-scene context menu with edge flipping, scrolling and single-level submenus. A host can show the menu and its submenu each in a popup window |
| `TaskRow`, `PathList` | One task or transfer, as a queue row or a card. A list of paths that the user reads before an answer |
| `TextMenu`, `FieldMenu`, `TextMenus` | The menu of a text field, and the part that opens it with the right button or the menu key. `TextMenus` closes the open menu when the panel of its field starts to close |
| `MenuPanel`, `MenuEntry`, `MenuDivider` | The panel, the entry and the line of a menu in a popup. `TextMenu` and the `Menu` of `Phosphor.Style` consist of them, and `ContextMenu` has the same look |
| `PathBar`, `InputField`, `ListPopup` | The path of a folder as buttons or as text. `InputField` is the field with an error and completions, and the `TextField` of `Phosphor.Style` is this field. `ListPopup` is the list below them |
| `FilePicker` | A model-driven file picker with open, save and folder modes, places, breadcrumbs, filters, search and a 4-column thumbnail grid |
| `ReleaseNotes` | The changes of each release of an app, with a search and a filter for the kind of change. Each app shows its release notes with it |
| `Osd`, `LayoutCard`, `ZoneFrame`, `WindowThumb` | The surfaces of window placement: the on-screen display, one layout in a list, a zone on the screen and a window that the user selects |
| `NavList`, `ListRow`, `SettingGroup`, `SettingRow`, `Segmented`, `SwatchPicker` | The sidebar list with its headings and lists below a parent, a list row, the settings rows and the small choice controls |
| `SettingSection`, `SettingColumnsRow`, `ExpandRow`, `ReorderList`, `SearchField`, `ShortcutField`, `ShortcutTable`, `ConfigFilesList`, `ColorButton`, `ColorPicker` | A named part of a settings page, a multi-mode setting row, a row that opens, a list that the user orders, a shortcut table and a configuration files list. Three fields, and the picker that the color button opens |
| `StableRepeater` | A `Repeater` for an array of objects that keeps its items, and so the focus, while only the values of the objects change |
| `InlineMessage`, `EmptyState`, `DropZone`, `Stepper` | A message about the state of a page, a list with no items, an area that takes files and the steps of a task |
| `CurveEditor` | The curve of an animation as a graph, with two handles for a bezier curve |
| `AreaEditor` | The part of a surface that the user selects, such as the part of a graphics tablet, as an area with four corners |
| `ParamRow`, `TriggerList`, `PickerStrip`, `SplitHandle`, `ResizeHandles` | A parameter with a lock, the triggers of an action and a row of pictures to select from. The handle of a divider, and the handles that change the size of an item |
| `Chip`, `Toast`, `PreviewFrame`, `SummaryTree` | A word on an item, a short message, the frame of a preview and a tree that the user reads |
| `ScreenMap`, `ScreenBar` | The monitors in their real positions, and a selector bar for per-screen settings |
| `IconButton`, `ResetButton`, `ControlIcon`, `Badge`, `Avatar`, `Keycap`, `Meter`, `Sparkline`, `Spinner`, `Bars`, `Visualizer` | Small parts that show an action, a state or a value |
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

Strings use `qsTr()` and live in `translations/phosphor-design_<lang>.ts`. An application gets them when it loads the
catalog `phosphor-design`. Without the catalog they show in English, and a text with a count has no plural form. The
catalogs install with the library.

An application that embeds the library and loads the catalog makes its program depend on the target
`phosphor_design_translations`. It also installs the files of the global CMake property `PHOSPHOR_DESIGN_QM_FILES`. Both
exist only when CMake finds the Qt Linguist tools.

After a change of a text, build the target `phosphor-design-update-ts`. `test_design_catalogs` fails when a catalog
misses an entry.

## Fonts

The library has the two fonts of the design in its resources: Manrope for the interface, and JetBrains Mono for
values, keys and code. It registers them for the process only, so nothing goes into the font directories of the
system. [`fonts/README.md`](fonts/README.md) gives their versions and sources.

An app gives the fonts that its user selected to `Metrics`. Each text of the engine follows at once:

```qml
Binding {
    target: Metrics
    property: "uiFont"
    value: settings.interfaceFont
}
```

- An empty value, or a family that is not installed, gives the font of the design.
- A text uses `Metrics.fontUi` with `Metrics.weightStrong`, or `Metrics.fontMono` with `Metrics.weightStrongMono`.
  The strong weight is 600. A font that has no 600 gives its next heavier weight.
- C++ code that draws text without QML uses the same choice: `PhosphorDesign::uiFontFamily()`, `monoFontFamily()`
  and `strongFontWeight()` in `<PhosphorDesign/Fonts.h>`.
- The license of the fonts is the SIL Open Font License 1.1, which each package that has the fonts must ship. The
  install rules of the library do this, also for an app that builds this source tree and sets `PHOSPHOR_EMBED_APP`.
  An app that links an installed copy takes the two files from `share/licenses/phosphor-libs` of that installation.
- A program that loads the QML files from the source tree calls `phosphor_design_add_fonts(<target> SOURCES)` from
  `cmake/PhosphorDesignFonts.cmake` and registers `DesignFonts`. Without that, `Metrics` uses the font of the
  application.

## Text size

An app gives the text size that its user selected to `Metrics.textScale`: 1 is the size of the design.

```qml
Binding {
    target: Metrics
    property: "textScale"
    value: settings.textScalePercent / 100
}
```

- Each text size (`textCaption` to `textDisplay`) and each line height follows it at once, and so does each text that
  uses one. A text that gets its size from its item, such as the letter of an `Avatar`, does not follow it.
- The heights of the controls do not change. They have room for a scale from 0.9 to 1.15. With a larger scale, a
  control can cut its text.
- The value must be more than 0. `Theme.desktopTextScale` is in percent, and it is 0 when no shell tells a text size.
  An app that follows the shell then uses 1, or the value of its own source.
- `Phosphor.Components` measures some of its parts in lines of text, for example the columns of `ParameterRow` and the
  size of `CurveThumbnail`. These parts grow with the text.
- An app that uses this input does not multiply a text size of `Metrics` by the scale a second time.
- `DialogCard.textScale` replaces the scale for one card.

## Follow the desktop

A desktop shell can publish its appearance: the mode, the role map of its palette and its focus choice. `Theme`
follows it, so each app of the suite has the colors of the shell with no code of its own.

| Property of `Theme` | What |
|------|---------|
| `followDesktop` | Follow the appearance of the desktop shell. The default is `true`. An app with colors of its own sets it to `false` |
| `desktopActive` | Read-only. True while the colors come from the desktop shell |
| `desktopAnswered` | Read-only. True when the shell answered on the open connection of the process, also when it publishes no appearance. While it is false, the colors can be the last ones of an earlier connection |
| `desktopFont`, `desktopTextScale`, `desktopDensity`, `desktopCornerRadius`, `desktopAnimations` | Read-only. The rest of the look of the shell. An app gives the values that it follows to `Metrics` and `Motion` |

The order is:

1. A `Theme.palette` of the app that is not empty.
2. The roles, the mode and the focus choice of the desktop, when `followDesktop` is true and a shell publishes them.
3. `Theme.scheme`, `Theme.accentName` and `Theme.focusStop` of the app.

`Theme.material` and `Theme.backdropLuminance` stay the app's own. A shell that gives `Theme.palette` its own roles
does not follow itself.

`DesktopAppearance` reads the phosphor-ipc target `appearance` on the socket
`IpcRouter::socketPathForApp("phosphor-appearance")`: `$PHOSPHOR_APPEARANCE_SOCKET`, else
`$XDG_RUNTIME_DIR/phosphor-appearance.sock`. It subscribes to the event `changed` and then calls `get()`.

- A process has one connection, in a thread of its own, for all its QML engines. The thread that draws never waits
  for the shell.
- The connection opens one turn of the event loop after the first `Theme` follows. Thus a host that turns the follow
  off while it loads opens none.
- A host that creates its scene with an asynchronous incubator sets `followDesktop` on the `Theme` singleton of its
  engine before the incubation starts.
- A `Theme` that starts while the process has the connection takes the colors that the process holds at once. Thus a
  second window never shows the app's own colors first.
- After the last `Theme` stops, the connection and the colors stay for 2 seconds. A host that turns the follow off
  and on again in that time has the colors at once. Then the connection closes.
- After that, the process keeps the last colors of the socket. A `Theme` that follows again shows them in its first
  frame, until the shell answers on a new connection. They go when the socket file is gone.
- While the socket is absent, the reader watches the directory of the socket. It runs no timer while it is connected
  or while there is no socket.
- A socket that gives no connection gets 4 quick attempts and then one every 30 seconds. This is the case for a shell
  at its connection limit, and for the file that a killed shell left.

```json
{"version": 1, "mode": "dark", "roles": {"primary": "#ff8ab4f8", "background": "#ff101418"}, "focusStop": -1,
 "uiFont": "Manrope", "textScale": 100, "cornerRadius": 18, "density": "comfortable", "animations": true}
```

- `mode` is `dark` or `light`.
- `roles` has the names that `Theme.palette` takes. Each value is a color as `#aarrggbb`: 9 characters, sRGB,
  alpha first. A role in another form is ignored.
- The reader takes the first 256 roles in the order of their names, and ignores the others. A line longer than
  1 MiB ends the connection. The last colors then stay, and the reader tries again at the pace of a socket that
  gives no connection.
- `focusStop` is 0 to 3 for a stop of the spectrum, and -1 to follow the theme.
- `uiFont` is the family that the shell shows, also when its user selected none.
- `textScale` is the size of text in percent, a whole number from 50 to 300.
- `cornerRadius` is the radius of the bar in logical pixels, a whole number from 0 to 64, as `Metrics.corners`.
- `density` is `comfortable` or `compact`.
- `animations` is `false` when the user turned the animations of the shell off.
- The last five fields are optional. A field that is missing or not valid counts as not told.
- For a field that is not told, `Theme` gives an empty string, 0 for the text scale, -1 for the radius and `true` for
  the animations. It gives the same values while the app does not follow the shell, or has a `Theme.palette`.
- An empty object means that the shell publishes nothing (it shuts down), and the app uses its own colors.
- The reader ignores a field or a role that it does not know. It uses its own colors when `version` is not 1.
- When the connection ends with no empty object (the shell crashed), the last colors stay. The reader connects
  again when the shell is back.

With the files loaded from the source tree, the type is not there, and `Theme` keeps its own colors.

A process that publishes the desktop appearance itself must never read its own socket. It sets the application
property `phosphorFollowDesktop` to `false` before it loads QML. No `Theme` of the process then opens a connection.

```cpp
app.setProperty("phosphorFollowDesktop", false);
```

## Dependencies

- `QtCore`, `QtQml`, `QtQuick`
- phosphor-ipc of phosphor-libs, and with it `QtNetwork`, for `DesktopAppearance`
- At run time: QtQuick.Templates, QtQuick.Shapes and QtQuick.Effects

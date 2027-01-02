<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

# Changelog

This file records each release of phosphor-components, the shared QML components.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). The versions follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html), as the phosphor-works conventions say.

## [Unreleased]

### Added

- `SettingsFlickable.coveredTop` is the height of an item that stays in view at the upper edge of the page, for example
  a preview. A control that gets the focus from a key and the setting of an address then go below that item, and not
  behind it. The default 0 changes nothing. (phosphorworks/workspace#493)
- `phosphor-design` has catalogs for English, German, Dutch, Polish, Brazilian Portuguese, Russian and Swedish, and a
  Georgian one with the texts that the suite already translates. An application gets them when it loads the catalog
  `phosphor-design`. The English catalog gives the plural forms, such as "1 file". (phosphorworks/workspace#422)
- `phosphor-settings` has catalogs for German, Dutch, Polish, Brazilian Portuguese, Russian and Swedish. The Georgian
  catalog has the texts that the suite already translates. An application gets them when it loads the catalog
  `phosphor-settings`. (phosphorworks/workspace#422)
- A page of `SettingsAppWindow` can show a task in place of its settings, such as a form for a new entry. The page gives
  the title in `task` and shows its settings again in `endTask(takesFocus)`. The title bar shows the page as a link
  before the task. Back, the link and the page in the sidebar end the task, and so does each way to another page.
- `AreaEditor` shows a part of a surface as an area that the user moves and resizes, for example the part of a graphics
  tablet that covers the screen. It works with the pointer, the keyboard and a screen reader. A value outside the
  surface stays as it is until the user changes the area. (phosphorworks/workspace#408)
- `Slider.formatIsNumber` of `Phosphor.Style` tells that the text of `format` is only a number. Then `suffix` shows after
  it in the quiet color of a unit, as it does after each other number. It can also be a function of the value, for a
  slider that has a word such as "Never" for some values. The track keeps its place when the word shows.
- `AnswerButton` is a `PushButton` that gives an answer or starts something. Return and Enter take it too, and it gives
  `taken`. `DialogCard` and `FilePicker` use it.
- `HeldKeys` is the rule for the keys of a button. Return and Enter press it as Space does, and one press is one click,
  also while the user holds the key. A button of an app that has `QtQuick.Templates` below it gets the rule with
  `Keys.forwardTo: HeldKeys`.
- `Phosphor.Design` adds `ScreenBar`, `SettingColumnsRow`, `ShortcutTable`, `ConfigFilesList` and
  `SettingSection.planned` for settings pages. `ScreenBar` selects one screen or all screens, and `SettingColumnsRow`
  shows controls across modes. `ShortcutTable` filters and edits grouped shortcuts, `ConfigFilesList` lists
  configuration files with error banners, and `SettingSection.planned` marks a planned section.
- The `phosphor-settings` library provides the Kirigami-free `Phosphor.Settings` QML module (`PhosphorSettingsQml` and
  `PhosphorSettingsQmlShared`) built on `Phosphor.Design`, `Phosphor.Style` and the C++ foreign types of
  `PhosphorControl`. It adds `SettingsAppWindow`, `SettingsSidebar`, `SettingsBreadcrumbs`, `PageHost`,
  `UnsavedChangesFooter`, `DiscardChangesDialog`, `ModulePage`, `AboutPage`, `ExtensionSlot`, `ExtensionFrame`,
  `TabExtensionSlot`, `ColumnExtensionSlot`, `SettingsFlickable`, `ShortcutTablePage` and `ConfigFilesSection`.
- `Phosphor.Settings` adds `OwnValueList`, `ChipList` and `PairList` for settings pages. `OwnValueList` is a list that
  also takes a value of the user, `ChipList` is a set of short words, and `PairList` has names with a value. The static
  module needs `PhosphorStyleQmlplugin` now. (phosphorworks/workspace#28)
- `AboutPage` of `Phosphor.Settings` has the rows Community and Credits. `communityUrl` is the address of the first one.
  `showCredits` shows the second one, and the app shows its text at `creditsRequested`. (phosphorworks/workspace#57)
- The card of a section whose module did not load has a button with the text of the app when it opens a page of the app.
  `ExtensionFrame.modulePageAction` is this text. Without it, the button has "Open module page".
  (phosphorworks/workspace#57)
- `Phosphor.Settings` adds `CurveDialog`, the dialog that changes an easing curve or a spring, and `Curves`, which reads
  and names the curves of PhosphorAnimation. `CurveDialog.userPresets` shows the curves of the user below the included
  presets. With `CurveDialog.unset`, Apply also sends a curve that did not change, for a setting that has no curve of
  its own. (phosphorworks/workspace#28, phosphorworks/workspace#57, phosphorworks/workspace#441)
- `CurveEditor` has `least` and `most`, the limits of a handle when they are larger than the graph, `editFinished` after a
  drag and after each step of a key. (phosphorworks/workspace#28)
- `PickerStrip` puts the pictures that do not fit in its `width` on the next row. `captionWidth` cuts a longer text below
  a picture. The delegate reads `parent.captionCut` and `parent.pointed`, for example for a tooltip.
  (phosphorworks/workspace#57)
- `DialogCard.titleTools` holds controls at the right of the title. (phosphorworks/workspace#28)
- `lineAbove` of `SettingRow`, `ExpandRow`, `SettingColumnsRow` and `ColumnExtensionSlot` tells if the row has a line
  above it. The default is as before: each row but the first one of its parent. A component that wraps a row sets
  `lineAbove: wrapper.y > 0` on it, where `wrapper` is the ID of the component. (phosphorworks/workspace#28)
- `SettingRow.wrapsControl` puts the control on a line below the name when the two do not fit on one line. The reset
  button stays on the line of the name. `controlBelow` tells which form shows. A row without the option does not
  change. (phosphorworks/workspace#477)
- `SettingRow.reservesReset` keeps the place of the reset button free, so the name of the row has the same width before and
  after a change. It is off by default. (phosphorworks/workspace#28)
- `SettingRow.textCut` tells that the row does not have room for all of its name, for example to show the name in a
  tooltip. (phosphorworks/workspace#28)
- `SettingRow.accessibleName` is the name of a row for a screen reader, when its text is clear only with the row above
  it. The reset button of the row and the lock button of a `ParamRow` say it too. The stacked rows of
  `SettingColumnsRow` use it. (phosphorworks/workspace#28)
- `InputField` has `editing`, which stays true while the menu of the field is open. (phosphorworks/workspace#28)
- `TextMenu` is the menu of a text field: Undo, Redo, Cut, Copy, Paste, Delete and Select all, with their keys. In a
  password field, Cut and Copy stay dim. `FieldMenu` gives this menu to a field. `InputField`, `SearchField`, the value
  field of `ColorPicker` and the `TextField` and `SpinBox` of `Phosphor.Style` have it. Before, they had no menu.
  The menu closes when the field is hidden or disabled, and `FieldMenu.close()` closes it for the app.
  `TextMenus.closeIn()` closes it for a panel that starts to close, and `Dialog` of `Phosphor.Style` does so.
  A right-click on a popup does not open the menu of a field below it that does not have the focus.
  A plain `TextInput` or `TextEdit` with `FieldMenu` opens the menu also above an item that takes each press.
- `MenuPanel`, `MenuEntry` and `MenuDivider` are the parts of a menu in a popup. `ContextMenu` and the `Menu` of
  `Phosphor.Style` draw from them.
- `FileConflict` shows the files of a question about a name that is not free, with the place, the size and the time of each.
- `ContextMenu.submenuHost` shows the submenu in an item of another window, for a host that shows the menu in a popup
  window. `submenuAnchor`, `submenuSize` and `submenuVisible` tell the host where and when.
- `ContextMenu.openSubmenu(index)` opens the submenu of an entry, for a host that shows a menu with its submenu open.
- `Icons` has `cut`, the scissors of the action "Cut".
- `Metrics.textScale` is the text size that the user selected. Each text size and each line height of `Metrics`, and so
  each component, follows it. The default is 1, the size of the design.
- An item of a `Palette` can have a `description`. The one of the current item shows below the list, on one line that ends
  with "…", and a screen reader gets the full text. A list with no description looks as before.
- `Palette.bestMatch` is the item that is the current one while the user types, for a list that keeps an order of its
  own. The default is the first item, as before.
- `DialogCard.acceptEnabled` turns the accept button off while the user cannot accept. The button is dim, and no key
  accepts. When the button has the keyboard, the card takes it back.
- `DialogCard.textScale` gives one dialog a text size of its own. The default is `Metrics.textScale`.
- `NotificationCard.textCut` tells that a card does not have room for all of the title or of the text, and
  `NotificationCard.showsActions` shows the actions of a closed card. A host can then offer the full text.
- `NotificationCard.bodyLines` gives the number of lines of the text that a closed card shows. The default is one line.
  A longer text ends with "…". A closed card shows a line break as a space.
- `ListRow.art`, `LayoutPreview.art` and `WindowFrame.art` show the icon of an app in the place of the line icon, as
  `AppButton.art` does.
- `ContextMenu.boundsMargin` keeps the menu and its submenu away from the edges of the bounds.
- `ListRow.description` tells a screen reader what the row does not show. `ListRow.tabStop` lets a list with a
  cursor of its own be one Tab stop, and `ListRow.hovered` lets a list show the tooltip of a row.
- `ListRow` with `highlighted` is selected for a screen reader, as with `selected`.
- `PopupFrame.backdropBlurred`: a host that draws a blur behind the card sets it to true, and the body is then glass
  (`PopupFrame.glassColor`). `PopupFrame.backdropRadius` gives the host the corners. The body stays opaque on every
  other host.
- `Phosphor.Design` has the fonts Manrope 4.505 and JetBrains Mono 2.304 in its resources, in the weights 500 and 600.
  A program shows them with no installed copy. Their licenses install as `LICENSE.Manrope` and `LICENSE.JetBrainsMono`.
- `Metrics.uiFont` and `Metrics.monoFont` are the fonts that the user selected. Each text follows a change at once. An
  empty value, or a family that is not installed, gives the bundled font.
- `Metrics.weightStrongMono` is the strong weight for text in `Metrics.fontMono`.
- `<PhosphorDesign/Fonts.h>` gives the same fonts and weights to C++ code: `registerFonts()`, `uiFontFamily()`,
  `monoFontFamily()` and `strongFontWeight()`.
- `interfaceFontFamilies()` in the same header gives the families that a list of interface fonts offers. It leaves out
  each font without the letters of the interface language, such as cursor and icon fonts, and symbolic fonts.
- `libs/phosphor-design/tests/TextWeightTest.cmake` adds a test that fails when a text in a QML file sets no weight
  or no font family, or when the file names a weight that the type scale does not have, such as bold.
- `libs/phosphor-design/tests/HoverTest.cmake` adds a test that fails when a button, a field, a slider or another
  such control of `QtQuick.Templates` or `QtQuick.Controls.Basic` in a QML file does not use `hovered`. An
  `AbstractButton` of `QtQuick.Controls` has no look of its own, so the test covers it too.
- `Chip.hovered` shows the pointer on a button that has the chip as its content.
- `Metrics.unitGap()` gives the gap between a number and its unit in a locale: "40 px", "58%", and "58 %" in German.
- `ListRow`, `PanelHeader` and `InlineMessage` have a `font`, so an app can scale their text as it scales the text of
  a `PushButton`.
- `Scrim`: a translucent overlay backdrop that uses `Theme.shade`. It blocks pointer, hover and wheel input behind an
  overlay, follows `Motion.reduced` and emits `dismissed` on click or Escape.
- `ContextMenu`: an in-scene context menu positioned inside container bounds with automatic horizontal and vertical
  edge flipping and overflow scrolling. It supports actions, icons, shortcut keycaps, checkable items, danger items,
  separators, section headers, single-level submenus and keyboard navigation.
- `Icons` has `cup`, the icon of a computer that stays awake.
- `Tile.name` is the name of the item for a screen reader, when the text of the tile gives a value in place of the
  name. The text is then the description. A `ListRow` gives its `value` as its description.
- `ControlIcon`: the icon of a control that takes the `icon` group of Qt Quick Controls.
- `Palette`: `highlightQuery` (on by default) underlines matched single-word and multi-word query characters in item
  labels, and `matchRanges` underlines explicit character ranges. `footerHints` shows an optional key-hint bar below
  the list, and stays hidden when empty.
- `Theme.followDesktop` makes the theme take the roles, the mode and the focus choice that a desktop shell publishes.
  `Theme.desktopActive` is true while the colors come from the shell. A `Theme.palette` of the app comes first.
- `Theme.desktopAnswered` is true when the shell answered on the open connection of the process. Before that, the
  colors can be the last ones of an earlier connection. An app that must not start in old colors waits for it,
  with a limit.
- `Theme.desktopFont`, `desktopTextScale`, `desktopDensity`, `desktopCornerRadius` and `desktopAnimations` give the
  rest of the look that the shell publishes. Each is optional on the wire, so an older shell still works.
- `PhosphorDesign::isInterfaceFont()` tells whether the interface can show its text with one font family.
- `DesktopAppearance`, the reader of that appearance, a C++ type that QML registers. A process has one connection to
  the shell for all its QML engines, in a thread of its own. The first connection starts when the theme first
  follows. The connection stays 2 s after the last reader goes, so a reader that comes back has the colors at once.
  After that, the last colors of each socket stay until the shell answers again, or until its socket file is gone.
  It takes the first 256 roles in the order of their names and ignores the others. A reply line longer than 1 MiB
  ends the connection, the last colors stay, and the reader tries again later. A reader that is destroyed after the
  application ends does no harm. A program that exits while its application still lives does not crash: the exit stops
  the thread first.
- `Theme.focusStop` selects the stop of the spectrum that shows focus. The default, -1, follows the theme.
- `Theme.target` is the color of a second selection, such as a drop target. It starts from the tertiary role of a
  palette, or from purple. Its hue turns away from the accent by half the angle, 15 degrees at most. When the two hues
  are less than 30 degrees apart, it turns 30 degrees. It keeps 3:1 on the surface and the card. It keeps a distance
  from the accent and twice that distance from the focus, so that the three colors are not tints of one hue.
- `Theme.logo` is the color of the logo of the suite. It is the cyan of the brand. With the colors of a wallpaper or of
  another palette, it is the first stop of the spectrum. It moves until it has 3:1 on the surface, the sidebar and the
  glass.
- `Theme.difference()` gives the distance of two colors in OKLab.
- `LayoutCard.cursor` shows the card of the arrow keys with `FocusRing` outside the card, when a parent moves the cursor
  and the card does not have the keyboard focus. Hover keeps `Theme.hover`, and the chosen layout (`selected`) keeps
  the selected tint and an edge of the accent. Neither shows a focus ring. The ring follows the radius of the card. A
  screen reader finds the card of the cursor as focused and the chosen layout as checked.
- `Theme.backdropLuminance` is the mean luminance of the wallpaper behind the glass. `Theme.shellSurface` and
  `Theme.glassSurface()` then move the lightness of the glass, or make it more opaque. Text then keeps its contrast
  over a light or a dark wallpaper.
- `Theme.glassOpacity` is the opacity of the glass. A host binds it to its own setting.
- A `dark` key (a bool) in `Theme.palette` gives the mode of the palette. `Theme.dark` follows it, so that a mid-gray
  ground keeps the role names of its mode.
- Placement components in `Phosphor.Components`, built on `Phosphor.Design`: `DisplayMap`, `CurveThumbnail`,
  `CurveEditorPanel`, `PackPreview`, `AlgorithmPreview`, `AlgorithmPreviewCard` and `ProfileDiffView`. Each takes plain
  data and reports user actions through signals, with plain-text rendering and catalog translations.
- `WorkspaceStrip`: `urgent` marks the workspaces with a window that needs attention, `labels` gives each dot its
  accessible name, `first` shows a part of the workspaces, and `hovered` and `itemAt()` place a tooltip.
- `ShellBody`: `follow()` moves an open drawer to its source after the source moved in the bar.
- `LayoutPreview`: a window with `floating` has an edge in a small picture, so that it stands out from the window below
  it. Its corners are almost square there, so that it looks like a window and not like a circle.
- phosphor-design: add `ResetButton`, the button before a control that shows while its value is `modified`. After the
  reset it hides, and the control next to it gets the keyboard.
  ([workspace#28](https://github.com/phosphorworks/workspace/issues/28))

### Changed

- `NavList.collapsed` and `NavList.toggle()` take the key of a category: its `key`, else its `id`, else its `text`.
  Before, they took the `text`.
- A page of `Phosphor.Settings` is as near to its title as the design has it: 20 to a section and 12 to a tab bar. Before,
  it was 36 for each page. `TabExtensionSlot` has no line below its tabs, and the content is 20 below them.
- A held Space gives one click on each button of `Phosphor.Design`, `Phosphor.Style`, `Phosphor.Components` and
  `Phosphor.Settings`. Before, each repeat of the key was a new click. A button with `autoRepeat: true` goes on: Qt
  repeats its click with a timer while the user holds the key or the pointer. The buttons "Match before" and "Match
  after" of `FindBar` have it. The parts of `Phosphor.Components` and `Phosphor.Settings` that use the controls of the
  app need the style `Phosphor.Style` for it.
- `InputField`, `SearchField` and the `TextField` of `Phosphor.Style` give `accepted` one time for a held Return or
  Enter. Before, they gave it again for each repeat.
- While the card itself has the keyboard, `DialogCard` takes only a new press of Return or Enter. A key that the user
  holds since before gives no answer.
- The current entry of the `Menu` of `Phosphor.Style` has the accent ground of `ContextMenu`, not the gray one. A checked
  entry has its text and its icon in the accent color. `MenuItem.danger` marks an action that destroys something. The menu
  is as wide as its widest entry needs, up to 320 pixels.
- `Theme.glassOpacity` is 0.99 in the light mode, not 0.93. A dark backdrop made light glass gray, and a resting button on
  it was almost not visible. Glass that knows its backdrop (`Theme.backdropLuminance`) keeps 0.93, as the dark mode does.
  (phosphorworks/workspace#251)
- `Chip` cuts its text when it has less space than the text needs.
- `ContextMenu` tells a screen reader which item has a submenu.
- The build needs CMake 3.24 or later. Before, it needed 3.23. A project that builds a library of this repository from
  source needs the same version.
- The sliders in a `SettingGroup` keep the room of the widest value, so the tracks of rows of one kind have the same two
  ends. A slider with no group keeps its own room.
- `TriggerList` shows its triggers and the add button on one line. A list that is wider than `maximumWidth` continues
  on the next line, and in a `SettingRow` this limit follows the width of the row. Before, each trigger and the add
  button had a line of their own.
- `ReleaseNotes` parses multi-issue suffixes such as `(#137, #143)` and renders each issue as an accessible link. It
  adds a vertical scrollbar, issue search, and narrow-width wrapping.
- The label of a `Tile` wraps to a second line, and the title of a `PanelHeader` goes down to the size of the body,
  before the text is cut. A wide font of the user then keeps "Airplane mode" and "November 2026" complete.
- `ZonePreview` and `LayoutCard` show the zone numbers in `Metrics.fontUi` when `fontFamily` is empty.
- `Metrics.fontUi` and `Metrics.fontMono` are the bundled fonts by default. Before, they were the first installed font
  of a list. `Metrics.weightStrong` is the next heavier weight when the font of the interface has no 600.
- `ZonePreview` draws the edge of a selected zone in `highlightColor`, and the corners of its zones have the radius of
  the windows in `LayoutPreview`.
- `ZonePreview` gives the zone numbers the sizes of `LayoutPreview`, from 11 to 22 px, times `fontSizeScale`. Before, a
  number was 40 % of its zone.
- `ZonePreview` draws the zone numbers stronger in a light scheme, as `LayoutPreview` does. Before, they had less than
  4.5:1 on the tile.
- A zone in a picture of a layout is a solid tile: `inactiveOpacity` is 1 by default in `ZonePreview` and
  `LayoutCard`. `ZoneColorDefaults` gives the zones the tile and the line of `LayoutPreview` when
  `inactiveColorRaw` and `borderColorRaw` of its settings source are empty.
- **Breaking:** `Phosphor.Components` uses `Phosphor.Design` (`Theme`, `Metrics`, `Motion`, `Icon` and `Icons`) and no
  longer imports `org.kde.kirigami`. `PhosphorComponentsQml` links `PhosphorDesign::PhosphorDesignQml`, and a host that
  links `PhosphorComponentsQmlplugin` must also link `PhosphorDesignQmlplugin` and call
  `Q_IMPORT_QML_PLUGIN(Phosphor_DesignPlugin)`. KF6 Kirigami is no longer a build or runtime dependency.
- `ListRow` tells a screen reader that the row is selected.
- `Theme.focus` shows keyboard focus: `FocusRing`, the cursor of the arrow keys, the cursor of the terminal, the text
  cursor of a field and the edge of a text field that has active focus. `WindowFrame` and `LayoutPreview` show the
  edge of the focused window in the accent color, as the frame of the real window. The title bar of
  `WindowFrame` is 36 px high, or 30 px when compact. `WindowThumb` keeps its hover
  border with focus and shows the ring outside it.
- `ShortcutField` shows a capture in the roles of a selection: the selected fill, an edge in the text role and the
  hint in the text role. Its focus ring stays outside the field while it captures.
- `SwatchPicker` shows the chosen swatch with a ring in `Theme.text` and keyboard focus with `FocusRing` outside that
  ring. A ring in the focus color then means focus only, also on the cyan swatch. The focus ring keeps this place on
  a swatch that is not chosen, so it does not move when the selection changes. The swatches are 16 px apart, so that
  the rings of two swatches do not touch.
- **Breaking:** An app that uses `Theme` follows the desktop shell by default (`Theme.followDesktop` is `true`). An
  app with colors of its own sets it to `false`.
- **Breaking:** `Phosphor.Design` links `PhosphorIpc` of phosphor-libs, and its package finds it. A test that loads
  `Theme` needs an appearance socket where nothing listens, so that it never follows the shell of the machine. The
  test isolation of phosphor-libs gives one.
- The brand is a part of the theme. With a palette, the focus is the secondary role of the palette, the spectrum is
  its primary, secondary, tertiary and key color. Danger, success and warning turn toward its primary, by half the
  angle and 15 degrees at most. When that hue comes nearer than `Theme.statusDistance` to the accent or the focus, the
  color keeps its brand hue. When the brand hue is also too near, its hue turns away from the accent. The focus keeps
  3:1 on its grounds and stays apart from the accent and from the red of danger in every scheme, also for a stop that
  `Theme.focusStop` chooses. The red is the danger of the palette when it has one. A palette decides the focus also
  in the system scheme. A status color keeps 4.5:1 on the surface and the card. With no palette, the brand colors stay.
- A palette maps each ground to a role for each mode, so that each ground in front is lighter. In the dark mode each
  ground is one step lighter than the role of its name, so that the hue of the palette shows: the desktop is
  `surface_container_low`, the sidebar `surface_container`, the surface `surface_container_high`, the card
  `surface_container_highest`, the field `surface_bright` and the track `surface_variant`. The light mode also
  reads one step higher: the sidebar is `surface_container_high`, the surface `surface_container`, the card `surface`
  and the field `surface_container_highest` (the tones 92, 94, 98 and 90). The desktop stays `surface_dim` (87). The
  light track is `surface_variant`. It is `surface_dim` when `surface_variant` is less than `Theme.trackDistance`
  (0.025) from the field, and `surface_dim` is farther from it. A palette with a `background` role also sets
  `Theme.dark`.
- With `Theme.backdropLuminanceLow` and `Theme.backdropLuminanceHigh`, the luminance of the darkest and the lightest
  part of the wallpaper, `Theme.shellSurface` lets the wallpaper show through the glass. Its gray moves toward the
  wallpaper, at most 0.6 of the way in the dark mode and 0.12 in the light mode. The text and the muted text keep
  4.7:1 over the lightest part (dark mode) or the darkest part (light mode), or over the mean when that is worse. When
  no share passes, the glass becomes more opaque. Without the two values, the glass keeps the lightness of the surface
  as before.
- `PathBar` and `TabStrip` show a drop target in `Theme.target`. The swatches of `ColorPicker` are the spectrum and the
  status colors of the theme.
- `Metrics.focusOffset` is 4: the focus ring has a gap of 2 px of the ground, so it shows on a control whose fill is
  the focus color.

### Fixed

- The mark of the selected tab in `TabBar` of `Phosphor.Style` moves with its tab when the bar scrolls. Before, it
  stayed in its place, below another tab. (phosphorworks/workspace#488)
- `TabBar` of `Phosphor.Style` keeps the selected tab in view when the width of the bar or of a tab changes, and stands at
  its start when the first tab is selected. Before, it moved to another tab. A tab that scrolled out of the bar does not
  show beside the bar, and a tab that gets the focus from a key scrolls into view. (phosphorworks/workspace#507)
- `Slider` and `SpinBox` of `phosphor-style` write a number with four digits without a separator: "1000", and "10,000"
  for five digits. `Metrics.numberText()` of `phosphor-design` gives this text for a number that an app writes itself.
  ([workspace#487](https://github.com/phosphorworks/workspace/issues/487))
- `Theme` of `phosphor-design` keeps a button, a field and a list visible on a card when an app follows the color scheme
  of the system. Before, their shape was lost when the scheme gives a button almost the color of the card or of the
  page, as Breeze Light does. A button color that stands apart stays as it is. The desktop color of a light scheme is a
  little darker where it was too near to a field. (phosphorworks/workspace#478)
- `TriggerList` shows "Press the keys" in the color of the text. The accent had too little contrast on a field of a light
  scheme. (phosphorworks/workspace#478)
- `ReleaseNotes`: Up, Down, Page Up and Page Down scroll the releases. Tab and Shift+Tab stop at the links of all releases
  in their order, and the view scrolls to the link. Before, only the pointer scrolled the releases, and a link could have
  the focus out of view. The filter goes below the search field where the two do not fit side by side.
  The column of the kinds is as wide as the longest word of the language. Before, it cut the Russian word for "Fixed".
  ([workspace#448](https://github.com/phosphorworks/workspace/issues/448))
- `SettingsAppWindow`: Alt+Left and Alt+Right go back and forward from each control of a page. Before, a segmented choice
  or a slider with the focus took them and changed its value. A `ShortcutField` or a
  `TriggerList` that captures, an open `ContextMenu` and an open dialog keep their keys.
  ([workspace#454](https://github.com/phosphorworks/workspace/issues/454))
- `NavList`: the badge with a number keeps its size after the compact list. Before, it became a tall pill.
  ([workspace#433](https://github.com/phosphorworks/workspace/issues/433))
- `ShortcutTable` and `SettingColumnsRow` keep the focus of the keyboard when a value of their list changes. Before, each
  change made all rows again, and the keyboard started again at the top of the page. A row of `ShortcutTable` that the
  user opened also stays open. `Phosphor.Design` has the new type `StableRepeater` for this.
  ([workspace#473](https://github.com/phosphorworks/workspace/issues/473))
- `SettingColumnsRow` keeps its height and the places of its controls when the reset button of a column comes or goes.
  ([workspace#416](https://github.com/phosphorworks/workspace/issues/416))
- `Slider` of `Phosphor.Style`: a negative number that rounds to zero shows with no sign. Before, -0.004 with two decimals
  was "-0.00". ([workspace#28](https://github.com/phosphorworks/workspace/issues/28))
- `SettingsSidebar` scrolls to the row that gets the focus from the keyboard. Before, the focus could go below the edge of
  the list. The view no longer cuts the focus ring of a row, and an open category of `NavList` does not cut it either.
  ([workspace#28](https://github.com/phosphorworks/workspace/issues/28))
- phosphor-design: after a click on the reset button of a `SettingRow`, a `ParamRow`, a `ScreenBar` or a
  `SettingColumnsRow`, the control next to the button gets the keyboard. The hidden button kept it.
  ([workspace#28](https://github.com/phosphorworks/workspace/issues/28))
- `SettingsSidebar`: two groups with the same title stay apart. Before, the second one opened the list of the first one,
  and both closed together in the flat list. In the model of `NavList`, an entry with `children` can have a `key` for
  this.
- `ReorderList` keeps its rows when `model` changes. A row keeps the focus of the keyboard, and a row in a drag stays in
  the hand of the pointer. When the row with the focus goes away, the next one gets the focus. Before, each change made
  all rows again, and the keyboard lost its place.
- `ReorderList`: a row that the user drops at its own position goes back to its place. Before, it stayed where the pointer
  left it.
- `SettingsFlickable` keeps the control in view that gets the focus from the Tab key. Before, the focus could go to a
  control below the edge of the window, and the page did not scroll.
- A number of a `Slider` that is longer than both ends of the range has its room after the user lets go. Before, it
  covered the track.
- A page with a `TabExtensionSlot` opens on its first tab. Before, the page could open on its last tab, because the tabs
  of a page that loads asynchronously get ready in any order.
- `SettingRow`, `ExpandRow` and `SettingColumnsRow` keep the correct lines between them when the rows of a group move, and
  when a row comes in at the top.
- `ExtensionSlot`, `TabExtensionSlot` and `ColumnExtensionSlot` no longer call a function of a page that is already
  closing. Before, QML wrote "attempted to evaluate a function in an invalid context" to the log.
- Return and Enter press each button that has the keyboard, as Space does: `IconButton`, `PushButton`, `ListRow`, `Tile`
  and all other buttons of `Phosphor.Design`, `Phosphor.Style`, `Phosphor.Components` and `Phosphor.Settings`. Before,
  only a few of them took these keys. The click comes when the user releases the key. A held key is one click, and a
  button with `autoRepeat` goes on. In a `DialogCard`, Return on a button presses that button and gives no answer to the
  card. A check box, a radio button and a switch take only Space, as before.
- `SettingsFlickable` keeps an `ExpandRow` open that it opened for the address of a setting. Before, the row could close
  again with reduced motion, or when a second address for the same row came directly after the first one. The rows of an
  `ExpandRow` are visible from the moment when it opens. (phosphorworks/workspace#423)
- `SettingsFlickable` does not scroll for the address of a setting that is in view. A setting that fits at the top of the
  page, or the first one below the tabs, opens the page at its top. Before, the setting always went to the top edge,
  and the tab bar went out of view. (phosphorworks/workspace#489)
- The frame around the setting of an address stays around it in `SettingsFlickable`. Before, it stayed behind when a part
  of the page above the setting appeared or grew. (phosphorworks/workspace#426)
- `DialogCard` shows its focus ring only when the focus came by the keyboard, as a button does. Before, each card that
  opened showed the ring. The card is now a `Control` and no longer a `Rectangle`. `color` stays, `radius` and `border`
  are not properties of it any more. (phosphorworks/workspace#427)
- An open `ExpandRow` no longer cuts off the focus ring of a control at its edge. It cuts its rows off only while it opens
  or closes.
- `SettingRow`, `SettingColumnsRow` and `ExpandRow` draw no line above the first row of a group that starts with a
  hidden row or an empty `Repeater`. (phosphorworks/workspace#28)
- `InputField`, `Chip` and the name of a `SettingRow` show `--` as two hyphens. Before, the font drew one dash, so a
  command looked wrong. (phosphorworks/workspace#28)
- `CurveEditorPanel` no longer rounds the value of a point when the user only visits its field.
- The value field of `ColorPicker` no longer keeps its error mark when a bar or a swatch gives a new color. It also
  shows a new color of the app while it has the focus and the user does not type.
- The color picker that a `ColorButton` opens has its full size and stays in the window. Before, the popup had no size, so
  the parts of the picker lay on each other with no width. A second click on the button closes the picker.
- A drag that starts beside an open `ContextMenu` only closes it, and a drag on its panel does nothing. Before, a
  `DragHandler` below the menu took the drag, so it could select items.
- The submenu of a `ContextMenu` fades out at its place, also when the menu scrolls, moves or gets another width. Before,
  it jumped during the fade. `submenuAnchor` keeps its place in the same way.
- A right-click outside an open `ContextMenu` closes it and also goes to the item below, so the menu opens at the new
  place. Before, the first click only closed the menu.
- A left click outside an open `ContextMenu` only closes it. Before, a `TapHandler` below it also got the click, so the
  click could start an app in a list.
- The list of a `Palette` scrolls to the current item when the arrow keys or the owner move it out of view.
- A pointer that rests on the list of a `Palette` does not select the row below it when the palette opens or
  while the user uses the keyboard.
- The current item of a `Palette` stays in view when the user scrolls the list, also with a drag that ends outside it.
- The first item of a `Palette` is the current one after the user or the owner empties the field.
- A press on the list of a `Palette` leaves the focus on the field, so the arrow keys still work after a drag of the list.
- The dot of a `StatusMark` for a task that waits for the user stands still when `Motion.reduced` is on.
- The buttons of a `DialogCard` go below each other when they do not fit side by side, and the safe answer stays the last
  one. Before, long buttons left the card or covered each other.
- `PushButton`, and `ToolButton`, `TabButton`, `ItemDelegate` and `MenuItem` of `Phosphor.Style`, have their full
  implicit size while they hide. Before, a hidden control gave its minimum size.
- A held Return, Enter or Space on a button of a `DialogCard` is one answer. Before, the button gave its signal again for
  each repeat of the key.
- A key that the user holds gives one answer in the other parts too. Before, Return, Enter, Space or Escape gave the
  answer again for each repeat. This applies to Escape on `DialogCard`, `Scrim` and `FindBar`, and to `ContextMenu`,
  `Palette`, `ListPopup`, `ReleaseNotes`, `ScreenBar`, `ShortcutTable`, `ShortcutField`, `PathBar`, `FilePicker` and the
  completions of `InputField`. A held key does not open the menu of a `CategoryMenuButton` again.
- A held key that opens or closes one thing does not go on to the next one. Before, a held Return could open a submenu
  of a `ContextMenu` and then start its first entry, or open a folder in a `FilePicker` and then choose it. A held
  Escape could close the bar for a new folder and then the picker. In a `SearchField` it could remove the text and then
  close what the field is in.
- Return in the field for a new folder of a `FilePicker` only makes the folder. Before, in the modes `folder` and
  `saveFiles`, it also gave the answer of the picker when the list showed no entry.
- `DialogCard` shows a text that comes after the card opened. Before, the text stayed hidden when the card opened without
  one. `AlgorithmPreviewCard` without a title does the same for badges that come later.
- `PushButton`, and `ToolButton`, `TabButton`, `ItemDelegate` and `MenuItem` of `Phosphor.Style`, make an image item only
  for an icon of the icon theme or of a file. `LayoutCard` of `Phosphor.Components` does so too. Before, a control with
  no such icon also made one, with no name. The search of Qt in the icon theme then took about 5 ms for each control.
- `LayoutPreview` makes a line icon or a number only for a window that shows one. Before, each window had both, also with
  `art`.
- `Segmented` tells a screen reader which option is on, in its description. Before, it told only the label.
- `BigSlider`, and `Slider` and `SpinBox` of `Phosphor.Style`, send `moved` or `valueModified` for the actions
  "increase" and "decrease" of a screen reader. Before, the control showed the new value and the app did not get it.
- The hue and the opacity of `ColorPicker` change by 1% for these actions, as for a key. Before, the handle left the bar
  and the color did not change. The handles of `CurveEditor` move up and down. Before, they did not move.
- A project that builds `phosphor-design` from source with an installed phosphor-libs can find `PhosphorIpc` in another
  directory. Before, only one target of that package was global, and the second `find_package(PhosphorIpc)` failed.
- `Slider` of `Phosphor.Style`: the grip has the color for the fill at each value above the lowest one. Before, a value
  below 6% of the range showed the grip in the color for the empty track, on the fill.
- `Slider` of `Phosphor.Style` in a right-to-left layout fills the track from the right. Before, the lowest value showed
  a full track, and the highest value showed an empty one.
- `CheckBox`, `RadioButton` and the check boxes of `FilePicker` have an edge (`Metrics.markEdge`). Before, an empty one
  had almost the color of its ground, with a contrast of 1.3 to 1 in the dark mode and 1.2 to 1 in the light mode.
- The system scheme of `Theme` keeps the hue of the accent of the system. An accent with too little contrast becomes
  darker or lighter, and is readable as text on the surface and the card. Before, it moved toward the brand blue.
  The focus keeps that hue too.
- `Theme.track` stands out from the surface and the field in the system scheme. Before, a color scheme with a dark Mid,
  such as Breeze Dark, made key caps, chips and the unlit part of a slider almost disappear.
  Text and muted text have 4.5 to 1 on the track, so they are stronger in a scheme with less contrast.
- `CheckBox`, `RadioButton`, `Switch` and `Slider` of `Phosphor.Style`, a highlighted `PushButton`, and the check boxes
  of `FilePicker` show the pointer: `Theme.hover` covers the ground. The ground of `InputField`, `SearchField` and
  `SpinBox` becomes `Theme.track`.
- A disabled control is at half opacity as a whole, with its text, its icon and its grip. This applies to `CheckBox`,
  `RadioButton`, `Switch`, `Slider`, `ComboBox`, `SpinBox`, `ToolButton`, `MenuItem`, `ItemDelegate`, `TabBar` and
  `TabButton` of `Phosphor.Style`, and to `PushButton`, `IconButton`, `InputField`, `SearchField`, `ShortcutField` and
  `ColorButton`. Before, only some parts became dim, or only the text changed to the muted color.
- A disabled control in a disabled `SettingSection` is at half opacity. Before, it was at a quarter.
  `Theme.disabledOpacity()` gives the opacity of a control that is in a part that can be dim.
- A disabled control does not show the pointer, and neither does a file that `FilePicker` cannot select. Before, the
  ground or the icon changed on hover, as if the control was enabled.
- A disabled `ListRow` is at half opacity. Before, it had the look of an enabled row.
- An option of `Segmented` that is not on, and the colors of `SwatchPicker` and `ColorPicker`, show the pointer.
- `Tile`, its details button, `BigSlider` and the value field of `ColorPicker` show the pointer. The presets of
  `CurveEditorPanel` and the labels below `DisplayMap` do so too.
- `NotificationCard` and the color of a `ParameterRow` show the pointer. Set `NotificationCard.opens` to false when a
  press does nothing.
- The buttons of `SpinBox` become smaller while they are pressed, as the other buttons do. Before, their ground changed.
- `Segmented` with a value that no option has shows nothing as on. Before, the last option kept the mark.
  Left then goes to the last option, and the mark appears at the new option and does not move there.
- A `Switch` of Phosphor.Style with no text is as wide as its track, 44 px. Before, it was 10 px wider, so its track
  ended 5 px before the edge of its row.
- The list of a `ComboBox` of Phosphor.Style has the text size of the box, so an app can scale both.
- `icon.name` of `PushButton` and of the `ItemDelegate`, `MenuItem`, `TabButton` and `ToolButton` of `Phosphor.Style`
  shows a symbol of `Icons`. Before, such a name showed nothing and left a gap. A name that is not in the set still
  comes from the icon theme.
- A click on a `DialogCard` that no control takes does not reach the `Scrim` below it. Before, it dismissed the question.
- `SettingSection` gives no binding loop when it has a `source` and shows after its page loads.
- `DialogCard` emits `accepted` on Escape when the card has no reject button and accept is safe. Without any action
  button, Escape propagates to the parent.
- `ReleaseNotes` keeps the original order of highlights within each kind and keeps the filter control synced when `kind`
  changes from code. Long release headings elide before the date on narrow panels.
- `ListPopup` and `ContextMenu` measure their width again when the font changes. Before, an open or a static list kept
  the width of the old font and cut its rows.
- The names, headings and values in `LayoutCard`, `CategoryMenuButton`, `ShaderPreviewPlaceholder`,
  `DecorationPreviewCard` and the parameter editors use `Metrics.fontUi`. Before, they used the font of the application
  or of its style.
- Each text of `Phosphor.Design` and `Phosphor.Components` has a weight of 500 or more. The value of `ListRow`, the
  time of `NotificationCard`, the text of `Toast` and other texts set no weight, so they showed at 400.
- `LayoutCard`, `DecorationPreviewCard` and `ParameterEditor` show their strong texts at weight 600. They used bold
  (700), which the type scale does not have. The zone numbers of `LayoutCard` and `ZonePreview` have
  this weight too, when the host does not set `fontWeight`.
- `Artwork` cuts its picture to the full corner radius with a smooth edge. Before, the mask filled each pixel that the
  corner touches, so the edge had steps and the radius looked too small.
- `Segmented` shows its focus ring when Tab, Backtab or `forceActiveFocus()` with a key focus reason gives it the focus.
  Before, the ring showed only after Left or Right, which also changed the value. It is now a `Control`, not a
  `FocusScope`.
- The accessible text of `ColorPicker` writes "58%" with no space. A translation can add one.
- `Slider` and `SpinBox` of `Phosphor.Style` write "58%" with no space before the sign. Another unit, such as "px", keeps
  its space. The common languages that write "58 %", such as German or French, keep the space too.
- `Spinner` does not turn and an indeterminate `ProgressBar` does not move when `Motion.reduced` is true.
- `Osd` reads the width of its text from the text alone. Before, a text that came later caused a binding loop.
- `WorkspaceStrip` shows the mark of the current workspace when an asynchronous loader makes the strip. The mark stayed
  hidden, because the strip looked for the dot before it existed.
- `Theme`: a light app without a palette shows the danger, the success and the warning with 4.5:1 on the surface and
  the card. They are darker tones of the brand hues: the light scheme has a `danger` of `#D80941`, and its `green` and
  `amber` are `#027C56` and `#B15103`. The light `rose` stays the color of the brand palette. Before, the success had
  3.60:1 and the danger 4.49:1 on the surface.
- The components show the text of a caller as plain text, so a name with "<" or "&", such as a folder name, shows as it
  is. Before, a text that looked like HTML showed as rich text. This applies to the labels, titles, rows and captions
  of `Phosphor.Design`, to the controls of `Phosphor.Style` and to the names, descriptions and error log of
  `Phosphor.Components`. `PushButton`, `ToolButton`, `TabButton`, `MenuItem` and `ItemDelegate` no longer use
  `IconLabel`. The buttons and `MenuItem` still underline the mnemonic of "&", and `ItemDelegate` shows each "&".
- A color that Theme derives (the focus, the target, the stops, the status colors) keeps its contrast and its
  distance with 8 bits for each channel. Before, the rounding of a reader could give 4.47:1 for a bound of 4.5:1.
  When no candidate of a status color is `Theme.statusDistance` from the accent and the focus, the tone of the
  candidate farthest from them moves until it is.
- With a matugen palette, a card was darker than its window, and in the light mode each ground was in the wrong order.
- `BigSlider`: the label is readable at a low value. It had the ink color of the fill on the track too. A label that is
  too long ends with an ellipsis.
- A configure tries the download of CPM.cmake again after a network fault, and the fetch script
  (`-DPHOSPHOR_DEPS_FETCH=<dir>`) does the same for each archive. Each makes three tries at most. A 404 or a wrong
  hash still stops it at once.

## [0.3.0] - 2026-12-19

### Added

- `FilePicker`: a model-driven file picker for `open`, `save`, `saveFiles` and `folder` modes. It adds scrollable
  places with bookmarks and ejectable devices, breadcrumbs, filters, search, multi-select and a 4-column thumbnail
  grid. It also adds portal choices and `saveFiles` conflict warnings with Replace chips.
- `phosphor-design` and `phosphor-style` install their static QML modules and plugins with
  `phosphor_install_static_qml_module()` and export `PhosphorDesignConfig.cmake` and `PhosphorStyleConfig.cmake`.
  The targets are `PhosphorDesign::PhosphorDesignQml` and `PhosphorStyle::PhosphorStyleQml`, also in a build tree.
- `Theme`: `scheme: "system"` follows the active Qt palette. `dark` follows the color scheme of Qt, or the
  luminance of the window color when Qt does not give one.
- `Theme`: in the `system` scheme, the text, muted, ink, accent and focus colors keep a WCAG contrast of 4.5:1 for
  text and 3:1 for the marks of a control. The status colors and `shade` keep the values of the scheme.
- `Theme`: a `palette` can also replace `focus`, `danger`, `success`, `warning`, `line`, `hover` and `shade`.
- The icon set has the icons of the views of a list of items: `viewDetails`, `viewList`, `viewIcons` and
  `viewThumbnails`. The icon of items in columns is `equalize`.
- `Palette`: `accessibleName` names the field for a screen reader when the placeholder does not say what the list
  is. The default is the placeholder.
- `Metrics.sidePanelWidth`: the widest a panel beside a dialog grows.
- `DialogCard`: `titleStyle: "label"` shows the title as a muted label, as above a field, in place of a heading.
- `Palette`: `marker` draws a bar in the accent color at the left edge of the current item. Its width is the new
  `Metrics.markerWidth`. The `marks` of an item underline the characters that matched the query, in the accent color.
- `Palette`: an item can have a `tone` (`muted`, `accent`, `success`, `warning` or `danger`), which colors its text.
- `DialogCard`: a question as an item in a pane, with optional content, a third action at the left and `tools`.
  The accent and Return go to the safe answer. With `defaultAnswer: "reject"`, the safe answer is to refuse.
- `PushButton`: the button with text of `Phosphor.Design`. The `Button` of `Phosphor.Style` is this button.
- `MenuItem` of `Phosphor.Style`: `iconName` shows an icon of the set, and `keys` shows the shortcut as keycaps.
  `iconSpace` keeps the space of the icon in an item with no icon.
- `TaskRow`: one task or file transfer with its level, amount, rate, pause and stop buttons, and the `working`,
  `waiting`, `blocked`, `paused`, `done` and `failed` states. A failed task shows its cause in `detail`. It is a row
  of a queue, or a card with `card`.
- `PathList`: a list of paths with a file or folder icon, a chip, the target of a link and a row for the other paths.
- `WindowRow`: the row of a window below the title bar, with one tab strip or two strips split at `split`, the button
  for a new tab and the controls of the app at the right end.
- `WindowTab`: `locked` shows a lock, and `dim` mutes a tab of a panel that does not have the keyboard.
- `TabStrip`: `active`, and the `locked` and `closable` keys of an entry. The user drags a tab to a different place, or
  to a strip with the same `group` (`received`). A line shows the place (`dropIndex`).
- `PathBar`: the path of a folder as buttons, with a list of folders for each arrow, a button with three dots for the
  parts that do not fit, a text form with completions and an error, the setting `alwaysText` and a drop state.
- `InputField` and `ListPopup`: the field with `errorText` and `completions`, and the list below it. The `TextField`
  of `Phosphor.Style` is `InputField`.
- `Palette`: the `group` of an item puts the items in groups with a heading while the field is empty.
- `Icons`: `closeLeft`, the mirror of `closeRight`, for closing tabs to the left.
- `ReleaseNotes`: optional `notes` (`announcement` and `note`) shown above a release's highlights.

### Changed

- `TabStrip`: a drag shows a line at the new place, and the tab moves when the user releases it. The tabs do not move
  during the drag. A tab is at least `Metrics.targetMin` high.
- The SHARED modules install with phosphor-libs' `phosphor_install_qml_module()`. An app that embeds the libraries
  installs `Phosphor.Components` in its own import directory when it names the module
  (`phosphor_install_embedded(FOR <program> QML_MODULES Phosphor.Components)`), for a program that loads plugins.
  The developer install puts the backing library of each module in the libdir.
- **Breaking:** The libraries need Qt 6.11 or newer. The configure stops with an error on Qt 6.10. `QT_MIN_VERSION`
  is 6.11.0, and each installed CMake package config asks for Qt 6.11.

### Removed

- **Breaking:** `WindowFrame`: `tools` is removed. The desktop draws the title bar, so the controls of an app go in a
  `WindowRow`.

### Fixed

- `Phosphor.Design`: `BarChip` guards `parent.verticalCenter` anchors so icon updates and teardown emit no `TypeError`.
- `Phosphor.Design`: `NavList` and `SearchField` render labels and placeholders as `Text.PlainText` so untrusted
  strings cannot inject markup.
- `Phosphor.Design`: `WindowThumb` and `AppStrip` render window titles and app names as `Text.PlainText` so untrusted
  Wayland strings cannot inject markup.
- `Phosphor.Design`: `NotificationCard`, `BarChip`, `Chip` and `InlineMessage` render their text as `Text.PlainText`
  so untrusted notification summaries, bodies and labels cannot inject markup.
- `Palette`: the text and the detail of an item render as plain text. A palette that its owner makes lower than its
  implicit height ends its list at that height. Before, the list drew over what the owner put below it.
- `NavList`: when no entry is the current page, the list shows no highlight and `currentItem` is null. Before, the
  highlight stayed on the last current entry.

## [0.2.2] - 2026-12-13

### Changed

- The components build against phosphor-libs 0.3.2, which adds the `windowTag` window metadata key and
  `applyQmlRuntimeFixes()`. An app that builds the components and phosphor-engine-libs 0.2.2 then pins one
  phosphor-libs commit.

## [0.2.1] - 2026-12-10

### Changed

- The components build against phosphor-libs 0.3.1.

### Fixed

- `ParameterEditor`: a row in a group has the same layout as a row outside one. Each group gives its rows' width to the
  host's layout, also when the group is collapsed, so a column beside the editor no longer takes that width and clips
  the rows. The lock and randomize buttons of the toolbar, the group headers and the rows are in one column.
- `ParameterEditor` and `ParameterRow`: in the compact layout, the slider and the choice list of a row get narrower,
  down to 6 grid units, when the host is narrow. Before, they kept 16 grid units, so the editor was wider than a
  narrow host and the host cut off the editor and the text above it.

## [0.2.0] - 2026-12-09

### Added

- The library `phosphor-design`: the `Phosphor.Design` QML module, with the tokens (`Theme`, `Metrics`, `Motion`,
  `Icons`), the motion types and the components of the design language. It uses only Qt.
- The library `phosphor-style`: the `Phosphor.Style` QML module, a Qt Quick Controls style that uses the tokens.
- The two modules came from the design-language repository, which is now the storybook that shows them.
- The controls that a settings app needs. `Phosphor.Design` has `SettingSection`, `ExpandRow`, `ReorderList`,
  `SearchField`, `ShortcutField`, `ColorButton`, `InlineMessage`, `EmptyState`, `DropZone` and `Stepper`, and the
  icons `minus`, `grip`, `info` and `warning`. `Phosphor.Style` has `SpinBox`, `Dialog` and `DialogButtonBox`.
- `SettingRow` shows a reset button when `modified` is set, and its name is muted when the row is not enabled.
- `CurveEditor` in `Phosphor.Design` shows the curve of an animation as a graph. The user moves the two handles of a
  bezier curve. `samples` draws a curve that has no handles, such as a spring, and `plain` gives a small picture.
- More parts for a settings app in `Phosphor.Design`: `ParamRow`, `TriggerList`, `PickerStrip`, `SplitHandle`, `Chip`,
  `Toast`, `PreviewFrame` and `SummaryTree`. `ExpandRow` has `movable` for a row that the user moves in its list, and
  `ColorButton` has `automatic` for a color that comes from the color scheme.
- `ScreenMap` in `Phosphor.Design` shows the monitors of the user in their real positions, and the user selects one.
- The icon set has 45 icons for the actions of a terminal and of an app with panes and tabs. A split shows the side
  that gets the new pane (`paneRight`, `paneLeft`, `paneDown`, `paneUp`). The set also has the arrows, `swap`,
  `resizeH`, `resizeV`, `rotateCw`, `rotateCcw`, `equalize`, `zoomPane`, `tabNew`, `windowNew`, `detach`, `closeOthers`,
  `closeRight`, `broadcast`, `plug`, `unplug`, `selectAll`, `code`, `clear`, `clearHistory`, `save`, `script`, the
  three sizes of the font, `tag`, `commands`, `package`, `flag`, `activity`, `hourglass` and `error`.
- `ColorPicker` in `Phosphor.Design` is the color picker of the apps: a field for saturation and brightness, a bar for
  the hue, a bar for the alpha, the value as text and the brand colors. `ColorButton` opens it next to the button and
  sends `edited`. Set `picker` to false for an app that has a picker of its own.
- The handle of `SplitHandle` and the handles of `CurveEditor` show the focus ring when the keyboard gives them the
  focus. They read a property that an item does not have, so the ring showed only after an arrow key.
- `ResizeHandles` in `Phosphor.Design` are the handles of an item that the user makes larger or smaller, for an editor
  of zones. The icon set has `redo`, `grid`, `magnet` and `expand`.
- The apps of the shell in `Phosphor.Design`. `AppButton` is one app: a dot for an app that runs, the pill for the app
  that has the focus and the badge for an app that needs the user. `AppStrip` is the row of apps for the bar, and it
  puts the apps that do not fit behind one button. `Dock` is the same row on a surface of its own. It has groups with a
  line between them, larger icons near the pointer, and the name of the app below the pointer. A panel opens from an
  app as one shape with the dock. An app shows that it starts, the level of its task and the number of its new items.
- The marks of the apps are settings of the user. `AppStrip` and `Dock` have `names` (the name of the app below the
  pointer, also for the row of the bar), `indicators`, `focusPill`, `badges`, `counts`, `lively` and `lines`.
- `ShellBody` has `edge` for a bar at each edge of the screen: "top", "bottom", "left" or "right". The drawer opens
  away from that edge. `BarChip` and `AppStrip` have `vertical` for a bar at the left or at the right edge, and `Dock`
  has the four edges and `hidden`.
- 37 more icons, for the items that the mockups drew with the icon of a different item: `airplane`, `contrast`,
  `hibernate`, `bolt`, `leaf`, `batteryCharging`, `micOff`, `camera`, `eye`, `eyeOff`, `calendar`, `palette`, `text`,
  `shield`, `agent`, `window`, `tabs`, `float`, `splitRight`, `splitDown`, `layers`, `fullscreen`, `copy`, `paste`,
  `trash`, `undo`, `reply`, `pin`, `filter`, `link`, `external`, `upload`, `home`, `star`, `help`, `more` and
  `chevronUp`.
- `WindowFrame` gives its content the round corners of the frame. Content that fills the window does not cover the
  corners and the line at the bottom of the frame.
- The parts of an app with tabs and commands, in `Phosphor.Design`. `Palette` is a field with the items that match:
  the launcher of the shell and the list of commands of an app are the same surface. `FindBar` finds text in the
  content of a window. `TabStrip` puts `WindowTab` items in a row that scrolls. `StatusMark` is the state of a task.
  `Keycap` has `lit` for a key that the app waits for, and `dim` for a key that the user pressed.
- `ReleaseNotes` in `Phosphor.Design` shows the changes of each release of an app. It reads a highlight in the form
  of the release file, "Fixed: text (#123)", and gives the kind, the text and the issue. A release that is new for
  the user has the badge. The view has a search and a filter for the kind of change.
- The surfaces of window placement in `Phosphor.Design`. `Osd` is the on-screen display: an icon, a name and a value,
  with a picture above them or in the place of the icon. `LayoutCard` is one layout in a list. `ZoneFrame` is a zone
  on the screen while the user moves a window. `WindowThumb` is a window that the user selects for a zone.
- `LayoutPreview` shows the zones of a layout: `label` is the number of a zone, `selected` gives a zone the accent
  color and `axis` adds the arrows of a strip. The icon `unlock` is new.
- `Surface` and `Osd` have `edge`. Set it to false when a surface pack draws the corners, the border and the glow.
- `NavList` has headings for a list that many apps add pages to. An entry with `heading: true` names the entries
  below it, and it goes away when none of them shows. `currentItem` is the row of the current page, for a view that
  scrolls the list.
- `SettingSection` has `source`, the name of the app that adds the section to a page of a different app. The
  heading then shows "From" and that name.
- The `Slider` of `Phosphor.Style` shows the number of its value at the right of the track. `suffix` is the unit,
  `decimals` is the number of digits after the decimal point and `format` gives other text. Set `valueVisible` to
  false for a slider without the number.
- An app can embed the libraries (phosphor-libs' `PHOSPHOR_EMBED_APP`): the install then holds only the shared
  libraries that the app's programs link, in the app's own directory. Every install rule goes through the functions of
  phosphor-libs' `cmake/PhosphorSuite.cmake`.
- A mark in `overriddenParams` of `ParameterEditor` and `ShaderParamsEditor` can be a string. The row then says that
  text in place of "Changed here", for a value that the assignment inherits from somewhere else.
  `overrideHint(paramId)` gives the text of the mark of a parameter.

### Changed

- `Icons` of `Phosphor.Design` no longer holds the logos of single apps. An app adds its logo with
  `Icons.register(name, entry)` before it shows it. The logo of the suite, `phosphor`, stays.
- The libraries' tests build only in this repository's own build, or in a library configured on its own. An app or
  the workspace superbuild that adds the tree with `BUILD_TESTING` on no longer builds them.
- Builds on phosphor-libs `bf8bf88b`, which installs the license notices of the Wayland protocols that
  phosphor-wayland compiles in.

## [0.1.0] - 2026-11-26

The first release. It has 1 library: `phosphor-components`. The tag `v0.1.0` is commit `0f3e7291`, which PlasmaZones pins.

[Unreleased]: https://github.com/phosphorworks/phosphor-components/compare/v0.3.0...HEAD
[0.3.0]: https://github.com/phosphorworks/phosphor-components/compare/v0.2.2...v0.3.0
[0.2.2]: https://github.com/phosphorworks/phosphor-components/compare/v0.2.1...v0.2.2
[0.2.1]: https://github.com/phosphorworks/phosphor-components/compare/v0.2.0...v0.2.1
[0.2.0]: https://github.com/phosphorworks/phosphor-components/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/phosphorworks/phosphor-components/releases/tag/v0.1.0

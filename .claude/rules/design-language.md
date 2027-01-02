---
paths:
  - "libs/phosphor-design/**"
  - "libs/phosphor-style/**"
  - "cmake/PhosphorComponentsQmlModule.cmake"
---

<!-- SPDX-FileCopyrightText: 2026 Phosphor Works Team -->
<!-- SPDX-License-Identifier: LGPL-2.1-or-later -->

# Design language and token rules

These rules apply to `Phosphor.Design` (`libs/phosphor-design/`) and `Phosphor.Style` (`libs/phosphor-style/`).

## Tokens

- **Use only tokens.** A component reads `Theme`, `Metrics` and `Motion`. It contains no color, radius, font size,
  gap or duration. If a token is missing, add the token. The one exception is a dimension of the component itself.
  For example, a switch is 44 by 26. Keep such a dimension in the component.
- **Each component has a story, and each state has a variant.** The stories are in the design-language repository.
  A component without a story is not complete. A change to a token also changes its guide page there.
- **Keep existing defaults stable.** Downstream apps and shell libraries use both modules. Document any breaking
  change in `CHANGELOG.md` and coordinate downstream updates when renaming a token or component.

## The design language

The Foundations stories of the design-language repository contain the full guide. Review a component of
`Phosphor.Design` or `Phosphor.Style` against these rules.

- **Color shows a state.** A surface is dark and does not move. Use color only for focus, selection, activity or an
  error. `Theme.focus` shows keyboard focus: `FocusRing`, the cursor of the arrow keys, the cursor of the terminal,
  the text cursor of a field and the edge of a text field that has active focus. The ring is outside the control with
  a 2 px gap of the ground, never the border of a fill. Where a ring outside does not fit, the focus is inside the
  item after a 2 px inset of the ground. The edge of the focused window takes the accent. A selection that stays
  when the cursor moves takes the text role. A selection keeps its own border when it has
  focus, and the ring goes outside it. A control with a ring of the selection keeps its focus ring outside the place
  of that ring, also when it is not chosen. `Theme.danger` shows an error, a destructive action or an unread item.
  `Theme.target` shows a second selection, such as a drop target. Use the spectrum only in `Visualizer` and on the
  edge of `ShellBody`.
- **The brand is a part of the theme.** A component reads a role, never a brand color by its name
  (`Theme.cyan`, `blue`, `purple`, `rose`, `green`, `amber`). With no palette the roles are the brand: the accent
  is one of the four brand colors, the focus is cyan and the spectrum is the brand spectrum. A palette replaces all
  of them. The focus is its secondary role, and the spectrum its primary, secondary, tertiary and key color. The
  status colors turn toward its primary, by half the angle and 15 degrees at most. When that hue comes nearer than
  `Theme.statusDistance` to the accent or the focus, the color keeps its brand hue. When the brand hue is also too
  near, its hue turns away from the accent. The logo of the suite reads `Theme.logo`: the cyan of the brand, or the
  first stop of the spectrum with another palette. `SwatchPicker` is the one exception, because the brand colors are
  its content.
- **A derived color keeps its contrast.** In every scheme, the focus keeps 3 to 1 on the desktop, the surface, the card
  and the field. It keeps a distance of `Theme.focusDistance` from the accent and from the red of danger. The red is
  `palette.danger`, else the error role, else the danger of the scheme (rose, or `#D80941` in the light scheme). The
  target starts from the tertiary role or purple, with its hue turned away from the accent. It keeps 3 to 1 on the
  surface and the card, the same distance from the accent and twice that distance from the focus. A focus that fails
  moves its tone toward the text. A target that fails moves the smallest step toward the text or the surface that
  passes. A status color keeps 4.5 to 1 on the surface and the card, and a distance of `Theme.statusDistance` from the
  accent and the focus. A test with real matugen palettes (`test_theme`) checks these bounds and the order of the
  grounds.
- **An accent fill uses `Theme.ink`.** When a small control is on, its fill is the accent. The current row of a
  list has the `Theme.selected` tint and keeps `Theme.text`.
- **Space is one ramp.** Each gap, inset and margin is a step of `Metrics.spaceRamp`. Use the name when a name
  applies: `gap`, `gapLoose`, `gapSection`, `pad`, `padCard`, `padControl`, `padRow`, `iconGap`, `pageMargin`.
  Related items are near each other. Use space between groups. Use a line only between rows in one card.
- **There are six text sizes and two weights.** The sizes are `textCaption`, `textLabel`, `textBody`, `textRow`,
  `textHeading` and `textTitle`. The weights are 500 and 600: `weightBody` and `weightStrong`.
  Strong text in `fontMono` uses `weightStrongMono`, because a font of the user can have no 600. Use sentence case. Do not use uppercase labels or
  letter spacing. `textDisplay` is a seventh size, and only the clock of the lock screen uses it.
- **The states are a fixed set.** Hover is `Theme.hover`. A thumbnail or a card under the pointer can also show its
  edge in `Theme.accent`, as `WindowThumb` does. Pressed is `Metrics.pressScale` and not a color. Focus
  is `FocusRing`. On is the accent with ink. Current is `Theme.selected`. Disabled is `Theme.disabled`.
- **A panel opens from its control.** A shell panel opens from the control that the user pressed, and closes into
  it. Use `ShellBody`. Do not use a popup next to the bar.
- **A detail is a page of the same panel.** A Wi-Fi list and the menu of a tray app are pages (`PanelPage`) of the
  panel that the user opened. The details of a resource are an open row. The panel changes size. A second popup
  does not open.
- **A panel has one header or none.** The header (`PanelHeader`) is the name of the page and its main control. A
  first page that needs no name has no header. Do not write a line above the name or a sentence below it.
- **Empty is a state.** Show it with one dim icon in the position of the content. Do not write a sentence.
- **A palette replaces roles, not components.** A preset or a wallpaper sets `Theme.palette` with the role names of
  matugen. A component reads only `Theme`, so it needs no change for a new palette.
- **The source of the roles has a fixed order.** First comes a `Theme.palette` of the app that is not empty. Then
  comes the appearance that the desktop shell publishes, while `Theme.followDesktop` is true. Last come
  `Theme.scheme`, `Theme.accentName` and `Theme.focusStop` of the app.
- **The shell has a material.** A surface of the shell uses `Theme.shellSurface`, which is glass or solid
  (`Theme.material`). A window of an app uses `Theme.surface` and is always solid. Do not put an opacity on a
  surface in a component.
- **Springs move, fades color.** A position, a size, a radius or a scale moves on `SnapSpring`, `FlowSpring` or
  `TrailSpring`. A color uses `Tint`, and an opacity uses `Fade`. Do not use a `NumberAnimation` with a duration on
  geometry.
- **Name, value or action.** Each string gives the name of an item, shows a value or tells what a control does.
  Do not write an eyebrow above a title, a tagline, a helper sentence below a control, or a status sentence. Use
  an icon when the icon gives the same information. Put an explanation in a tooltip.
- **Show the state.** Use a fill level, a position or a shape. Do not write a sentence that describes the state.
- **The user sets three values of shape.** The corner radius (`Metrics.corners`), the density (`Metrics.density`)
  and the space between windows (`Metrics.spread`) are inputs. Each radius, height and gap follows them. A preset
  sets them together with a palette.
- **Shape uses `Metrics`.** An inner radius is the outer radius minus the padding. A control that is on is
  rounder.

## QML rules

- A file of `Phosphor.Design` or `Phosphor.Style` goes into two lists: `_phosphor_design_qml` or
  `_phosphor_style_qml` in the library's CMakeLists.txt, and the `qmldir` beside the file. A singleton also goes
  into `SINGLETONS` and has `singleton` in the `qmldir`. The configure fails when the two lists differ.
- A property or a function that is not API starts with `_`. A control that shows no text sets `Accessible.name`. A
  control shows `FocusRing` for keyboard focus. The comment at the top of a component tells its purpose and its use.
- `icon` is a final property of the Qt Quick Controls button template. A `T.AbstractButton` that declares
  `property string icon` does not load. Use a different name, for example `iconName`.
- `Phosphor.Design` has `qsTr()` strings and its own catalogs in `libs/phosphor-design/translations/`.
  `phosphor-design-update-ts` reads only `Phosphor.Design`.

## The storybook and sibling repositories

- The design-language repository is the storybook of `Phosphor.Design` and `Phosphor.Style`. It pins one commit of
  this repository and loads the two modules from the `qml/` directories of that tree. With a checkout of this
  repository beside it, its `local` preset loads the files of the checkout, and a saved file shows at once.
- After a change to the two modules merges here, move the pin there and change the stories in the same pull request.
- branding: the canonical palette is `palette/phosphor.toml` in phosphorworks/branding. `Theme.qml` holds a copy of
  its values in `palettes`. Whether a pinned branding release must generate them is not decided. The brand colors
  are the built-in theme only: a palette replaces every role (owner decision, "Brand shouldn't be forced. It
  should be a part of the theme."). Ask before you change that relation.
- phosphor-shell-libs makes the real shell surfaces and has its own tokens in phosphor-theme. The Paper preset and
  the Ember preset of the storybook are the values of phosphor-theme.
- phosphor-libs has `PhosphorMotionAnimation`, which installs a spring as a Bézier approximation with a fixed
  duration. `Phosphor.Design` uses `SpringAnimation`, because a spring here must accept a new target during a move.

## Where things are

| Area | Files |
| --- | --- |
| Color tokens | `libs/phosphor-design/qml/Phosphor/Design/Theme.qml`: the two schemes in `palettes`, the roles, the colors that a palette derives (focus, target, spectrum, status), `contrast()` and `difference()` |
| Space, size, shape and type tokens | `Metrics.qml` in that directory: the space ramp, the sizes, the radii, the lines, the type scale |
| Motion tokens | `Motion.qml` in that directory, and the types `SnapSpring`, `FlowSpring`, `TrailSpring`, `Fade` and `Tint` |
| Icons | `Icons.qml` in that directory: the icons as path data |
| Design components | The other files of `libs/phosphor-design/qml/Phosphor/Design/`, in the list of its `qmldir` |
| Desktop appearance | `libs/phosphor-design/src/`: `DesktopAppearance`, and `DesktopAppearanceSource`, the connection of the process to the shell |
| Fonts | `libs/phosphor-design/fonts/`, `include/PhosphorDesign/Fonts.h` (the choice of the font and its weight) and `DesignFonts`, which gives it to `Metrics` |
| Controls style | `libs/phosphor-style/qml/Phosphor/Style/*.qml`, one file for each Qt Quick Controls type. A type with no file uses the Basic style |
| Targets of the two modules | `cmake/PhosphorComponentsQmlModule.cmake`, `libs/phosphor-design/CMakeLists.txt`, `libs/phosphor-style/CMakeLists.txt` |

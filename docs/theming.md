# Theming

Hexcore screens take fonts, colors, and StyleBoxes from a Godot Theme
resource. Screen scripts do not call `add_theme_*_override`. See
[framework-principles.md](framework-principles.md) and
[ui-theming.md](ui-theming.md).

## How themes work

Two Themes ship with the sample:

| Id | Resource | Look |
| --- | --- | --- |
| `gothic` | `sample/ui/hexcore_theme.tres` | Dark charcoal panels, warm-gold hairlines, Garamond headings |
| `parchment` | `sample/ui/parchment_theme.tres` | Warm paper panels, ink text, moss accents |

The catalog is `sample/ui/themes.yaml`. Both Themes keep the same type
names, including `TitleLabel`, `OpaquePanel`, `SectionLabel`,
`ChoiceButton`, `ChoiceSelected`, and the HUD variations
listed in [ui-theming.md](ui-theming.md). The top-left Round/Mode HUD
uses the `StatusHud` panel so parchment ink stays readable on the 3D scene.
Unit name labels read `Nameplate` colors and fonts from the active Theme.
HP numbers read `NameplateHp`. Both use light text and a dark outline so
they stay readable on the 3D scene in either Theme.
Health bars read `HealthBar` colors and StyleBox from the active Theme.

World colors for figures, fog, and overlays stay in
`sample/ui/hud_palette.yaml`. A Theme restyles the HUD chrome; it does
not replace that palette.

Shipped fonts are SIL Open Font License 1.1:

- EB Garamond for the default headings
- Source Sans 3 for the default body
- Cinzel for the parchment titles and the Mothwick heading variant
- EB Garamond for the parchment body

Credits and OFL texts are in `sample/ui/fonts/`.

## Pick a theme in a pack

Set `theme` in `pack.yaml`:

```yaml
schema_version: 1
id: goblin_den
name: Goblin Den
version: 0.1.0
campaign: campaigns/goblin_den.yaml
theme: parchment
```

- `theme: gothic` or an omitted field uses the default gothic Theme.
- `theme: parchment` uses the shipped parchment Theme.
- `theme: ui/my_theme.tres` loads a Theme from the pack folder or zip and layers it over the base Theme.

A campaign YAML may also set `theme` and `palette`. The campaign value wins over `pack.yaml`.

```yaml
theme: ui/mothwick_theme.tres
palette: ui/mothwick_palette.yaml
```

Briarwatch Manor sets `theme: gothic`. Goblin Den sets `theme: parchment`.
Mothwick Vale ships `ui/mothwick_theme.tres` and `ui/mothwick_palette.yaml`.
The title screen applies the selected pack's Theme as soon as you pick it.

Pack Themes are data-only. `hexcore-lint` runs the same script-free resource checks used for pack map scenes: text `.tres` only, allowlisted resource types, and paths that stay inside the pack or shipped `res://` assets.

`hexcore-lint` checks the id or path. An unknown id, a missing `.tres`, a
path that leaves the pack, or a file that is not a Theme resource is an
error.

## Make your own theme

1. Copy a shipped Theme:

```bash
cp sample/ui/parchment_theme.tres my_theme.tres
```

2. Open the copy in the Godot editor, or edit the `.tres` text.
3. Change colors on the StyleBoxFlat sub-resources (`bg_color`,
   `border_color`, margins, corner radius).
4. Change `Label`, `Button`, `ItemList`, and variation font colors and
   sizes.
5. Point `default_font` and the `fonts/font` entries at `.ttf` or `.otf`
   files under OFL or CC0. Keep the license text next to the font.
6. Keep every type and variation name the screens already use. A missing
   variation falls back to the base type.

Do not restyle screens with per-node theme overrides. Change the Theme.

## Ship a theme in a pack

Put the Theme and its fonts in the pack, then name the Theme in
`pack.yaml`:

```
my_campaign/
  pack.yaml
  ui/my_theme.tres
  ui/fonts/MyFont.ttf
  ui/fonts/OFL.txt
```

```yaml
theme: ui/my_theme.tres
```

Use paths relative to the `.tres` file for fonts and other Theme
resources. The game copies those files next to the mounted Theme. Run
`hexcore-lint` on the pack before you launch it.

## Screenshots

Title screen and campaign picker:

| Gothic (Briarwatch Manor) | Parchment (Goblin Den) |
| --- | --- |
| ![Gothic title and pack picker](images/theme_gothic_picker.png) | ![Parchment title and pack picker](images/theme_parchment_picker.png) |

Combat HUD:

| Gothic | Parchment |
| --- | --- |
| ![Gothic combat HUD](images/theme_gothic_combat.png) | ![Parchment combat HUD](images/theme_parchment_combat.png) |

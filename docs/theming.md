# Theming

Hexcore does not ship Theme resources, fonts, or UI scenes. The consumer
game owns those files. Pack `theme` values are opaque ids, or pack-relative
`.tres` paths that `hexcore-lint` checks.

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

- An omitted field or a consumer theme id such as `gothic` or `parchment`
  is passed through to the game. The game maps that id to a Theme resource.
- `theme: ui/my_theme.tres` loads a Theme from the pack folder or zip.

A campaign YAML may also set `theme` and `palette`. The campaign value wins
over `pack.yaml`.

Pack Themes are data-only. `hexcore-lint` runs the same script-free resource
checks used for pack map scenes: text `.tres` only, allowlisted resource
types, and paths that stay inside the pack or consumer `res://` assets.

`hexcore-lint` checks the id or path. An unknown pack-relative path, a
missing `.tres`, a path that leaves the pack, or a file that is not a Theme
resource is an error.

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
resources. Run `hexcore-lint` on the pack before you launch it.

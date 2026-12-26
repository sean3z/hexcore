# UI theming and screen replacement

Hexcore sample screens are meant to be restyled and swapped without changing
the C++ rules core.

## Theme

Creation, level-up, the character sheet, the title screen, and the combat/exploration HUD read
fonts, colors, and StyleBoxes from a Theme resource. The default is
`sample/ui/hexcore_theme.tres` (`gothic`). `sample/ui/parchment_theme.tres`
is the second shipped theme. Mothwick Vale layers `ui/mothwick_theme.tres`
over the base Theme. A campaign pack picks one in `pack.yaml`.
See [theming.md](theming.md). Assign that theme on the screen root, or
replace the resource with a campaign theme that keeps the same type names:

- `Label`, `Button`, `LineEdit`, `PanelContainer`, `RichTextLabel`
- variations `TitleLabel`, `ErrorLabel`, `OpaquePanel`, `SectionLabel`,
  `ChoiceButton`, and `ChoiceSelected`
- HUD variations `StatusLabel`, `ModeLabel`, `HudTitle`, `FloaterLabel`,
  `InitiativeChip`, `HudLog`, `HudDice`, `ReadAloudLabel`, `Nameplate`,
  `NameplateHp`, `HealthBar`, `DiceFace`, `DiceFaceLabel`, `PortraitFrame`,
  and `StatusHud`

Do not call `add_theme_*_override` in screen scripts. Change the Theme
resource instead.

World colors for figures, overlays, floaters, fog, lights, path/AoE
previews, and initiative chips live in `sample/ui/hud_palette.yaml`.
Scripts parse those hex values with `sample/yaml_color.gd`.

## Step scenes

Each creation step is an editor-built scene:

- `sample/ui/steps/race_step.tscn`
- `sample/ui/steps/class_step.tscn`
- `sample/ui/steps/background_step.tscn`
- `sample/ui/steps/abilities_step.tscn`
- `sample/ui/steps/skills_step.tscn`
- `sample/ui/steps/review_step.tscn`

Level-up is `sample/ui/level_up.tscn`. The chrome is
`sample/ui/creation_shell.tscn`. Continue, New Game, the campaign picker,
and co-op Host/Join live on `sample/ui/title_screen.tscn`. Boot and campaign
loads use `sample/ui/loading_screen.tscn`. Co-op connect
failures use `sample/ui/coop_error.tscn`. Named nodes such as `%OptionList`,
`%Detail`, and `%CloseButton` are the slots a replacement scene should keep
if it wants to reuse the sample scripts.

## HUD scenes

The combat and exploration HUD is assembled from editor scenes listed in
`sample/ui/hud_layout.yaml`:

- `sample/ui/hud/status_bar.tscn`
- `sample/ui/hud/initiative_bar.tscn`
- `sample/ui/hud/action_hotbar.tscn`
- `sample/ui/hud/combat_log.tscn`
- `sample/ui/hud/reaction_prompt.tscn`
- `sample/ui/hud/lobby_panel.tscn`
- `sample/ui/hud/party_select.tscn`
- `sample/ui/hud/nameplate.tscn`
- `sample/ui/hud/damage_floater.tscn`

Dialogue and the quest log are editor-built screens:

- `sample/ui/dialogue.tscn`
- `sample/ui/quest_log.tscn`

Inventory is `sample/ui/inventory.tscn`. Opened chests use
`sample/ui/chest_panel.tscn`. Shops use `sample/ui/shop.tscn`. Rests use
`sample/ui/rest.tscn`. The campaign ending is `sample/ui/ending.tscn`. These
screens read the same Theme resource.

A campaign can point a slot id at another scene that keeps the same methods
and signals. The flow controller in `sample/main.gd` stays thin: it submits
intents and pushes host state into those slots.

## Step order

`sample/ui/creation_steps.yaml` lists the step id, title, and scene. A
campaign can reorder that list, point an id at another scene, or set the
controller's exported `step_scenes` array. `skip_steps` and `skip_step()`
remove a step. `add_step()` inserts one.

## Signals

The creation controller emits:

- `step_changed(step_id, index)`
- `choice_made(step_id, key, value)`
- `character_created(sheet)`
- `level_up_started(sheet)`
- `level_up_completed(sheet)`

The combat and exploration sample emits:

- `turn_started(actor_id)`
- `turn_ended(actor_id)`
- `action_selected(action_id)`
- `roll_logged(entry)`
- `damage_dealt(target_id, amount)`
- `reaction_offered(pending)`
- `unit_joined_initiative(actor_id)`
- `combat_started`
- `combat_ended(winner)`
- `party_loaded(paths)`
- `character_spawned(actor_id)`

Connect those from a campaign script. Rules stay in the C++ core; the UI
only submits drafts, party sheets, and intents.

## Party load

Solo play can load characters saved from the creation screen. Use the party
select panel, or pass `--party=path1,path2`. With no saved party the sample
keeps the level-3 demo sheets. `--demo-party` skips the select panel.

In co-op, claim a lobby slot, then build a character or load a saved JSON
sheet. The host validates the sheet and spawns it as that player's unit.

After a party victory, loaded JSON sheets receive SRD XP by monster
challenge rating, split across the party, and are saved back to the same
files. In co-op the host writes those sheets. Map scenes and encounter
YAML are documented in [maps-and-encounters.md](maps-and-encounters.md).

## Figures

Race and class YAML may set an optional `model` path. Creature YAML may do
the same. Race YAML can also set `model_scale`, `model_width`, and
`model_tint`. Class YAML can set `model_keep` for visible gear meshes. If
the resource is missing, the sample falls back to the capsule figure.
Loaded JSON characters receive the same race/class model, tint, and scale.

Creation stage colors, camera framing, and preview scale live in
`sample/ui/creation_stage.yaml`. Combat camera yaw, pitch, distance, and
occluding-wall fade live in `sample/ui/combat_camera.yaml`.

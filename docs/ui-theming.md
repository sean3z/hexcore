# UI theming and screen replacement

Hexcore sample screens are meant to be restyled and swapped without changing
the C++ rules core.

## Theme

Creation and level-up read every font, color, and StyleBox from
`sample/ui/hexcore_theme.tres`. Assign that theme on the screen root, or
replace the resource with a campaign theme that keeps the same type names:

- `Label`, `Button`, `LineEdit`, `PanelContainer`, `RichTextLabel`
- variations `TitleLabel`, `ErrorLabel`, and `OpaquePanel`

Do not call `add_theme_*_override` in creation or level-up scripts. Change the
Theme resource instead.

## Step scenes

Each creation step is an editor-built scene:

- `sample/ui/steps/race_step.tscn`
- `sample/ui/steps/class_step.tscn`
- `sample/ui/steps/background_step.tscn`
- `sample/ui/steps/abilities_step.tscn`
- `sample/ui/steps/skills_step.tscn`
- `sample/ui/steps/review_step.tscn`

Level-up is `sample/ui/level_up.tscn`. The chrome is
`sample/ui/creation_shell.tscn`. Named nodes such as `%OptionList`,
`%Detail`, and `%CloseButton` are the slots a replacement scene should keep
if it wants to reuse the sample scripts.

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

Connect those from a campaign script. Rules stay in the C++ core; the UI
only submits drafts and level-up choices.

## Figures

Race and class YAML may set an optional `model` path. Creature YAML may do
the same. Race YAML can also set `model_scale`, `model_width`, and
`model_tint`. Class YAML can set `model_keep` for visible gear meshes. If
the resource is missing, the sample falls back to the capsule figure.

Creation stage colors, camera framing, and preview scale live in
`sample/ui/creation_stage.yaml`. Combat camera yaw, pitch, distance, and
occluding-wall fade live in `sample/ui/combat_camera.yaml`.

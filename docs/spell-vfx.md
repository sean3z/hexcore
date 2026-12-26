# Spell visual effects

Hexcore keeps spell rules and event emission in the C++ core. The Godot sample
plays low-poly effects from those events. Headless runs skip particles, shake,
and playback so smokes stay silent and deterministic.

## Core events

The host emits structured spell events and replicates them to co-op clients:

- `cast_start` names the caster, spell id, school, slot level, targets or aim
  point, and the area template with the exact affected 5 ft cells
- `resolve` records each target as hit, miss, save success, save fail, auto
  hit, or heal, plus damage type and amount
- `linger_create` and `linger_expire` cover concentration and lasting areas
  such as Fog Cloud, Web, Spirit Guardians, Darkness, and Sleep

Active linger zones also travel in the snapshot so a late client can restore
the grid. A zone clears when its duration ends or concentration breaks.

Area cells come from the same grid helpers combat uses. Cones, spheres, cubes,
lines, and cylinders highlight the squares the spell actually covers.

## Spell `vfx` block

Each spell YAML may add an optional `vfx` map:

```yaml
vfx:
  delivery: projectile
  cast_color: "#ff731f"
  impact: fire
  linger: fog
  camera_shake: 0.12
```

`delivery` is `projectile`, `beam`, `cone`, `sphere`, `cube`, `line`,
`cylinder`, `touch`, `self`, or `none`. `cast_color` is `#RGB`, `#RRGGBB`, or
`#RRGGBBAA`. `impact` is a damage type, `heal`, or `none`. `linger` is a
preset (`fog`, `web`, `spirit_guardians`, `darkness`, `daggers`, `moonbeam`,
`grease`, `silence`, `flaming_sphere`, `hold_person`, `sleep`, `zone`) or a
`res://` scene path. `camera_shake` is 0-1.

Omitted fields resolve from school and area defaults, so every SRD spell gets
a reasonable effect. Iconic spells ship with hand-tuned blocks. A campaign
pack overrides a spell by shipping a full spell document with the same `id`.

Validate packs with `hexcore-lint`. Unknown `vfx` keys and illegal delivery,
color, impact, linger, or shake values are errors.

## Sample presentation

The caster plays a KayKit `Spellcast` clip when the rig has one. A
school-colored rune about 1.5 cells wide fades in at the caster's feet and
then fades out. Fire Bolt, Scorching Ray, and Fireball use glowing
projectiles with trails. Fireball then expands into a fire sphere with a
flash, embers, smoke, and a fading scorch. Lightning Bolt draws a jagged
flickering bolt. Burning Hands fills the cone with flame particles. Cell
highlights stay a low-alpha tint. Spirit Guardians orbit radiant motes
inside a ground ring, Web lays thin pale-grey strands across its cells, and Fog
Cloud uses billboard fog. Damage-type bursts, healing glow, and a miss
fizzle follow the host events. Particle textures come from the Kenney
Particle Pack.

Press F8 for **Spell effects: Full / Reduced** and a camera-shake toggle. The
sample stores those values in `user://hexcore_vfx.cfg`. Colors live in
`sample/ui/hud_palette.yaml`. Cast and impact sounds use
[`data/srd51/sounds.yaml`](../data/srd51/sounds.yaml) by school or damage type.

## Credits

Particle sprites are CC0 from Kenney. See [`assets/CREDITS.md`](../assets/CREDITS.md)
and [`assets/LICENSES.md`](../assets/LICENSES.md).

# Audio

Hexcore keeps rules and gameplay event emission in the C++ core. The Godot
sample plays ambient loops, music, and sound effects. Headless runs skip
playback so `--headless` smokes stay silent and deterministic.

Room `ambient` and `music` tracks are documented in [immersion.md](immersion.md).
This page covers the sound-effect map.

## Sound map

The shipped map is [`data/srd51/sounds.yaml`](../data/srd51/sounds.yaml).
Each cue names an event, one or more `.ogg` or `.wav` files, and optional
filters:

```yaml
schema_version: 1
id: hexcore.sounds.srd51
cues:
  - event: attack
    files:
      - res://assets/audio/sfx/attack_slice_01.ogg
    pitch_jitter: 0.08
    volume_jitter: 0.1
    spatial: true
  - event: attack
    weapon: Longsword
    files:
      - res://assets/audio/sfx/attack_slice_02.ogg
  - event: hit
    damage_type: slashing
    files:
      - res://assets/audio/sfx/hit_metal_01.ogg
  - event: spell_cast
    school: evocation
    files:
      - res://assets/audio/sfx/spell_01.ogg
```

Resolution picks the most specific matching cue: event, then weapon, damage
type, and spell school. The sample chooses one file at random and applies
pitch and volume jitter. World events play on `AudioStreamPlayer3D`. UI,
dice, gold, rest, dialogue, and level-up cues play without a world position.

The core emits keys for attacks, hits, misses, crits, damage, death, spell
casts, healing, footsteps, movement, door open and close, dice rolls, loot,
gold, level-up, rest, dialogue open, and UI. `door_open` and `door_close`
are mapped now. Room travel emits `door_open`. Opening a guest-room door
emits `door_open`, and closing that door emits `door_close`.

Press F8 in play for master, ambient, music, and SFX sliders. The sample
stores those values in `user://hexcore_audio.cfg`. Slider styling comes from
the active Theme.

## Pack overrides

A campaign pack may ship `sounds.yaml` beside `pack.yaml`. Cues with the
same event and filters replace the shipped cue. New events or filters are
added. Validate the pack with `hexcore-lint`; missing sound files are
errors.

```yaml
schema_version: 1
id: my_campaign.sounds
cues:
  - event: attack
    weapon: Longsword
    files:
      - sfx/my_longsword.ogg
```

Pack-relative paths resolve against the pack folder. `res://` paths resolve
against the game assets.

## Credits

Sound effects come from Kenney CC0 packs: RPG Audio, Impact Sounds,
Interface Sounds, and Casino Audio. Ambience loops are CC0 recordings from
OpenGameArt and Freesound, re-encoded as short loops. Exact source URLs and
license texts are in [`assets/CREDITS.md`](../assets/CREDITS.md) and
[`assets/LICENSES.md`](../assets/LICENSES.md).

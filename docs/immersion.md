# Immersion

Rooms and areas can carry optional presentation data. Rules stay in the C++
core. Audio, read-aloud text, camera pans, lighting, dice animation, and
portraits are local to each client. Dice faces always come from the host log.

## Encounter and room fields

Add an `immersion` map to an encounter YAML file, or to a campaign room to
override that encounter:

```yaml
immersion:
  ambient: res://assets/audio/ambient_manor.ogg
  music: res://assets/audio/music_manor.ogg
  read_aloud: "The doors of Briarwatch Manor stand unlatched."
  camera:
    enabled: true
    pan: true
    duration: 1.5
    skippable: true
  lighting:
    ambient_color: "#1a1520"
    ambient_energy: 0.22
    fog_enabled: true
    fog_color: "#0c0b10"
    fog_density: 0.03
    volumetric: false
    volumetric_density: 0.0
```

Omitted fields keep the sample defaults. `ambient` and `music` must be
`.ogg` or `.wav` files that exist. Lighting colors use `#RGB`, `#RRGGBB`, or
`#RRGGBBAA`. `ambient_energy` is 0-4. Fog and volumetric density are 0-0.2.
The compatibility renderer ignores volumetric fog even when a room asks for
it.

Read-aloud text appears on first entry to a room. Skip it with the Skip
button, Escape, or Enter. Dialogue waits until that box is dismissed, so
the two panels never cover each other. Camera pans are also skippable
with a click or key.

Press F8 in play to open volume sliders for master, ambient, music, and SFX.
The sample stores those values in `user://hexcore_audio.cfg`. Sound-effect
mapping is documented in [audio.md](audio.md).

## Portraits

Creatures, characters, and NPCs may set `portrait` to an asset id or a PNG path. Dialogue
and the initiative bar show that image. A missing portrait falls back to the
letter tile.

## Dice and VFX

The dice tray animates the latest host roll. It never rolls its own dice.
Spell effects follow structured host events: cast start, per-target resolve,
and linger create or expire. See [spell-vfx.md](spell-vfx.md).

## HUD readability

The top-left Round/Mode labels sit on a `StatusHud` Theme panel in both the
gothic and parchment Themes. In-world unit names read `Nameplate` font,
color, and outline from the active Theme. HP numbers read `NameplateHp`.
Both stay light with a dark outline over the 3D world in gothic and
parchment. Health bars read `HealthBar` colors from the same Theme. Name labels and health bars draw on top of
walls and door frames so they stay readable, and they stay hidden for
units the viewing player cannot see. Each plate stays centered on its
unit's model AABB, a short gap above the head, and only nudges vertically
when neighboring labels would overlap. The unit name sits above the health
bar, the HP numbers sit just below the bar, and status text such as
Concentrating sits under the HP so the lines do not overlap.

## Examples

Briarwatch Manor and Goblin Den ship with immersion data, CC0 audio, and
portraits. Validate a pack with `hexcore-lint` before play.

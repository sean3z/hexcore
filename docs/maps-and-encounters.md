# Maps and encounters

Hexcore keeps rules in the C++ core and presentation in Godot. A campaign
adds a playable room by authoring two files: an editor-built map scene and
a YAML encounter that the core validates against
`schemas/v1/encounter.schema.yaml`.

A consumer loads encounters from its own game after the extension is built.
Briarwatch Manor and Goblin Den remain test fixtures under `tests/fixtures/`.

## Add a map scene

1. Create a Godot 4.5 scene under the consumer `maps/` folder, for example
   `maps/west_gallery.tscn`.
2. Set the root node to `Node3D`.
3. Place floor, wall, and prop pieces from the consumer `assets/` folder.
   GridMap is also fine if the campaign supplies a MeshLibrary. Outdoor
   rooms can instance trees, bushes, grass, and rocks. Mark blocking trees
   and rocks in the encounter `blocked` list, and leave door, entry, and
   spawn cells clear.
4. Keep one grid square equal to 5 feet. A common consumer scale is 2 Godot
   units per square, so cell `(x, y)` is centered at
   `((x + 0.5) * 2, 0, (y + 0.5) * 2)`.
5. Add a `StaticBody3D` ground collider on layer 1 so click-to-move still
   hits the floor.
6. Name blocking pieces `Wall…` or `Block_…`, or set `metadata/occluder`
   on them, so the camera can fade walls that hide a unit.

The map scene is presentation only. Walkability, cover, and difficult
terrain still come from the encounter YAML.

## Add an encounter

Create `data/<pack>/encounters/<id>.yaml`:

```yaml
schema_version: 1
id: campaign.encounter.west_gallery
name: West Gallery
ambient: dim
join_radius_feet: 30
map:
  scene: res://maps/west_gallery.tscn
  width: 16
  height: 12
  blocked:
    - [5, 3]
  difficult:
    - [6, 4]
party:
  - file: characters/fighter.yaml
    id: fighter
    x: 1
    y: 5
enemies:
  - file: creatures/skeleton.yaml
    id: skeleton
    x: 13
    y: 4
lights:
  - id: gallery-torch
    kind: torch
    x: 7
    y: 2
    bright_feet: 20
    dim_feet: 20
triggers:
  - id: gallery-notice
    kind: notice
  - id: gallery-threshold
    kind: region
    x: 8
    y: 3
    width: 4
    height: 6
```

Optional `immersion` data sets room audio, read-aloud text, camera entry,
and lighting. See [immersion.md](immersion.md).

Optional `rest` is `none`, `short`, or `long`. Omitted rooms allow a short
rest only. Optional `rest_interrupt` names an encounter and a percent
chance that the host rolls after a rest. See
[your-first-campaign.md](your-first-campaign.md).

Required fields are `schema_version`, `id`, `name`, `map`, `party`, and
`enemies`. `spawn_points` and `monsters` are accepted aliases. Each light
should name an SRD light kind (`torch`, `brazier`, `lantern`) and the
bright/dim radii in feet. `join_radius_feet` overrides the campaign
initiative join radius.

Trigger kinds:

- `notice` — combat starts when the party and a monster notice each other
- `region` — combat starts when a party member enters the listed cells
- `attack` — reserved for author documentation; attacking already starts
  combat

If `triggers` is omitted, the core keeps the default notice-and-attack
behavior.

Optional `doors` describe doors inside the same map. Each door lists
`cells` for the doorway and `area` for the interior. Doors start closed
unless `closed: false`. While a door is closed, the host hides the area:
those cells stay unseen, and units or containers inside are not visible
or targetable. Opening the door is a host intent and emits the `door_open`
sound key. Closing it emits `door_close`. Once opened, the area stays
revealed even if the door is closed again. Optional `on_open` effects can `set_flag`,
`start_dialogue` with an NPC id, `set_hostile`, `start_combat`, or
`start_encounter`.

Load the new file with `--encounter=` or point a campaign host at that
relative path under `data/`. The C++ loader rejects files that fail the
schema, leave the map, or use an unknown trigger kind.

## Campaign rooms and doors

Room links live in a campaign YAML file validated against
`schemas/v1/campaign.schema.yaml`. Each room names an encounter, entry
spawn points, and doors with cells plus closed or locked state.

`tests/fixtures/briarwatch_manor/campaigns/briarwatch_manor.yaml` connects the entry hall,
dining hall, west gallery, servants hall, chapel, crypt, and sanctum.
Walking onto an open door cell out of initiative loads the next map and
carries the party over. Transitions are refused during initiative. A door can set an optional
`travel_hours`; walking through it then advances the rest clock by that many
hours. The
dining hall west door starts locked; Pell's quest unlocks it into the west
gallery. The chapel north door is hidden until a Perception check finds it.

Set `return_to_origin: true` on an exit door to return to the map and door
through which the party entered. Moving between rooms inside the building keeps
that origin. A building consists of a room with such an exit and every room
reachable from it through doors without this flag, so flag every exit from the
building. An entrance door may name its arrival point with `return_entry`;
otherwise the nearest entry to that entrance is used. The exit's fixed
`to_room` and `to_entry` are used when no origin was recorded, including saves
made before this feature.

## Campaign saves

The C++ core writes a versioned JSON save to a host path chosen by the
consumer. Save version 7 stores party HP, XP,
level, spent resources, inventory and equipment, opened containers, loot
drops, cleared encounters, campaign door states, encounter door reveals,
flags, quests, NPC state, trap state, hidden-door reveals, the ending
outcome, and the current room. Version 1-6 saves migrate on load. Co-op
writes that file on the host.

## Reference room

`tests/fixtures/briarwatch_manor/encounters/manor_entry_hall.yaml` and
the consumer `maps/manor_entry_hall.tscn` are the first room of the original
Briarwatch Manor setting. The hall is dim, lit by a hooded lantern and
torches, and held by a skeleton and a zombie. Later rooms add traps, a
hidden crypt door, and the Briar Steward. No Wizards of the Coast
product-identity names or places are used. See
[traps-legendary-ending.md](traps-legendary-ending.md).

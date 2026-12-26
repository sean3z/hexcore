# Content lint

Hexcore keeps rules in the C++ core. Campaign YAML is validated by the same
loaders the game uses. `hexcore-lint` is a small CLI around that pass. There
is no campaign editor.

## Run the linter

Build the core, then point the tool at a pack or campaign directory:

```bash
cmake -S . -B build-core -G Ninja -DHEXCORE_BUILD_GDEXTENSION=OFF
cmake --build build-core
export HEXCORE_SCHEMA_ROOT="$PWD/schemas/v1"
export HEXCORE_DATA_ROOT="$PWD/data"
./build-core/hexcore-lint --schema-root "$HEXCORE_SCHEMA_ROOT" --data-root "$HEXCORE_DATA_ROOT" data/srd51
./build-core/hexcore-lint --schema-root "$HEXCORE_SCHEMA_ROOT" --data-root "$HEXCORE_DATA_ROOT" tests/fixtures/briarwatch_manor
./build-core/hexcore-lint --schema-root "$HEXCORE_SCHEMA_ROOT" --data-root "$HEXCORE_DATA_ROOT" tests/fixtures/briarwatch_manor.zip

Pass `--asset-root` or set `HEXCORE_ASSET_ROOT` to the consumer asset folder
when lint should check that convention files, override paths, and explicit
`res://` files exist. Missing assets are warnings.
```

The tool loads the pack as a whole: items, loot tables, monsters, characters,
NPCs, dialogue, quests, encounters, and campaigns. Every problem is printed as:

```text
file:line:col: error|warning: message [key.path]
```

The process exits non-zero when any error is present. Warnings, such as a
flag that is read but never set, do not fail the lint by themselves.

## What is checked

- Schema validity, including `optional:` fields, nested keys, unknown keys,
  and duplicate mapping keys
- Cross-references for items, loot tables, monsters, NPCs, dialogue ids and
  nodes, quests, stages, objectives, doors, rooms, maps, and encounters
- Duplicate ids across files and within spawns, rooms, doors, stages,
  objectives, and responses
- Unreachable dialogue nodes
- Quests whose objective target does not exist or can never be produced
- Flags that conditions read but no effect sets
- Referenced assets that are missing (warnings when an asset root is given)
- Unknown model base ids, invalid `model_tint` values, item `model` refs,
  and fallback rows that name a missing base
- Legendary action attacks, trap cells and DCs, lair creature ids, hidden-door
  Perception DCs, and ending boss spawns
- Immersion audio paths, portrait files, lighting colors, and out-of-range
  fog or camera values
- Sound-map schema, `.ogg`/`.wav` cue paths, and missing sound files
- Spell `vfx` delivery, color, impact, linger, and camera-shake values
- Pack `theme` ids and pack-relative Theme `.tres` paths
- Shop ids, stock item refs, and `open_shop` dialogue effects
- Rest permissions (`none`, `short`, `long`) and `rest_interrupt` encounter refs
- Encounter doors: cells, hidden area lists, and `on_open` NPC or encounter refs

The shipped Briarwatch pack is lint-clean.

## Game load

The sample runs the same validation pass when a campaign or encounter starts.
A broken pack does not enter play. The sample shows the errors on a themed
error screen. A headless run prints the errors and quits with a non-zero
code.

Saves are checked on load. Hit points must sit between 0 and max HP, level
must be 1-20, quantities must be non-negative, and item, quest, stage, and
door ids must be known. Duplicate party ids are rejected. `slots_remaining`
must match the character, inventory `next_instance` must stay in range, and a
party `sheet` must parse as a character sheet. YAML and save JSON share the
same 256-level nesting cap.

## Authoring loop

1. Copy `tests/fixtures/briarwatch_manor` and edit the YAML in that pack.
2. Run `hexcore-lint path/to/pack` or `hexcore-lint path/to/pack.zip`.
3. Fix every `error` line. Treat `warning` lines as unfinished wiring.
4. Start the game with `--campaign path/to/pack` only after the pack is clean.

See [npcs-dialogue-quests.md](npcs-dialogue-quests.md) for NPC, dialogue, and
quest fields, and [maps-and-encounters.md](maps-and-encounters.md) for rooms
and doors.

# Getting started

The Hexcore API is 0.x and unstable.

This walks from an empty checkout to walking in an area and entering
combat. Hexcore is a framework. It is not a campaign editor.

## 1. Build Hexcore

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DHEXCORE_GDEXTENSION_OUTPUT_DIR="$PWD/gdextension/bin"
cmake --build build
```

## 2. Start from the template

Copy `templates/starter/` or point a Godot 4.5 project at it. Use Hexcore
as a submodule or a sibling path.

```bash
export HEXCORE_ROOT=/path/to/hexcore
export HEXCORE_GAME_ROOT=/path/to/templates/starter
export HEXCORE_SCHEMA_ROOT="$HEXCORE_ROOT/schemas/v1"
export HEXCORE_DATA_ROOT="$HEXCORE_ROOT/data"
export HEXCORE_ASSET_ROOT="$HEXCORE_GAME_ROOT"
export HEXCORE_BUILD_DIR="$HEXCORE_ROOT/build-starter"
```

From the starter project:

```bash
tools/build.sh
tools/check.sh
```

`tools/build.sh` passes `-DHEXCORE_GDEXTENSION_OUTPUT_DIR` so the library
lands in the starter `bin/` folder.

## 3. Load plain YAML

The starter ships `res://data/rules.yaml`. Content folders can live under
`res://data` or come from `HEXCORE_DATA_ROOT`. No `.hxpak` is required.

```gdscript
Hexcore.packs.load_content(game_root, data_root, cache_dir)
Hexcore.combat.start_encounter(data_root, "srd51/encounters/sample_exploration.yaml", 7)
```

## 4. Walk the area

The starter scene `main.tscn` drops the area nodes into one hall:

- `HexcoreArea`
- `HexcoreSpawnPoint`
- `HexcoreActorSpawn`
- `HexcoreEncounterTrigger`
- `HexcoreDoor`
- `HexcoreAreaLink`
- `HexcoreCombatGrid`

Out of combat the party explores in continuous space:

```gdscript
Hexcore.combat.submit_explore_move("fighter", "player-1", 22.0, 12.0)
Hexcore.combat.advance_exploration(0.25)
```

## 5. Enter combat in place

Fire the encounter trigger. Combat starts where the party stands. There is
no scene swap.

```gdscript
$Area/Ambush.fire()
```

A co-op player outside the combat bubble joins at the next round after
stepping inside. When combat ends, play returns to free exploration.

## 6. Assets

Put consumer art under the `Hexcore.assets` convention, or override a path
in `assets.yaml`. The starter ships placeholder files only.

See [api.md](api.md) for every `Hexcore` sub-object method and signal.

## Player build

A player build contains the game executable, its libraries, the `.pck`, and
optional `.hxpak` packs. Hexcore reads `res://` content through Godot and
loads `packs/srd51.hxpak` from beside the executable or from `res://packs`.
Schemas are embedded in the GDExtension, so a player build does not need a
loose `schemas/` or `data/` folder and does not need `HEXCORE_SCHEMA_ROOT`,
`HEXCORE_DATA_ROOT`, `HEXCORE_GAME_ROOT`, or `HEXCORE_ASSET_ROOT`.
`HEXCORE_EXTRAS_DIR` is only for optional paid extras. Editor runs still
read the project folder.

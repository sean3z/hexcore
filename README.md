# Hexcore

<p align="center">
  <img src="assets/branding/hexcore-logo.png" alt="Hexcore" width="160">
</p>

Hexcore is an open-source, 5E-compatible rules framework for Godot 4.5. It
implements the 2014 rules published in SRD 5.1 so developers can build
turn-based party campaigns, including paid campaigns.

Hexcore is a slim framework. It is not a game and not a campaign editor.

## Quickstart

A game consumes Hexcore as a submodule. The game owns the Godot project,
campaign packs, maps, and art. Hexcore owns the rules engine, SRD data,
schemas, lint, and the GDExtension.

From a source checkout:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-16 \
  -DHEXCORE_GDEXTENSION_OUTPUT_DIR="$PWD/gdextension/bin"
cmake --build build
```

A consumer sets these before mounting, linting, or packaging:

```bash
export HEXCORE_ROOT=/path/to/hexcore
export HEXCORE_GAME_ROOT=/path/to/consumer
export HEXCORE_SCHEMA_ROOT="$HEXCORE_ROOT/schemas/v1"
export HEXCORE_DATA_ROOT="$HEXCORE_ROOT/data"
export HEXCORE_ASSET_ROOT=/path/to/consumer/game
export HEXCORE_CAMPAIGN_ROOT=/path/to/consumer/campaign
export HEXCORE_BUILD_DIR=/path/to/build
```

Default campaign search is `$HEXCORE_GAME_ROOT/campaign`, plus
`tests/fixtures` when that folder exists. `hexcore-lint` also accepts
`--schema-root`, `--data-root`, and `--asset-root`.

The default content path loads plain YAML from `res://data`: `rules.yaml`
plus content folders such as `srd51/` or the content folders themselves.
No `.hxpak` is required. `Hexcore.packs.load_content` mounts that tree.
`Hexcore.packs.mount` remains the opt-in path for a folder, zip, or
`.hxpak`. A signed pack keeps the current verification rules. An unsigned
pack still loads as Modded.

## Getting started

The Hexcore API is 0.x and unstable. Start from
[docs/getting-started.md](docs/getting-started.md) and the slim project in
[`templates/starter/`](templates/starter/). Every singleton method, signal,
and area node is listed in [docs/api.md](docs/api.md).

## Releasing

Hexcore releases are SDK zips for Linux x86_64 and Windows x86_64. See
[docs/releasing.md](docs/releasing.md). Player builds of a game are the
consumer's job. The demo player build lives in `hexcore-campaign`.

## Architecture

The framework boundary is documented in [docs/architecture.md](docs/architecture.md).

- **`core/`** — C++26 rules engine with no Godot dependency. Deterministic and
  covered by `ctest`.
- **`gdextension/`** — thin GDExtension layer built with godot-cpp, pinned to
  Godot 4.5 (`godot-4.5-stable`).
- **`data/srd51/`** — SRD 5.1 content as YAML: creatures from CR 1/8 to 4,
  spells through 5th level, all 12 class tables through level 20, races,
  backgrounds, three level-3 PCs, and encounters. The 5e-bits/5e-database
  project is a possible later conversion source and is not imported here.
- **`schemas/`** — versioned YAML schemas used to validate content.
- **`tests/`** — core unit tests.
- **`examples/`** — campaign `rules.yaml` and notes.
- **`tests/fixtures/`** — Briarwatch Manor and Goblin Den test packs.

The playable game and Mothwick Vale live in the consumer repository.

Rules extensibility uses modifiers hooked to events. For example, a modifier
can listen for an attack roll and add `1d4`.

Dice come from a seeded generator owned by the host. Every roll is logged.

Host-authoritative co-op supports a configurable slot count of up to six
players. This slice is tested with two. Clients send versioned intents; the
host validates `player_id` and control ownership, rolls every die, and
replicates filtered snapshots and deltas. Fog of war is per player by
default: each client receives only what its claimed characters can see.
AI companions contribute vision to the player they follow, or to nobody if
unassigned. Set `shared_party_vision: true` in `rules.yaml` for BG3-style
shared party vision.

Optional rules are limited to those in the 2014 books and are toggled in a
per-campaign `rules.yaml`. Homebrew is out of scope for v1. The sample
campaign leaves DMG flanking off. Spell slots, upcasting, concentration,
reactions, surprise, Hide, cover, rests, and the listed class features are
data-driven from the SRD 5.1 YAML pack.

## Requirements

- CMake 3.30 or newer
- A C++26 compiler
- Python 3 (needed by godot-cpp)
- Git
- Network access on first configure, to fetch rapidyaml and godot-cpp

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Ninja is optional (`-G Ninja`). The first configure fetches rapidyaml
v0.16.0 and godot-cpp `godot-4.5-stable`.

That configures the core, the unit tests, and the GDExtension. The extension
library is written to `gdextension/bin/`.

Core and tests only:

```bash
cmake -S . -B build-core -G Ninja -DHEXCORE_BUILD_GDEXTENSION=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

## Using the extension

Copy or point a Godot 4.5 project at `gdextension/hexcore.gdextension` and the
matching library in `gdextension/bin/`. The registered `HexcoreDice` class
exposes seeded rolling:

```gdscript
var dice = HexcoreDice.new()
dice.set_seed(42)
var result = dice.roll("1d20+5 adv")
print(result.total)
```

`HexcoreEncounter` is the host-side session. Out of initiative the party
explores in continuous space; clients still submit intents. Combat starts
when an enemy notices the party or a player attacks, or when a
`HexcoreEncounterTrigger` starts in-place combat where the party stands.
A co-op player outside the combat bubble joins at the next round after
stepping inside. Only creatures inside
the combat join radius (default 30 ft, with line of sight) or who are
noticed roll initiative. A late joiner is inserted into the existing order
and acts this round if that slot has not passed, otherwise next round.

```gdscript
var encounter = HexcoreEncounter.new()
encounter.start_sample(data_root, 42)
encounter.submit_explore_move("fighter", "player-1", 22.0, 12.5)
encounter.advance_exploration(0.25)
encounter.submit_attack("fighter", "goblin-1", "Longsword")
```

Run the consumer game after building the extension and pointing the Godot
project at it. Two-player listen-server co-op uses the same host-authoritative
session. Each player claims a character in the lobby and readies up. NAT
traversal and Steam networking are not in this slice.

Character creation and leveling live in the C++ core. A draft names race and
subrace, class, background, ability scores (standard array, 27-point buy, or
4d6-drop-lowest on the host dice), skills, starting equipment, and spells.
The host validates co-op drafts for claimed lobby characters. Leveling runs
from 1 to 20 for every shipped class. Multiclassing stays behind the
`optional.multiclassing` switch. Feats stay behind the `rules.yaml` switch.

## UI

Hexcore ships no UI scenes, Theme resources, fonts, or HUD palettes. The
consumer owns those files. Pack `theme` ids and pack-relative `.tres` paths
are documented in [docs/theming.md](docs/theming.md) and
[docs/ui-theming.md](docs/ui-theming.md).

## License

Hexcore source is licensed under the Apache License, Version 2.0. See
[LICENSE](LICENSE).

SRD 5.1 material is used under CC-BY-4.0. The required attribution is in
[NOTICE](NOTICE).

Hexcore ships no game art, Theme resources, fonts, UI scenes, or sounds.
The consumer owns models, portraits, icons, and sounds under its asset root. `Hexcore.assets` resolves ids by convention:

- models: `res://assets/models/<id>.glb`
- spells: `res://assets/spells/<id>.png`
- portraits: `res://assets/icons/portraits/<id>.png`
- icons: `res://assets/icons/<kind>/<id>.png`
- sounds: `res://assets/sounds/<id>.ogg`

Icon kinds are `portraits`, `items`, `conditions`, `actions`, `abilities`,
`schools`, and `ui`. An optional `$HEXCORE_ASSET_ROOT/assets.yaml` map can
override a path per id. A missing id returns a placeholder and a warning.
`Hexcore.assets.find_missing()` lists content ids with no asset.
`Hexcore.packs.resolve_model` remains as a thin wrapper over assets.
Race, class, and creature YAML `model` fields name a shared base id. See
[docs/models.md](docs/models.md). A monster with no model uses the type and
size fallback instead of a capsule. Pack authors, licenses, and source URLs
for consumer art belong in the consumer repository.

Maps are editor-built scenes. Drop `HexcoreArea`, spawn, trigger, door,
link, and combat-grid nodes into the scene. Legacy YAML rooms still load.
Encounters name the scene, spawns, monsters, lights, triggers, and join
radius in YAML. Campaign YAML links rooms with
doors, entry spawns, and locked or closed state. See
[docs/maps-and-encounters.md](docs/maps-and-encounters.md). NPCs, branching
dialogue, and quests are documented in
[docs/npcs-dialogue-quests.md](docs/npcs-dialogue-quests.md). Traps, hidden
doors, legendary actions, and the manor ending are documented in
[docs/traps-legendary-ending.md](docs/traps-legendary-ending.md). Room audio,
read-aloud text, lighting, and portraits are documented in
[docs/immersion.md](docs/immersion.md). Sound-effect mapping is documented in
[docs/audio.md](docs/audio.md). Spell visual effects are documented in
[docs/spell-vfx.md](docs/spell-vfx.md). Validate a pack
with `hexcore-lint` before loading it; see
[docs/content-lint.md](docs/content-lint.md). Set `HEXCORE_ASSET_ROOT` to the consumer folder that holds `res://` assets.
Without that root, lint skips asset file checks. When the root is set, missing
assets are warnings. A 15-minute YAML walkthrough is
[docs/your-first-campaign.md](docs/your-first-campaign.md). The multi-session demo is
[docs/demo-campaign.md](docs/demo-campaign.md). Player controls and settings are in
[docs/controls-and-settings.md](docs/controls-and-settings.md). Co-op connection problems are in
[docs/coop-troubleshooting.md](docs/coop-troubleshooting.md). Implemented spells, conditions, traits, and actions are listed in
[docs/implemented-rules.md](docs/implemented-rules.md).

This work is 5E compatible.

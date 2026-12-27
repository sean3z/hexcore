# Architecture

Hexcore is a framework. A separate game repository consumes it and owns the
playable campaign. The current consumer is `hexcore-campaign`. It takes
Hexcore as a git submodule. The game project lives in `game/`, and the
campaign packs live in `campaign/`.

The API is 0.x and unstable until that campaign proves it.

Briarwatch Manor and Goblin Den live in `tests/fixtures/`.

## Hexcore owns

- C++ rules, combat, grid, saves, and networking.
- SRD 5.1 data. Model and art fields in that data are ids only.
- Versioned YAML schemas and `hexcore-lint`.
- Plain YAML content from a data root: `rules.yaml` plus content folders.
  The default play path does not need an `.hxpak`.
- An optional `.hxpak` mod loader with signing and a Modded flag. Mounting a
  signed pack, or loading an unsigned pack flagged Modded, is opt-in through
  `Hexcore.packs`.
- A single `Hexcore` engine singleton with sub-objects:
  `dice`, `rules`, `content`, `party`, `combat`, `areas`, `saves`, `net`,
  `packs`, and `assets`.
- Those sub-objects share one live dice engine, catalog, pack, and combat
  session. `rules` and `party` are the same creator. `content` and `packs`
  are the same pack object. `areas` and `saves` act on the live combat
  session. `assets.resolve_model` resolves a model id.
- Signals on those sub-objects, emitted from the C++ core:
  `Hexcore.combat.started`, `ended`, and `turn_started`;
  `Hexcore.areas.trigger_fired`, `door_opened`, `door_closed`, and
  `dialogue_started`;
  `Hexcore.party.quest_started`, `quest_advanced`, `quest_completed`,
  `rest_started`, and `rest_completed`.
- Standalone `HexcoreEncounter`, `HexcoreCreator`, `HexcorePack`, and
  `HexcoreSession` objects keep their own state.
- Asset lookup by id through a folder convention under the consumer asset
  root, with an optional `assets.yaml` override map:
  `res://assets/models/<id>.glb`,
  `res://assets/spells/<id>.png`,
  `res://assets/icons/portraits/<id>.png`,
  `res://assets/icons/<kind>/<id>.png`,
  and `res://assets/sounds/<id>.ogg`.
  Icon kinds are `portraits`, `items`, `conditions`, `actions`, `abilities`,
  `schools`, and `ui`. A missing id returns a placeholder
  (`res://assets/placeholders/model.glb`, `spell.png`, `icon.png`, or
  `sound.ogg`) and a warning. `Hexcore.assets.find_missing()` lists content
  ids with no asset. `hexcore-lint` warns, and does not error, about missing
  assets when an asset root is given. `Hexcore.packs.resolve_model` is a
  thin wrapper over `Hexcore.assets`.
- Pack `theme` ids and pack-relative Theme `.tres` paths. Hexcore treats
  those ids as opaque and does not ship Theme resources, fonts, or UI
  scenes.
- A public campaign-map API in `hexcore/campaign_map.hpp`.
- Native area nodes: `HexcoreArea`, `HexcoreSpawnPoint`, `HexcoreActorSpawn`,
  `HexcoreEncounterTrigger`, `HexcoreDoor`, `HexcoreAreaLink`, and
  `HexcoreCombatGrid`. A consumer drops these into an editor-built area.
  `HexcoreArea` registers with `Hexcore.areas`. Triggers fire
  `Hexcore.areas.trigger_fired`. Doors fire `door_opened` and `door_closed`.
  Area links request a transition. `HexcoreCombatGrid` derives a 5 ft grid
  from the area bounds or navmesh samples. Legacy YAML rooms still load.
- In-place combat starts from an encounter trigger where the party stands.
  The combat bubble includes nearby party members and enemies. A co-op
  player outside the bubble is not pulled into initiative until they step
  inside, then joins at the next round. Movement inside the bubble is
  snapped to the 5 ft grid. Combat ends back in free exploration and fires
  the `Hexcore.combat` signals.
- Optional native helpers, such as a camera rig, with no styling.
- A blank starter template in `templates/starter/`. The API is 0.x and
  unstable.
- Player builds load `res://` content through Godot and `.hxpak` packs from
  beside the executable or `res://packs`. Runtime schemas are embedded.
- SDK-only releases. `tools/package_release.sh` writes one zip per
  platform with the GDExtension, lint and pack tools, schemas, SRD data,
  the starter template, docs, and licenses. See
  [releasing.md](releasing.md).

Callers pass the consumer game root, schema root, and data root explicitly.
Hexcore does not choose a default campaign pack and does not assume a
`sample/` directory. Default campaign search is `game_root/campaign`, plus
`tests/fixtures` for tests.

Hexcore ships no game art, Theme `.tres` files, fonts, UI scenes, or
sounds. Framework branding under `assets/branding/` is the only image set
that remains. Test fixtures may keep a minimal model file when a test
needs one.

## The consumer owns

- The Godot game project.
- Mothwick Vale and other campaign packs.
- The campaign map and its schemas.
- Area scenes.
- Art, audio, fonts, UI scenes, and Themes.
- Paid KayKit extras, located through `HEXCORE_EXTRAS_DIR`.
- Player builds of the game. The demo player build lives in
  `hexcore-campaign`.

## Co-op

In-place combat uses a combat bubble. A player outside that bubble is not
pulled into initiative until they step inside.

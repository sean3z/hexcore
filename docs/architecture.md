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
- An optional `.hxpak` mod loader with signing and a Modded flag.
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
- Asset lookup by id through a folder convention, with optional overrides.
  A missing asset uses a placeholder and a lint warning.
- A public campaign-map API in `hexcore/campaign_map.hpp`.
- Area scene node types.
- An optional camera rig helper.
- A blank starter template.

Callers pass the consumer game root, schema root, and data root explicitly.
Hexcore does not choose a default campaign pack and does not assume a
`sample/` directory. Default campaign search is `game_root/campaign`, plus
`tests/fixtures` for tests.

## The consumer owns

- The Godot game project.
- Mothwick Vale and other campaign packs.
- The campaign map and its schemas.
- Area scenes.
- Art, audio, and Themes.
- Paid KayKit extras, located through `HEXCORE_EXTRAS_DIR`.

## Co-op

In-place combat uses a combat bubble. A player outside that bubble is not
pulled into initiative until they step inside.

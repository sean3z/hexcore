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
- Signals on those sub-objects, for example `Hexcore.combat.started`.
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

# Architecture

Hexcore is a framework. A separate game repository consumes it and owns the
playable campaign. The placeholder name for that game repository is
`hexcore-campaign`. It will be created later and will take Hexcore as a git
submodule.

The API is 0.x and unstable until that campaign proves it.

Briarwatch Manor and Goblin Den live in `tests/fixtures/`. Mothwick Vale is
staged in `campaign/` until the game repository exists. Campaign map lint
sources and schemas are staged in `campaign/` and are not part of the core
build.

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
- Area scene node types.
- An optional camera rig helper.
- A blank starter template.

Callers pass pack paths, data roots, and campaign or encounter paths
explicitly. Hexcore does not choose a default campaign pack and does not
assume a `sample/` directory.

## hexcore-campaign owns

- `sample/` game code.
- Mothwick Vale.
- The campaign map.
- Area scenes.
- Art, audio, and Themes.
- Paid KayKit extras, located through `HEXCORE_EXTRAS_DIR`.

Briarwatch Manor and Goblin Den remain in this repository as test-only
fixtures.

## Co-op

In-place combat uses a combat bubble. A player outside that bubble is not
pulled into initiative until they step inside.

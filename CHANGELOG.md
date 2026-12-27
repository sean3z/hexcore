# Changelog

## Unreleased

- Hexcore is a framework repository. The playable game lives in the consumer.
- Assets resolve by id through `Hexcore.assets`. Hexcore ships no game art.
- Plain YAML content loads from `res://data` with no `.hxpak` required.
- Native area nodes and in-place combat bubbles.
- Starter template and `docs/getting-started.md` / `docs/api.md`.
- SDK-only release zips for Linux x86_64 and Windows x86_64.
- Leftover all-in-one game tests, player docs, and sample export paths removed.
- 0.x API names cleaned up, with deprecated aliases listed in `docs/api.md`.
- Player builds mount `.hxpak` packs with no environment variables. Schemas
  are embedded, and runtime reads go through Godot `res://` paths.

## v0.1.3

- Windows playability, cheaper 3D, and a scaling HUD (#33)
- Exploration frame-time budget and cheaper nameplate updates (#34)
- Exploration camera polish while zoomed out (#35)
- Exploration look pass for Briarwatch rooms (#36)
- Look tuning for exploration grading and rest icons (#37)
- Signed content packs instead of loose player YAML (#38)
- SRD 5.1 pack staged under its own id (#39)
- Campaign save slots, spell effects, conditions, and combat rules (#40)
- Combat aiming, reactions, tooltips, lighting, and table UX (#42)
- Co-op rejoin, host-disconnect notice, text chat, and map pings (#43)
- Settings for key rebinding, text scale, window mode, graphics, bus volume, colorblind palettes, and captions
- Campaign packs can ship data-only map scenes inside a `.hxpak`
- Pack map scenes must be text `.tscn` files with allowlisted resources and no scripts
- `hexcore-pack keygen` writes an Ed25519 keypair
- Character levels 6-20, multiclassing behind `optional.multiclassing`, and higher-level spell slots
- Halfling Nimbleness, Dragonborn Breath Weapon, and Shadow Stealth
- Additional SRD creatures in the CR 1-4 band
- Release packaging uses Python zipfile and requires `HEXCORE_SIGNING_KEY` unless `--dev` is passed

## v0.1.2

- Exploration no longer rebuilds nameplate fonts and HP bars every frame
- Headless frame-time check fails if exploration CPU time exceeds 8 ms
- Windows and Linux exports fail when the log has script, parse, or GDExtension errors
- Party select uses a scaling layout and Unassigned slots that open character selection
- Exploration uses a shadow budget, visibility ranges, chunk culling, and cheaper lighting
- Area loads show progress instead of freezing the window
- HUD panels wrap and stay on screen at 1280x720, 1920x1080, and 2560x1440
- F3 shows a performance overlay and writes renderer details to user://logs

## v0.1.1

- Player campaign list no longer repeats the same folder
- Boot and new-game loads show a progress screen
- Exported players load HUD YAML so New Game can start

## v0.1.0

First playable Hexcore slice.

- Runtime campaign packs: folder or `.zip` from `campaigns/` or `--campaign`
- Base SRD 5.1 content ships with the game; packs add or override entries by id
- Runtime YAML and `.glb` loading, optional `.pck` screens
- `hexcore-lint` runs on every pack before play
- Briarwatch Manor ships as the example pack
- Goblin Den ships as a second example pack
- Room immersion: ambient audio, music, read-aloud text, camera entry, lighting
- Portraits on dialogue and the initiative bar
- Billboarded unit health bars with Theme colors
- Unit name labels and health bars draw on top of level geometry
- Title screen campaign picker, host, and join
- Player-facing co-op errors when no host answers, and for version mismatch
- Linux and Windows player builds, author SDK zip, and SRD / KayKit credits
- SRD 5.1 levels 1-5 content and the Goblin Den YAML campaign
- Second shipped Theme (`parchment`) and pack.yaml theme selection
- Per-character gold, shops, and the Mothwick Vale demo campaign
- Party rest ready-checks, Hit Dice spending, room rest limits, and rest interrupts
- Mothwick Vale outdoor maps dressed with KayKit forest props, optional extras terrain, and visible equipped weapons
- Data-driven sound effects, SFX volume, and tavern, village, and forest-night ambience
- Inn taproom bartender, named patrons, and closed-door guest-room visibility with an `on_door_open` hook
- Structured spell events, SRD spell VFX defaults, and sample spell particles

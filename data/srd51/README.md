# SRD 5.1 sample pack

This directory holds SRD 5.1 content used by the loader tests and the
sample: creatures from CR 1/8 to 4, spells through 3rd level, all 12 class
tables through level 20, races, backgrounds, lights, three level-3 player
characters, a skirmish encounter, and a darker exploration ambush.
Briarwatch Manor lives in `tests/fixtures/briarwatch_manor` and Goblin Den lives
in `tests/fixtures/goblin_den` as runtime campaign packs. Encounter YAML names a
map scene, spawn points, monsters, lights, triggers, and the initiative
radius. Spell YAML records ritual, concentration, upcasting, and cantrip
scaling. Class tables include level features, skill lists, and starting
equipment for every SRD class. SRD 5.1 publishes only the Acolyte
background; the pack also includes original-setting backgrounds that use
SRD skills and equipment. Hexcore does not import the 5e-bits/5e-database
project in this revision.

Race, class, and creature YAML may set an optional `model` base id or
path. Bases live in `model_bases/`. A creature with no model uses
`model_fallbacks.yaml`. See `docs/models.md` and `assets/CREDITS.md`.

Weapons, armor, shields, and consumables live in `items/`. Encounter YAML
can place `containers` that reference `loot/` tables. Creatures may name a
`loot_table` for drops. NPCs, dialogue graphs, and quests live in `npcs/`,
`dialogue/`, and `quests/`.

See the repository NOTICE file for the required SRD 5.1 attribution.

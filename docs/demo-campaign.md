# Mothwick Vale demo campaign

Mothwick Vale is a multi-session demo pack for a party of up to six, levels 1
to 5. It lives in [`examples/mothwick_vale`](../examples/mothwick_vale) and
loads like the other runtime packs:

```bash
hexcore-lint examples/mothwick_vale
godot --path sample -- --campaign examples/mothwick_vale --demo-party
```

The pack uses the parchment Theme, CC0 room audio, and optional KayKit EXTRA
model bases (`druid`, `engineer`, `barbarian_large`, forest color variants,
modular hills, and glowing weapons). Those bases fall back through
`data/srd51/model_fallbacks.yaml` when the paid extras are not on disk.
Town square, market, pasture, campsite, and mill yard use KayKit Forest
Nature trees, bushes, grass, and rocks. Square and market also place
standalone medieval houses, a tavern, market stalls, a well, fences, and
barrels. The inn taproom has a bar, stools, dining tables, and a hearth,
lit by candles and lanterns. A south stair climbs to the upstairs guest
rooms, where beds, dressers, and a long rest wait. Characters hold the
equipped SRD weapon or shield mesh.

NPC YAML can set optional `ambient: true` for a background figure that
does not talk, `pose: sit` or `pose: idle`, and `facing` in degrees. A
sit pose snaps the figure onto the nearest free stool or chair, faces the
bar, table, or hearth, and plays `Sit_Chair_Idle` when the mesh has that
clip. If the mesh has no sit clip, the figure is lowered onto the seat
and posed. Town NPCs that are not hostile never show hit points.
Ambient figures show a name on hover or when a party member is nearby.

## Town hub

The party starts in **Mothwick Square**.

| Room | Role |
| --- | --- |
| Town Square | Reeve Harl starts the main quest. Sera offers the pasture side quest. |
| Market | Tovin opens the market shop. |
| Inn | Hesta tends the bar from behind the counter. Branna keeps the pantry shop and a short rest. Named patrons sit at the bar, tables, and hearth. Odo the carter offers a rumor about the mill cellar and the unlit lanterns. |
| Inn Upstairs | Guest rooms stay hidden behind closed doors until opened. Ulric the guest shouts if his door is opened. A long rest is safe here. |
| Chapel | Caldra starts the relic side quest. |
| Pasture | Wolves for Sera's side quest. |
| Campsite | A long rest is allowed, with a chance the host rolls a wolf interrupt. |
| Mill Yard | Joss starts the missing-apprentice side quest. |

Each character keeps their own gold. Shops charge the buyer and credit the
seller. Gold can be handed to another party member from the Shop screen.

## Main quest

**The Unlit Lanterns** runs east from the square:

1. Mill Cellar — kobolds, a snare, the mill captain
2. Barrow Gate and Thorn Barrow — skeletons, a pit, a needle trap
3. Salt Cistern and Cistern Deep — lizardfolk and a cistern keeper
4. Spire Approach and Unlit Spire — cultists and the Lantern Warden

Locked doors open as each main-quest stage completes. Quest experience is
awarded with `award_xp` so a demo party reaches about level 5 by the finale.

## Side quests

- **Wolves on the Pasture** — drive off the pasture wolves
- **The Chapel Relic** — recover Caldra's relic from the barrow
- **The Missing Apprentice** — recover Joss's satchel from the mill cellar

## Ending

When the Lantern Warden falls, the victory screen shows an epilogue. After the
cistern is clear, Reeve Harl can be asked whether the party will bind the
lantern or break it. That choice changes the ending title and epilogue.

## Counts

- 15 rooms
- 4 main-quest locations east of town, plus the town hub
- 3 side quests
- 2 shops
- 6 NPCs with branching dialogue, plus named taproom patrons, the bartender, and one upstairs guest

# Your first campaign

This guide builds **Goblin Den**, a tiny runtime pack, in about 15 minutes.
You edit YAML only. The game loads the pack from `campaigns/` or `--campaign`
with no recompile.

The finished pack lives in [`tests/fixtures/goblin_den`](../tests/fixtures/goblin_den).
It reuses consumer map scenes and the shared model bases in
[models.md](models.md).

## 1. Copy the folder

From a source checkout:

```bash
cp -a tests/fixtures/goblin_den campaigns/my_den
```

On Windows:

```bat
xcopy /E /I examples\goblin_den campaigns\my_den
```

You can also start from an empty folder. Goblin Den is the shorter example.

## 2. Edit pack.yaml

Open `campaigns/my_den/pack.yaml` and give the pack a new id and name:

```yaml
schema_version: 1
id: my_den
name: My Den
version: 0.1.0
campaign: campaigns/goblin_den.yaml
theme: parchment
```

Goblin Den uses the parchment Theme. Omit `theme`, or set `theme: gothic`,
to keep the default dark gothic look. A pack can also ship its own Theme
`.tres`. See [theming.md](theming.md).

A consumer title screen can list every pack it finds.

## 3. Add a room

`campaigns/goblin_den.yaml` names the start room and the doors between rooms.
Each room points at an encounter file:

```yaml
- id: den_mouth
  name: Den Mouth
  encounter: srd51/encounters/den_mouth.yaml
  entries:
    - {id: start, x: 1, y: 6}
```

The encounter names a consumer map scene. Goblin Den uses
`res://maps/sample_skirmish.tscn` for the mouth, `sample_exploration.tscn` for
the tunnel, and `manor_entry_hall.tscn` for the chief cave.

## 4. Place monsters

Spawn SRD creatures by file path. Shared bases dress them automatically:

```yaml
enemies:
  - {file: creatures/goblin.yaml, id: goblin-1, x: 16, y: 5}
  - {file: creatures/goblin.yaml, id: goblin-2, x: 16, y: 8}
```

A goblin with `model: goblin` uses the shared goblin base. The tunnel also
holds one snare trap. The last room holds a bugbear chief and a loot chest.

## 5. Add dialogue

Place Mira in the mouth, then write a short graph:

```yaml
npcs:
  - {file: npcs/mira.yaml, id: mira, x: 3, y: 6}
```

```yaml
nodes:
  - id: greet
    speaker: Mira
    text: "Goblins took the east cave. Clear them and the den is yours."
    effects: [{type: start_quest, key: goblin_den.quest.clear_den}]
```

Click Mira outside initiative to talk. The quest completes when the chief
falls.

## 6. Run hexcore-lint

```bash
hexcore-lint campaigns/my_den
```

Fix every `error` line. The game runs the same loaders and refuses a broken
pack. See [content-lint.md](content-lint.md).

## 7. Launch

Drop the folder into `campaigns/` next to the game and pick it on the title
screen, or launch it directly:

Launch the consumer game with `--campaign campaigns/my_den`.

From a source checkout, build the GDExtension first. See the repository
README.

## Shops and gold

Each character carries their own purse in gold, silver, and copper. The host
logs every change. Base SRD items list an optional `cost` in gp/sp/cp.

A shop is a YAML file under `shops/`:

```yaml
schema_version: 1
id: my_campaign.shop.stall
name: Market Stall
buy_markup: 1.0
sell_ratio: 0.5
stock:
  - item: potion_of_healing
    quantity: 4
  - item: antitoxin
    infinite: true
    price:
      gp: 40
    conditions:
      - kind: flag
        key: mill_cleared
```

`buy_markup` defaults to 1.0. `sell_ratio` defaults to 0.5, so the shop buys
goods back at half the item cost. Stock can be a finite quantity or
`infinite: true`. An optional `price` overrides the item cost. Optional
`conditions` hide a row until a flag, quest, item, or gold check passes.

Any NPC can open a shop from dialogue:

```yaml
effects:
  - type: open_shop
    key: my_campaign.shop.stall
```

The Shop screen lists buy and sell rows, shows the active character's gold,
and can hand gold to another party member. `hexcore-lint` checks shop ids and
stock item refs.

Dialogue can also move gold:

```yaml
- type: give_gold
  gp: 5
  each: true
- type: take_gold
  gp: 2
- kind: gold
  min: 5
```

`give_gold` and `take_gold` target the speaking character by default. Set
`split: true` to divide the amount evenly among the party, with the remainder
going to the speaker, or `each: true` to give or take the full amount from
every member. A `gold` condition uses `min` as gold pieces of that
character's purse. Loot tables may include a `gold` map; picked-up loot gold
splits evenly among the party, with the remainder going to the character who
picked it up.

## Resting

Any player can propose a short or long rest from the exploration bar. In
solo play the rest starts immediately. In co-op every connected player gets
a ready-check; the rest starts only when all accept. A decline cancels it,
and the host can cancel.

A short rest asks each player how many of their own Hit Dice to spend. The
host rolls each die plus Constitution, then recharges short-rest features.
A long rest follows SRD limits: once per 24 in-game hours, and the
character must have at least 1 hit point.

The rest clock counts the hours since the last long rest started. A short
rest adds 1 hour and a long rest adds 8 hours. Nothing else moves the clock
unless the game advances it: call `advance_time(hours)` on the combat
object, or set an optional `travel_hours` on a campaign door so walking
through that door advances the clock by that many hours. `advance_time`
emits the `time_advanced` signal on `Hexcore.party`, with the hours added as
`subject` and the new clock value as `detail`.

Rooms and encounters can set rest permissions:

```yaml
rest: long
rest_interrupt:
  encounter: srd51/encounters/campsite_interrupt.yaml
  chance: 25
```

`rest` is `none`, `short`, or `long`. When omitted, a room allows a short
rest only. Town, inn, and campsite rooms should set `rest: long`. An
optional `rest_interrupt` rolls on the host after the rest; `chance` is a
percent from 0 to 100. The consumer rest screen is styled only through the
Theme.

## Next steps

- [campaign-packs.md](campaign-packs.md) — pack layout, merge rules, and zip limits
- [getting-started-authors.md](getting-started-authors.md) — SDK install and lint
- [models.md](models.md) — shared monster and class bases
- [maps-and-encounters.md](maps-and-encounters.md) — rooms, doors, and encounter YAML
- [npcs-dialogue-quests.md](npcs-dialogue-quests.md) — NPCs, dialogue, and quests
- [theming.md](theming.md) — shipped Themes, pack selection, and custom Themes
- [content-lint.md](content-lint.md) — lint errors and save checks
- [../tests/fixtures/briarwatch_manor](../tests/fixtures/briarwatch_manor) — the larger example pack

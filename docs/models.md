# Shared model bases

Campaign authors can dress a monster or class by naming a base in YAML.
The C++ core resolves that base to a shipped mesh, then applies optional
`model_tint`, `model_scale`, `model_width`, and `model_keep`.

A monster with no `model` uses the type and size fallback table in
`data/srd51/model_fallbacks.yaml`. The sample no longer drops those
creatures onto a capsule.

## Authoring

```yaml
model: goblin
model_tint: "#6d8a3c"
model_scale: 0.42
```

`model` may be:

- a base id from the tables below
- a `res://assets/...` path shipped with the game
- a pack-relative `.glb` such as `models/briar_steward.glb`

`hexcore-lint` reports `unknown model id: ...` when a base id is not in
the catalog. Tint values must be `#RGB`, `#RRGGBB`, or `#RRGGBBAA`.
Scale and width must be finite and positive.

Packs can add bases under `model_bases/` and override
`model_fallbacks.yaml`.

## Paid KayKit extras

`tools/package_release.sh` can fold the paid KayKit EXTRA zips into a
release when they are already on disk:

```bash
HEXCORE_EXTRAS_DIR=/path/to/hexcore-extras tools/package_release.sh
tools/package_release.sh --extras /path/to/hexcore-extras
```

The folder must contain `kaykit/KayKit_Adventurers_2.0_EXTRA.zip` and
`kaykit/KayKit_Dungeon_Pack_1.1_EXTRA.zip`. Packaging extracts the Druid,
Engineer, and large Barbarian bodies, alternate adventurer textures, and
dungeon props that are not already shipped, into
`assets/kaykit/extras/` in the release zip only. Those files stay out of
git.

Optional bases `druid`, `engineer`, `barbarian_large`, `dungeon_stool`,
and `dungeon_bar` point at that extras path. `model_fallbacks.yaml` maps
each one to a free base, so a missing extras mesh resolves to the current
free body or prop. Without the extras folder, packaging matches the free
release.

## Class bodies

All 12 SRD classes share four KayKit adventurer bodies. Gear and color
live on the class YAML.

| Class | Base | Tint | Keep |
| --- | --- | --- | --- |
| Barbarian | `barbarian` | `#8a4a32` | `2H_Axe` |
| Bard | `rogue_hooded` | `#7a4a8a` | `Knife` |
| Cleric | `knight` | `#e6d38a` | `1H_Sword`, `Badge_Shield` |
| Druid | `druid` | `#4f7a3a` | `2H_Staff` |
| Fighter | `knight` | | `1H_Sword`, `Round_Shield` |
| Monk | `rogue_hooded` | `#c4a15a` | `Knife` |
| Paladin | `knight` | `#d8d0b0` | `1H_Sword`, `Badge_Shield` |
| Ranger | `rogue_hooded` | `#3f6a3a` | `1H_Crossbow` |
| Rogue | `rogue_hooded` | | `Knife`, `Knife_Offhand` |
| Sorcerer | `mage` | `#a33a3a` | `1H_Wand` |
| Warlock | `mage` | `#3a2a4a` | `Spellbook` |
| Wizard | `mage` | | `2H_Staff` |

## Monster bases

| Id | Default mesh | Typical use |
| --- | --- | --- |
| `goblin` | Hooded rogue, small | Goblins and other small goblinoids |
| `hobgoblin` | Barbarian | Hobgoblins |
| `bugbear` | Barbarian, large | Bugbears |
| `kobold` | Hooded rogue, small | Kobolds and small fey |
| `orc` | Green demon | Orcs |
| `gnoll` | Barbarian | Gnolls |
| `lizardfolk` | Hooded rogue | Lizardfolk and medium monstrosities |
| `bandit` | Hooded rogue | Bandits and medium humanoids |
| `cultist` | Mage | Cultists |
| `guard` | Knight | Guards and constructs |
| `commoner` | Hooded rogue | Commoners and NPCs |
| `acolyte` | Mage | Acolytes |
| `knight_npc` | Knight | Knights and celestials |
| `skeleton` | Skeleton minion | Skeletons |
| `skeleton_warrior` | Skeleton warrior | Armored skeletons |
| `skeleton_mage` | Skeleton mage | Skeleton casters |
| `skeleton_rogue` | Skeleton rogue | Skeleton skirmishers |
| `zombie` | Skeleton warrior, tinted | Zombies |
| `ghoul` | Skeleton rogue, tinted | Ghouls |
| `wolf` | Wolf | Wolves and medium beasts |
| `worg` | Wolf, larger | Worgs |
| `giant_rat` | Rat | Giant rats and small beasts |
| `bat` | Bat | Bats and tiny beasts |
| `spider` | Spider | Spiders |
| `giant_spider` | Spider, larger | Giant spiders |
| `bear` | Yeti, tinted | Bears and large beasts |
| `ooze` | Slime | Oozes, plants, and elementals |
| `ogre` | Cyclops | Ogres, giants, and large humanoids |
| `ghost` | Ghost | Ghosts and aberrations |
| `imp` | Demon, small | Imps and fiends |

![Gallery of tinted monsters and class bodies](models-gallery.png)

Sources and licenses are listed in [`assets/CREDITS.md`](../assets/CREDITS.md).

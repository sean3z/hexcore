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

Item YAML uses the same `model` field:

```yaml
id: longsword
kind: weapon
model: weapon_sword_d
```

`model` may be:

- a base id from the tables below, resolved through `Hexcore.assets` to
  `res://assets/models/<id>.glb` or an `assets.yaml` override
- a `res://assets/...` path owned by the consumer
- a pack-relative `.glb` such as `models/briar_steward.glb`

`hexcore-lint` reports `unknown model id: ...` when a base id is not in
the catalog, including item `model` refs. Tint values must be `#RGB`,
`#RRGGBB`, or `#RRGGBBAA`. Scale and width must be finite and positive.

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

When `kaykit/KayKit_Forest_Nature_Pack_1.0_EXTRA.zip` and
`kaykit/KayKit_FantasyWeaponsBits_1.0_EXTRA.zip` are also present,
packaging extracts a few color-variant trees and rocks and glowing weapon
meshes into the same extras folder. Outdoor Mothwick maps keep the free
flat ground, Color1 trees, and free weapon meshes when those files are
missing. Forest hill pieces stay unused because they read as hex tiles.

When `kaykit/KayKit_Mystery_Monthly_Series_5_1.1.zip` and
`kaykit/KayKit_Mystery_Monthly_Series_6_1.1.zip` are present, packaging
extracts the fantasy character bodies only: Lorekeeper, Orc Brute, Cleric,
Monstrosity, Plant Warrior, Avian Swordsman, Marksman, Farmers, Black
Knight, Vampire, Witch, Frost Golem, and Tiefling. Modern, sci-fi, and
joke bodies stay unused.

Optional bases `druid`, `engineer`, `barbarian_large`, `dungeon_stool`,
`dungeon_bar`, `tree_5_a`, `hill_top_center`, `weapon_sword_f`,
`lorekeeper`, `tiefling`, and the other forest, weapon, or mystery extras
ids point at that extras path. `model_fallbacks.yaml` maps each one to a
free Adventurers or Skeletons base, so a missing extras mesh resolves to
the current free body, prop, or weapon. Without the extras folder,
packaging matches the free release.

## Weapons and shields

SRD weapons and shields name a `model` base. The sample hides the
adventurer body's built-in gear and parents the equipped item mesh to
`handslot.r` or `handslot.l`. Shop stock, inventory rows, and container
contents include the resolved model path so a selected weapon can show
its mesh.

Magic items such as `longsword_plus_1`, `shield_plus_1`, and
`wand_of_magic_missiles` point at extras weapon bases and fall back to
the matching free mesh.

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

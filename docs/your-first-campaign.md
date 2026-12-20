# Your first campaign

This guide builds **Goblin Den**, a tiny runtime pack, in about 15 minutes.
You edit YAML only. The game loads the pack from `campaigns/` or `--campaign`
with no recompile.

The finished pack lives in [`examples/goblin_den`](../examples/goblin_den).
It reuses the shipped sample maps and the shared model bases in
[models.md](models.md).

## 1. Copy the folder

From a source checkout or the author SDK:

```bash
cp -a examples/goblin_den campaigns/my_den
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

The title screen lists every pack it finds:

![Campaign picker showing Goblin Den](images/goblin_den_picker.png)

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

The encounter names a shipped map scene. Goblin Den uses
`res://maps/sample_skirmish.tscn` for the mouth, `sample_exploration.tscn` for
the tunnel, and `manor_entry_hall.tscn` for the chief cave.

![Den Mouth exploration](images/goblin_den_den_mouth.png)

## 4. Place monsters

Spawn SRD creatures by file path. Shared bases dress them automatically:

```yaml
enemies:
  - {file: creatures/goblin.yaml, id: goblin-1, x: 16, y: 5}
  - {file: creatures/goblin.yaml, id: goblin-2, x: 16, y: 8}
```

A goblin with `model: goblin` uses the shared goblin base. The tunnel also
holds one snare trap. The last room holds a bugbear chief and a loot chest.

![Goblin Den combat](images/goblin_den_combat.png)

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

![Talking to Mira](images/goblin_den_dialogue.png)

## 6. Run hexcore-lint

```bash
hexcore-lint campaigns/my_den
```

Fix every `error` line. The game runs the same loaders and refuses a broken
pack. See [content-lint.md](content-lint.md).

## 7. Launch

Drop the folder into `campaigns/` next to the game and pick it on the title
screen, or launch it directly:

```bash
godot --path sample -- --campaign campaigns/my_den --demo-party
```

From a source checkout, build the GDExtension first. See the repository
README.

## Next steps

- [campaign-packs.md](campaign-packs.md) — pack layout, merge rules, and zip limits
- [getting-started-authors.md](getting-started-authors.md) — author SDK install and launch
- [models.md](models.md) — shared monster and class bases
- [maps-and-encounters.md](maps-and-encounters.md) — rooms, doors, and encounter YAML
- [npcs-dialogue-quests.md](npcs-dialogue-quests.md) — NPCs, dialogue, and quests
- [theming.md](theming.md) — shipped Themes, pack selection, and custom Themes
- [content-lint.md](content-lint.md) — lint errors and save checks
- [../examples/briarwatch_manor](../examples/briarwatch_manor) — the larger example pack

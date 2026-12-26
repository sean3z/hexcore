# Campaign packs

A campaign is a folder, `.zip`, or signed `.hxpak` loaded at runtime. The game does not need a
recompile or a new export when a pack changes.

## Where packs live

The game looks for packs in `campaigns/` next to the game executable. You can
also pass one pack directly:

```bash
./Hexcore --campaign /path/to/my_campaign
./Hexcore --campaign /path/to/my_campaign.zip
```

Each discovered pack appears on the title screen picker.

## Pack layout

```
my_campaign/
  pack.yaml
  campaigns/my_campaign.yaml
  encounters/
  creatures/
  items/
  loot/
  npcs/
  dialogue/
  quests/
  shops/
  models/          # optional .glb files loaded at runtime
  screens.pck      # optional Godot pack for custom screens
```

Every campaign pack must include `pack.yaml`. A folder or zip without that
manifest is rejected by both the game and `hexcore-lint`.

Zip packs are limited to 32 MiB per entry and 64 MiB uncompressed in total.
The example pack is under 20 MiB, so those caps leave room for models and
screens while rejecting zip bombs.

`pack.yaml`:

```yaml
schema_version: 1
id: my_campaign
name: My Campaign
version: 0.1.0
campaign: campaigns/my_campaign.yaml
# theme: gothic
# pck: screens.pck
```

`theme` may name a shipped id (`gothic` or `parchment`) or a pack-relative
`.tres` Theme. If the field is omitted, the game uses `gothic`. See
[theming.md](theming.md).

## Merge rules

1. The game loads the shipped SRD 5.1 base pack first.
2. The campaign pack is applied on top.
3. A pack file **adds** a new entry when its `id` is new.
4. A pack file **overrides** a base entry when the `id` matches. The override
   replaces the whole document. Fields are not merged key by key.
5. A pack file with the same relative path as a base file replaces that file.
6. Duplicate ids inside one pack are errors.
7. A pack cannot delete a base entry. Override it if you need different data.

Encounter spawn paths such as `creatures/goblin.yaml` resolve against the
merged pack. Base SRD files stay available unless the campaign overrides them.

## Models and screens

YAML `portrait` values may be `res://assets/portraits/...` or a pack-relative
PNG. Missing portraits fall back to the letter tile. Room `immersion` fields
are documented in [immersion.md](immersion.md). A pack `sounds.yaml` can
override or extend the shipped sound map; see [audio.md](audio.md). A pack
spell file can replace a base spell, including its optional `vfx` block; see
[spell-vfx.md](spell-vfx.md).

YAML `model` values may be:

- a shared base id such as `goblin` or `knight` (see [models.md](models.md))
- `res://assets/...` paths shipped with the game
- pack-relative paths such as `models/briar_steward.glb`

Optional `model_tint`, `model_scale`, and `model_width` recolor or resize
that base. A monster with no `model` uses the shipped type and size
fallback.

Pack `.glb` files load at runtime through `GLTFDocument`. No import step is
required.

If `pack.yaml` names a `.pck`, or the pack contains `screens.pck`, the game
calls `ProjectSettings.load_resource_pack`. A `.pck` can replace editor-built
screens. **A `.pck` that contains scripts can run arbitrary code.** Only load
packs from authors you trust.

## Map scenes

A pack may ship a map as a text `.tscn` inside the `.hxpak`. Binary `.scn` files are refused. The game parses every `ext_resource` and `sub_resource` before load, allows only data types such as meshes, materials, textures, shapes, lights, and nested `.glb` or `.tscn` files, and rejects Script, GDScript, CSharpScript, and GDExtension. Resource paths must stay inside the pack or the shipped `res://` assets. Before instantiate, the game also rejects any node with a `script` property.

## Modded and official

`hexcore-pack verify` prints `official` when the pack is signed by the embedded key and every hash matches. An unsigned pack, a pack signed with another key, or a pack whose files changed prints `Modded` and still loads. Saves from a Modded session record `modded: true`.

To test Modded, build a pack and skip `sign`, or change a file after signing. To test official, `hexcore-pack keygen --out release`, sign with that key only if it matches the player key, then verify.

In co-op, the client sends its pack id, version, and manifest hash. If they do not match the host, the join is refused with the pack mismatch message. A Modded pack can join only when the host has the same hash.

## Validation

The game runs the same C++ loaders as `hexcore-lint` before a pack starts.
A broken pack shows the themed error screen. A headless run prints the errors
and exits non-zero.

```bash
hexcore-lint ./my_campaign
hexcore-lint ./my_campaign.zip
```

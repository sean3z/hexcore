# Getting started for campaign authors

You do not need to compile C++. Use the author SDK zip.

Player builds load signed `.hxpak` packs. See [content-packs.md](content-packs.md)
for `hexcore-pack build`, `sign`, `verify`, and `keygen`.

An unsigned pack, or a pack whose signature does not match, loads as **Modded**. Saves from that session set `modded: true`. In co-op, a client whose pack hash differs from the host is refused.

## Install

1. Download `hexcore-author-sdk-0.1.3.zip`.
2. Unzip it. The Linux game and linter are in `linux/`. The Windows game and
   linter are in `windows/`. The example pack is in `tests/fixtures/briarwatch_manor/`.
3. On Linux:

```bash
chmod +x linux/Hexcore.x86_64 linux/hexcore-lint
cd linux
```

On Windows, open a terminal in the `windows` folder.

## Copy the example pack

From the `linux` or `windows` folder:

```bash
cp -a ../tests/fixtures/briarwatch_manor campaigns/my_campaign
```

On Windows:

```bat
xcopy /E /I ..\tests\fixtures\briarwatch_manor campaigns\my_campaign
```

Edit `campaigns/my_campaign/pack.yaml` and give the pack a new `id` and `name`.

## Edit YAML

Campaign content is YAML. Start with `campaigns/briarwatch_manor.yaml` inside
your copy, then rooms under `encounters/`. Packs can add new creatures, items,
and dialogue, or override a shipped SRD entry by using the same `id`.

See [campaign-packs.md](campaign-packs.md) for merge rules,
[models.md](models.md) for shared monster and class bases, and
[your-first-campaign.md](your-first-campaign.md) for the Goblin Den
walkthrough.

## Run hexcore-lint

From the `linux` folder:

```bash
./hexcore-lint campaigns/my_campaign
```

From the `windows` folder:

```bat
hexcore-lint.exe campaigns\my_campaign
```

Fix every `error` line before you launch the game. The game runs the same
loaders and will refuse a broken pack.

## Launch with --campaign

Linux:

```bash
./Hexcore.x86_64 --campaign campaigns/my_campaign
```

Windows:

```bat
Hexcore.exe --campaign campaigns\my_campaign
```

You can also drop the folder or a `.zip` of it into `campaigns/` next to the
game and pick it on the title screen.

## Security warning

A campaign may include a Godot `.pck` for custom screens. **A `.pck` with
scripts can run arbitrary code** on the player's machine. Only install packs
from authors you trust. Do not load a `.pck` from an unknown download.

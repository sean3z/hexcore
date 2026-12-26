# Getting started for campaign authors

Hexcore ships an SDK zip, not a game. You do not need to compile C++ if
you use that zip. The demo player build lives in `hexcore-campaign`.

The Hexcore API is 0.x and unstable.

Plain YAML is the default content path. Optional `.hxpak` packs are
documented in [content-packs.md](content-packs.md).

## Install

1. Build or obtain the SDK zip for your platform:
   - `hexcore-sdk-linux-x86_64-<VERSION>.zip`
   - `hexcore-sdk-windows-x86_64-<VERSION>.zip`
2. Unzip it. The zip holds the GDExtension binaries, `hexcore.gdextension`,
   `hexcore-lint`, `hexcore-pack`, `schemas/`, `data/srd51/`,
   `templates/starter/`, `docs/`, `LICENSE`, `NOTICE`, and `LICENSES.md`.
3. On Linux:

```bash
chmod +x hexcore-lint hexcore-pack
```

See [releasing.md](releasing.md) for the hand build commands.

## Start from the starter template

Copy `templates/starter/` into your Godot 4.5 project, or point the
project at that folder. Put the matching GDExtension library in `bin/`
and keep `hexcore.gdextension` next to `project.godot`.

[getting-started.md](getting-started.md) walks from that template to
walking in an area and entering combat.

## Author YAML

Campaign content is YAML. Packs can add creatures, items, and dialogue,
or override a shipped SRD entry by using the same `id`.

See [campaign-packs.md](campaign-packs.md) for merge rules,
[models.md](models.md) for shared monster and class bases, and
[your-first-campaign.md](your-first-campaign.md) for the Goblin Den
walkthrough. The example packs used by Hexcore tests live in
`tests/fixtures/` in the source tree.

## Run hexcore-lint

Linux:

```bash
./hexcore-lint --schema-root schemas/v1 --data-root data path/to/pack
```

Windows:

```bat
hexcore-lint.exe --schema-root schemas\v1 --data-root data path\to\pack
```

Fix every `error` line before you load the pack.

## Security warning

A campaign may include a Godot `.pck` for custom screens. **A `.pck` with
scripts can run arbitrary code** on the player's machine. Only install packs
from authors you trust. Do not load a `.pck` from an unknown download.

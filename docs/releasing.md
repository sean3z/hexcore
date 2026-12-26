# Releasing Hexcore

Hexcore releases are SDK-only. Each zip is a framework drop for one
platform. There is no game, no art, and no paid extras in the zip.

Player builds of a game are the consumer's job. The demo player build
lives in `hexcore-campaign`.

The Hexcore API is 0.x and unstable.

## Supported platforms

- Linux x86_64
- Windows x86_64

macOS is unsupported for now. See [mac-build.md](mac-build.md). Do not
ship a placeholder Mac binary.

## Build the SDK by hand

Build the matching toolchain first, then package that platform.

Linux x86_64:

```bash
tools/build_linux.sh
tools/package_release.sh --platform linux
```

Windows x86_64:

```bash
tools/build_windows.sh
tools/package_release.sh --platform windows
```

`--dest` or `HEXCORE_DIST` selects the output directory. The default is
`dist/`. Packaging writes local zips only. It does not create tags,
releases, or uploads.

The zip names are:

- `hexcore-sdk-linux-x86_64-<VERSION>.zip`
- `hexcore-sdk-windows-x86_64-<VERSION>.zip`

`VERSION` is the contents of the `VERSION` file.

## Zip contents

Each SDK zip holds:

- GDExtension binaries under `bin/`
- `hexcore.gdextension`
- `hexcore-lint` and `hexcore-pack` (`hexcore-lint.exe` and
  `hexcore-pack.exe` on Windows)
- `schemas/`
- `data/srd51/`
- `templates/starter/`
- `docs/`
- `LICENSE`
- `NOTICE`
- `LICENSES.md`

A consumer copies the GDExtension library and `.gdextension` file into
their Godot 4.5 project, or builds from source as in
[getting-started.md](getting-started.md).

## What Hexcore does not ship

Hexcore does not export `Hexcore.x86_64`, `Hexcore.exe`, or any other
player binary. `tools/package_release.sh` does not stage a game, campaign
packs, maps, or art. Paid KayKit extras stay with the consumer that owns
them.

Content pack signing stays on `hexcore-pack`. See
[content-packs.md](content-packs.md).

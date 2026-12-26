# Signed content packs

The default content path loads plain YAML from `res://data`. `.hxpak` packs
are optional. A consumer opts in through `Hexcore.packs.mount`.

Player builds may ship content as `.hxpak` files in `packs/`. A pack is a zip with
`manifest.yaml`, the content files, `content.cache`, and, when signed,
`manifest.sig`.

`manifest.yaml` records the pack id, version, schema version, minimum engine
version, and every file's path, size, and sha256. `manifest.sig` is an Ed25519
signature over the exact manifest bytes.

## Build and sign

`hexcore-pack` ships in the SDK zip next to `hexcore-lint`.

```bash
hexcore-pack build tests/fixtures/goblin_den -o goblin_den.hxpak
hexcore-pack sign goblin_den.hxpak --key /path/to/release.pem
hexcore-pack verify goblin_den.hxpak
```

`build` runs the same checks as `hexcore-lint` before writing the pack.

Sign a pack with `hexcore-pack sign` and an Ed25519 PEM private key. The
private key is never stored in the repository. SDK packaging does not
build or sign player packs. Player builds belong to the consumer.

## Trust

The player embeds Sean's official Ed25519 public key. A pack signed by that key
whose file hashes match loads as official content.

An unsigned pack, a pack signed by another key, or a pack whose hashes do not
match still loads. The campaign list and HUD label it **Modded**, and saves
from that session set `modded: true`. A tampered official pack is Modded too.
The game does not refuse to start.

## Co-op

When a client joins, it sends its pack ids, versions, and manifest hashes. If
any pack differs, the host refuses the join and names the pack. The host stays
authoritative for loot and rolls.

# Hexcore starter

Minimal Godot 4.5 consumer project. The Hexcore API is 0.x and unstable.

Use Hexcore as a submodule or a sibling path. Set `HEXCORE_ROOT` to that
checkout.

```bash
export HEXCORE_ROOT=/path/to/hexcore
tools/build.sh
tools/check.sh
```

`tools/build.sh` configures Hexcore with
`-DHEXCORE_GDEXTENSION_OUTPUT_DIR` pointing at `bin/`.

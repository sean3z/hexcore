# Hexcore combat sample

Thin Godot 4.5 project for the first combat vertical slice. Rules run in the
C++ core through `HexcoreEncounter`. This project presents a 3D encounter,
turn order, and combat log, and forwards click intents to the host.

Camera: Q/E or middle-mouse orbit, WASD or screen-edge pan, scroll zoom,
Space to resume following the active unit.

Build the GDExtension first, then copy or let CMake place the library in
`sample/bin/`.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake --build build
godot --path sample
```

Headless smoke:

```bash
godot --headless --path sample --quit-after 8
```

`sample/.godot/extension_list.cfg` is committed so a clean checkout can load
the GDExtension without opening the editor first.

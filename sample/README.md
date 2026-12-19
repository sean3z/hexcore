# Hexcore exploration sample

Thin Godot 4.5 project for exploration, vision, and combat. Rules run in the
C++ core through `HexcoreEncounter`. Out of initiative, click the ground to
walk the leader; companions follow in formation. Click a party member to
make them leader. Fog of war shows current sight, dimming previously seen
cells. Enemies stay hidden until the party can see them. The dwarf cleric
has darkvision 60 ft. Walking into the east ambush starts initiative. A
subtle ring marks the combat join radius. Combat shows cover on hover,
concentration on unit labels, and a reaction prompt for opportunity
attacks and Shield. Exploration has short rest, long rest, hit dice, and
Hide.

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

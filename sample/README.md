# Hexcore exploration sample

Thin Godot 4.5 project for exploration, vision, and combat. Rules run in the
C++ core through `HexcoreEncounter`. Out of initiative, click the ground to
walk the leader; companions follow in formation. Click a party member to
make them leader. Fog of war shows current sight, dimming previously seen
cells. Enemies stay hidden until the party can see them. The dwarf cleric
has darkvision 60 ft. The default room is the Briarwatch Manor entry hall. A south door leads to
the dining hall. Walking into the hall or being noticed by the undead
starts initiative. Continue and New Game use the title screen; campaign
saves are written by the C++ core. Load the older torchlit
ambush with `--encounter=srd51/encounters/sample_exploration.yaml`. A
subtle ring marks the combat join radius. Combat shows cover on hover,
concentration on unit labels, and a reaction prompt for opportunity
attacks and Shield. Exploration has short rest, long rest, hit dice, and
Hide.

Camera: hold middle mouse to orbit, Q/E or Delete/End to rotate 45 degrees,
WASD or arrows to pan, scroll or PgUp/PgDn to zoom, Home to recenter on the
active character, and O for a top-down tactical view. Space resumes following
the active unit. Edge panning is off by default and can be enabled in the F8 panel.
Camera sensitivity lives in user://hexcore_settings.cfg.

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

Two-player co-op on localhost:

```bash
godot --path sample -- --host --port 7777
godot --path sample -- --join 127.0.0.1:7777
```

The lobby lets each player claim characters and ready up. Outside initiative
each claimed character free-roams under that player's control. Fog of war is
per player unless `shared_party_vision` is enabled in `examples/rules.yaml`.
After claiming, each player builds that character on the 3D creation screen.
The host validates the draft before ready-up.

Creation, level-up, and the combat HUD use a Theme resource. The default is
`sample/ui/hexcore_theme.tres`. Goblin Den selects `parchment`. See
`docs/theming.md`.
Creation steps are listed in `sample/ui/creation_steps.yaml`. HUD slots are
listed in `sample/ui/hud_layout.yaml`. Restyle and replacement notes are in
`docs/ui-theming.md`.

Load saved characters as the party:

```bash
godot --path sample -- --party=user://hero.json
godot --headless --path sample -- --party-smoke
```

Party and monster figures load optional YAML `model` paths from `assets/`.
A monster with no model uses the type and size fallback instead of a capsule.

Character creation:

```bash
godot --path sample -- --create
godot --headless --path sample -- --creation-smoke
```

Headless two-instance smoke:

```bash
bash tests/coop_smoke.sh
bash tests/coop_quest_smoke.sh
```

`sample/.godot/extension_list.cfg` is committed so a clean checkout can load
the GDExtension without opening the editor first.

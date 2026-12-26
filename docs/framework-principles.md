# Hexcore UI principles

These rules apply to every Hexcore screen, including combat and
exploration.

1. **Logic stays in the C++ core.** The core has no UI assumptions. Godot
   screens submit drafts, choices, and intents, then display host results.
2. **Styling lives in Theme resources.** Fonts, colors, and StyleBoxes come
   from a `.tres` theme. Screens do not hardcode `add_theme_*_override`
   calls.
3. **Screens are editor-built scenes.** A campaign can replace a `.tscn`
   without rewriting the flow controller. Controllers stay thin.
4. **Content and art are data-driven.** Rules content comes from YAML.
   Optional art paths, such as a race or class `model`, live in that YAML
   and fall back when the asset is missing. Combat palette colors live in
   `sample/ui/hud_palette.yaml`.
5. **Campaigns extend through signals and hooks.** Screens emit events such
   as `step_changed`, `character_created`, `turn_started`, and
   `combat_ended`. Campaigns can add, skip, or reorder steps and HUD slots
   from config.

The sample creation flow and the combat/exploration HUD follow these rules.
See [ui-theming.md](ui-theming.md) for the Theme, scene slots, and signals.

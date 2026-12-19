# Hexcore UI principles

These rules apply to every Hexcore screen, including later combat and
exploration work.

1. **Logic stays in the C++ core.** The core has no UI assumptions. Godot
   screens submit drafts, choices, and intents, then display host results.
2. **Styling lives in Theme resources.** Fonts, colors, and StyleBoxes come
   from a `.tres` theme. Screens do not hardcode `add_theme_*_override`
   calls.
3. **Screens are editor-built scenes.** A campaign can replace a `.tscn`
   without rewriting the flow controller. Controllers stay thin.
4. **Content and art are data-driven.** Rules content comes from YAML.
   Optional art paths, such as a race or class `model`, live in that YAML
   and fall back when the asset is missing.
5. **Campaigns extend through signals and hooks.** Screens emit events such
   as `step_changed` and `character_created`. Campaigns can add, skip, or
   reorder steps from config.

The sample creation flow follows these rules. The combat and exploration HUD
does not yet; see the audit below.

## Combat and exploration HUD audit

The current `sample/main.gd` HUD violates the principles above. This list is
the gap, not a fix in this change.

- The HUD is built entirely in GDScript (`_build_hud`), not as editor scenes.
- Fonts, colors, and spacing use hardcoded `add_theme_*_override` calls and
  `Color(...)` values.
- There is no Theme resource on the combat or exploration HUD.
- Unit figures, overlays, floaters, fog, and lights use hardcoded colors
  instead of data-driven art paths.
- The window title is overwritten for co-op, and the project name was
  previously sample-specific.
- Campaign hooks are limited. The HUD does not expose replaceable scene
  slots or a documented signal set for restyling.
- Lobby, reaction, and log panels are constructed in code, so a campaign
  cannot swap them by replacing a scene.

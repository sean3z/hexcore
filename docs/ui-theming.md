# UI theming and screen replacement

Hexcore does not ship UI scenes, Theme resources, fonts, or HUD palettes.
The consumer game owns those files. Screens should submit drafts, choices,
and intents to the C++ core, then display host results.

## Theme

A consumer screen reads fonts, colors, and StyleBoxes from a Theme
resource. Packs may name a consumer theme id or a pack-relative `.tres`
path. See [theming.md](theming.md).

Do not call `add_theme_*_override` in screen scripts. Change the Theme
resource instead.

## Screens

Creation, HUD, dialogue, inventory, shops, rests, and ending screens live
in the consumer project. A campaign can replace a scene without changing
the rules core. Controllers stay thin: they submit intents and push host
state into those scenes.

## Signals

`Hexcore.combat`, `Hexcore.areas`, and `Hexcore.party` emit play signals
from the C++ core. Consumer screens can connect to those signals. Rules
stay in the core; the UI only submits drafts, party sheets, and intents.

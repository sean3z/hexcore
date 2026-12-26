# Traps, hidden doors, legendary actions, and endings

Hexcore keeps these rules in the C++ core. Campaign YAML stays data-driven and
must pass `hexcore-lint`. Godot screens only submit intents and display host
state. There is no campaign editor.

## Traps

Encounter YAML may list `traps`. Each trap names cells, a detection skill and
DC, a disarm skill and DC, a saving throw, and optional damage or a condition.

```yaml
traps:
  - id: gallery-pit
    name: Covered Pit
    cells:
      - [7, 4]
    detect_skill: perception
    detect_dc: 12
    disarm_skill: investigation
    disarm_dc: 12
    save: dex
    save_dc: 12
    damage: 2d6
    damage_type: bludgeoning
    condition_on_fail: prone
```

A party member within 10 feet notices a trap when passive Perception meets the
detect DC. The Search action makes an active check. Disarm uses the listed
skill; thieves' tools grant proficiency when the searcher is not already
proficient. Entering an armed cell triggers the save. Detected, disarmed, and
triggered state is stored in campaign save version 4.

Unknown `save`, `damage_type`, `disarm_skill`, or `condition_on_fail` values
fail `hexcore-lint`. A natural 1 on disarm springs the trap only when
`examples/rules.yaml` sets `optional.trap_crit_fail_springs: true`. The default
is off.

## Hidden doors

Campaign doors may set `hidden: true`. Hidden doors must also set
`perception_dc`. Until the door is found, walking onto its cells does not
change rooms. Passive Perception can reveal it when a party member is nearby.
Search rolls Perception against the DC and logs the natural roll, total, and
DC. The combat log uses the door `name` when one is present. Revealed state is
saved.

## Legendary and lair actions

Creature YAML may define `legendary_actions` with a count and options of kind
`attack`, `move`, or `save`. Legendary actions resolve only at the end of
another creature's turn, including on the co-op host. Mid-turn
`legendary_action` intents are rejected. Uses refresh at the start of the
legendary creature's turn and never exceed the budget.

Creature YAML may also set `legendary_resistance` to a daily use count. After a
failed saving throw, the creature spends one use and succeeds instead. Uses
refresh on a long rest.

Encounter YAML may define a `lair` with a creature id and actions. The lair
acts on initiative count 20 and loses ties, so a creature with initiative 20
acts first. If every combatant rolled below 20, the lair acts at the start of
the round before anyone takes a turn. The same lair action is not used two
rounds in a row.

## Ending

Campaign YAML may define `ending` with the boss room, boss spawn id, title,
and epilogue. When that boss falls, the core sets the victory flag, writes the
outcome into the save, and the sample shows the editor-built ending screen
`sample/ui/ending.tscn`. Close hides the modal, and Continue does not reopen
it.

## Saves and protocol

Campaign save version 4 stores trap state, hidden-door reveal state, and the
ending outcome. Versions 1-3 migrate with empty hazard state. Protocol
version 3 adds trap, legendary, room, and ending fields to snapshots.

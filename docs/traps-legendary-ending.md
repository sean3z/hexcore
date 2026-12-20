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

## Hidden doors

Campaign doors may set `hidden: true` and `perception_dc`. Until the door is
found, walking onto its cells does not change rooms. Passive Perception can
reveal it when a party member is nearby. Search also rolls Perception against
the DC. Revealed state is saved.

## Legendary and lair actions

Creature YAML may define `legendary_actions` with a count and options of kind
`attack`, `move`, or `save`. After another creature's turn, a legendary
creature that still has uses may take one option. Uses refresh at the start of
its turn. The host resolves this in co-op the same way it resolves other AI.

Encounter YAML may define a `lair` with a creature id and actions. On
initiative count 20, the lair uses one action and does not repeat the same
action two rounds in a row.

## Ending

Campaign YAML may define `ending` with the boss room, boss spawn id, title,
and epilogue. When that boss falls, the core sets the victory flag, writes the
outcome into the save, and the sample shows the editor-built ending screen
`sample/ui/ending.tscn`.

## Saves and protocol

Campaign save version 4 stores trap state, hidden-door reveal state, and the
ending outcome. Versions 1-3 migrate with empty hazard state. Protocol
version 3 adds trap, legendary, room, and ending fields to snapshots.

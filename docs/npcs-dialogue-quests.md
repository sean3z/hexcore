# NPCs, dialogue, and quests

Hexcore keeps NPC, dialogue, and quest rules in the C++ core. A campaign
adds people and stories by authoring YAML that the core validates against
`schemas/v1`. Godot screens only submit intents and display host results.

## NPCs

Create `data/<pack>/npcs/<id>.yaml`:

```yaml
schema_version: 1
id: campaign.npc.guide
name: Guide
model: res://assets/kaykit/adventurers/Rogue_Hooded.glb
model_scale: 0.55
model_tint: "#c5d4ea"
disposition: friendly
dialogue: campaign.dialogue.guide
hostile_flag: guide_angered
stat_block: srd51/creatures/zombie.yaml
```

Required fields are `schema_version`, `id`, `name`, and `disposition`.
Disposition is `friendly`, `neutral`, or `hostile`. `stat_block` is an
optional creature YAML path used when the NPC fights. `dialogue` names a
loaded dialogue id. `hostile_flag` turns the NPC hostile when that flag is
set. Optional `ambient: true` marks a background figure. An ambient NPC
with no `dialogue` ignores talk. Optional `pose` is `idle` or `sit`.
A sit pose snaps onto a nearby seat and faces the furniture it belongs
to. Optional `facing` is a yaw in degrees. Town NPCs that are not hostile
do not show hit-point bars or hit-point numbers. Ambient figures also
show their name only on hover or when a party member is nearby.

Place the NPC in an encounter the same way monsters are spawned:

```yaml
npcs:
  - file: npcs/guide.yaml
    id: guide
    x: 4
    y: 6
```

Friendly and neutral NPCs stand on the map and do not start initiative.
Click one outside initiative to talk. A dialogue outcome or flag can turn
the NPC hostile; the host then puts that NPC on the enemy side and into
initiative.

## Dialogue

Create `data/<pack>/dialogue/<id>.yaml`:

```yaml
schema_version: 1
id: campaign.dialogue.guide
start: greet
nodes:
  - id: greet
    speaker: Guide
    text: "The west door is locked."
    responses:
      - id: ask
        text: "What happened here?"
        next: story
        conditions:
          - kind: class
            key: cleric
      - id: persuade
        text: "Trust us with the key."
        check:
          skill: persuasion
          dc: 11
        success: trusted
        failure: refused
      - id: leave
        text: "Farewell."
        next: end
```

The loader rejects a graph whose `start`, `next`, `success`, or `failure`
points at a missing node. `end` closes the conversation.

Condition kinds: `flag`, `quest`, `item`, `class`, `race`, `skill`, and
`ability`. Ability conditions use `min` for the required score.

A response may include a skill check. The host rolls on the seeded dice
engine, logs the total against the DC, and follows `success` or `failure`.

Effect types: `set_flag`, `give_item`, `take_item`, `award_xp`,
`start_quest`, `advance_quest`, `open_door`, `start_combat`,
`set_hostile`, `give_gold`, `take_gold`, and `open_shop`.

`award_xp` follows SRD 5.1 and splits `amount` evenly among the party with
the same `split_xp` rule combat uses. The log reports the total and the
per-member share, for example `The party earns 50 XP (16 each)`. Set
`each: true` on the effect to give every party member the full amount
instead.

In co-op the host resolves every choice. Every player sees the dialogue.
Only the initiating player can pick a response.

### Dialogue presentation

Dialogue text may use optional inline tags for rare emphasis:

~~~yaml
schema_version: 1
id: campaign.dialogue.guide
start: greet
speaker_pitches:
  Guide: 0.92
timing:
  chars_per_second: 75
  comma_pause: 0.05
  sentence_pause: 0.12
nodes:
  - id: greet
    speaker: Guide
    text: "The lantern [wave]drifts[/wave] above us. I heard [shake]something below[/shake]."
    responses:
      - id: next
        text: "Go on."
        next: recorded
  - id: recorded
    speaker: Guide
    voice: res://assets/audio/voice/guide.ogg
    text: "Welcome."
~~~

The core removes these tags from the dialogue view's text and exposes
presentation data: per-character effects (0 none, 1 wave, 2 shake),
per-character reveal times in seconds, chars_per_second, blip_pitch, and
voice. These are available in Godot under dialogue.presentation. The consumer
decides how to render and play this data. Other bracketed text remains literal.
Malformed wave or shake tags are rejected when loading.

speaker_pitches maps speaker names to pitch multipliers from 0.5 to 2.0
(default 1.0). A node may override it with blip_pitch. Set a node's voice
to an audio path to use a recorded line instead of blips. Timing values are
optional: chars_per_second is 10 to 300 and each pause is 0 to 1 second.

## Quests

Create `data/<pack>/quests/<id>.yaml`:

```yaml
schema_version: 1
id: campaign.quest.west_door
name: The West Door
summary: Recover the key and unlock the gallery.
stages:
  - id: speak
    description: Talk to the guide.
    objectives:
      - id: talk_guide
        kind: talk
        target: guide
        text: Talk to the guide
  - id: key
    description: Recover the key.
    objectives:
      - id: get_key
        kind: collect
        target: manor_key
        text: Obtain the key
    effects:
      - type: open_door
        key: dining_to_gallery
```

Objective kinds: `talk`, `kill`, `collect`, `reach` (a room id), and
`flag`. The core advances a stage when every objective on that stage is
met, then runs the stage `effects`.

Encounter doors can start a conversation through `on_open`. The Mothwick
inn upstairs uses that hook: opening Ulric's door starts his "Get out!"
dialogue. An apology ends the talk with no penalty. Pushing twice sets
him hostile and starts a small fight.

The consumer Quest Log scene opens from the exploration HUD. Replace that
scene to restyle it; keep the Theme resource and do not hardcode control
colors in the script.

## Saves

Campaign save version 4 stores flags, quest progress, and NPC disposition,
hit points, and talked state. Version 1-3 saves migrate with empty
narrative state.

## Sample

Briarwatch Manor places Pell, the manor groundskeeper, in the entry hall.
His dialogue includes a Persuasion check, the iron key, a hostile branch,
and a quest that unlocks the dining hall's west door into the gallery.
The west wing continues through the servants hall, chapel, hidden crypt,
and sanctum.

Run `hexcore-lint data/srd51` for the base pack, and `hexcore-lint tests/fixtures/briarwatch_manor` after editing manor NPC, dialogue, or quest YAML.
The linter uses the same C++ loaders as the game and reports schema errors,
broken cross-references, unreachable nodes, and unfinished quests. See
[content-lint.md](content-lint.md).

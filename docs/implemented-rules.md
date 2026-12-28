# Implemented rules

This page lists the SRD 5.1 rules Hexcore currently implements in the C++ core.

## Spells

- Acid Splash
- Aid
- Animate Dead
- Armor Of Agathys
- Bane
- Beacon Of Hope
- Bless
- Blight
- Blur
- Burning Hands
- Call Lightning
- Charm Person
- Chill Touch
- Chromatic Orb
- Command
- Cone Of Cold
- Counterspell
- Cure Wounds
- Darkness
- Detect Magic
- Dispel Magic
- Divine Favor
- Druidcraft
- Eldritch Blast
- Faerie Fire
- Fear
- Fire Bolt
- Fire Shield
- Fireball
- Flame Strike
- Flaming Sphere
- Fly
- Fog Cloud
- Freedom Of Movement
- Grease
- Guardian Of Faith
- Guidance
- Guiding Bolt
- Haste
- Healing Word
- Heat Metal
- Hellish Rebuke
- Heroism
- Hex
- Hideous Laughter
- Hold Person
- Hunters Mark
- Hypnotic Pattern
- Ice Storm
- Identify
- Inflict Wounds
- Invisibility
- Lesser Restoration
- Light
- Lightning Bolt
- Mage Armor
- Mage Hand
- Magic Missile
- Magic Weapon
- Mass Cure Wounds
- Minor Illusion
- Mirror Image
- Misty Step
- Moonbeam
- Pass Without Trace
- Poison Spray
- Prayer Of Healing
- Prestidigitation
- Produce Flame
- Protection From Energy
- Ray Of Frost
- Remove Curse
- Resistance
- Revivify
- Sacred Flame
- Sanctuary
- Scorching Ray
- Shatter
- Shield
- Shield Of Faith
- Shillelagh
- Shocking Grasp
- Silence
- Sleep
- Slow
- Spare The Dying
- Spirit Guardians
- Spiritual Weapon
- Thaumaturgy
- Thunderwave
- Vampiric Touch
- Vicious Mockery
- Web
- Witch Bolt

## Conditions

- Blinded
- Charmed
- Deafened
- Frightened
- Grappled
- Incapacitated
- Invisible
- Paralyzed
- Petrified
- Poisoned
- Prone
- Restrained
- Stunned
- Unconscious
- Exhaustion

## Traits

- Adhesive
- Aggressive
- Amorphous
- Antimagic Susceptibility
- Battleaxe
- Beak
- Bite
- Blood Drain
- Brave
- Breath Weapon
- Brute
- Claws
- Club
- Corrode Metal
- Corrupting Touch
- Dagger
- Damage Resistance
- Dark Devotion
- Darkvision
- Detect Life
- Devil's Sight
- Divine Eminence
- Draconic Ancestry
- Dwarven Combat Training
- Dwarven Resilience
- Ethereal Sight
- False Appearance
- Fey Ancestry
- Gnome Cunning
- Gore
- Grappler
- Greataxe
- Greatclub
- Greatsword
- Halfling Nimbleness
- Heavy Club
- Heavy Crossbow
- Hellish Resistance
- Hold Breath
- Incorporeal Movement
- Infernal Legacy
- Javelin
- Keen Hearing and Sight
- Keen Hearing and Smell
- Keen Senses
- Keen Sight and Smell
- Keen Smell
- Life Drain
- Light Crossbow
- Longbow
- Longsword
- Lucky
- Mace
- Magic Resistance
- Martial Advantage
- Menacing
- Morningstar
- Nimble Escape
- Ooze Cube
- Pack Tactics
- Pseudopod
- Rampage
- Reckless
- Relentless Endurance
- Savage Attacks
- Scimitar
- Shadow Stealth
- Shapechanger
- Shortbow
- Shortsword
- Skill Versatility
- Slam
- Sling
- Spear
- Spider Climb
- Stench
- Sting
- Stonecunning
- Strength Drain
- Sunlight Sensitivity
- Surprise Attack
- Tail Spike
- Trance
- Transparent
- Two Heads
- Undead Fortitude
- Web Sense
- Web Walker
- Withering Touch

## Actions

- Attack
- Cast a Spell
- Dash
- Disengage
- Dodge
- Help
- Hide
- Ready
- Search
- Use an Object
- Shove
- Throw

Throw is an attack action. `item_ref` is an inventory instance id or item id, a ground drop id, or a container id. An empty `item_ref` throws the main-hand item.

A weapon with the thrown property uses its listed normal and long range. The attack and damage use Strength, or Dexterity when the weapon is finesse and Dexterity is higher. A throw past normal range has disadvantage, and a throw past long range is rejected.

An improvised throw uses an item with `throwable: true`, or a loose container with `throwable: true` and an `item` id. Range is 20/60. Damage is 1d4 plus Strength, with no proficiency unless the thrower has `improvised_weapons` or `tavern_brawler`.

Total cover and line of sight block a throw the same way they block a weapon attack. The thrown item leaves the thrower, the ground, or the loose object and lands as a pickup-able drop on an open cell next to the target, or on the target cell if no adjacent cell is open.
- Grapple
- Two-Weapon Fighting
- Opportunity Attack
- Second Wind
- Action Surge
- Rage
- Breath Weapon

Multiclassing is optional and uses the SRD 5.1 ability prerequisites, gained proficiencies, and multiclass spell slot table.
Characters can advance from level 1 through level 20.

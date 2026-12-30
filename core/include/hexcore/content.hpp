// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/immersion.hpp"
#include "hexcore/procgen.hpp"
#include "hexcore/vision.hpp"

#include <string>
#include <utility>
#include <vector>

namespace hexcore {

inline constexpr int kContentSchemaVersion = 1;

struct NamedText {
  std::string name;
  std::string text;
};

struct CreatureAction {
  std::string name;
  std::string text;
  std::string attack_bonus;
  std::string damage;
};

struct LegendaryOption {
  std::string name;
  std::string text;
  int cost = 1;
  std::string kind;  // attack, move, save
  std::string attack;
  int feet = 0;
  std::string save;
  int dc = 0;
  std::string damage;
  std::string damage_type;
  bool half_on_save = true;
  int range_feet = 30;
  std::string condition;
};

struct LegendaryActions {
  int count = 0;
  std::vector<LegendaryOption> options;
};

struct EncounterTrap {
  std::string id;
  std::string name;
  std::string kind;
  std::vector<std::pair<int, int>> cells;
  std::string detect_skill = "perception";
  int detect_dc = 15;
  std::string disarm_skill = "investigation";
  int disarm_dc = 15;
  std::string save = "dex";
  int save_dc = 12;
  std::string damage;
  std::string damage_type = "piercing";
  bool half_on_save = false;
  std::string condition_on_fail;
  std::string scene_node;
};

struct LairAction {
  std::string id;
  std::string name;
  std::string text;
  std::string save;
  int dc = 0;
  std::string damage;
  std::string damage_type;
  bool half_on_save = true;
  std::string condition;
};

struct EncounterLair {
  std::string creature;
  std::vector<LairAction> actions;
};

struct WeaponAttack {
  std::string name;
  std::string kind;  // melee, ranged, melee_or_ranged
  int bonus = 0;
  bool bonus_set = false;
  Ability ability = Ability::Strength;
  bool ability_set = false;
  bool proficient = true;
  bool finesse = false;
  int reach_feet = 5;
  int range_normal = 0;
  int range_long = 0;
  std::string damage;
  DamageType damage_type = DamageType::Bludgeoning;
  std::string on_hit_save;       // e.g. "str" for Wolf Bite
  int on_hit_dc = 0;
  std::string on_hit_condition;  // e.g. "prone"
};

struct Spellcasting {
  bool present = false;
  Ability ability = Ability::Intelligence;
  int save_dc = 0;
  int attack_bonus = 0;
  std::vector<int> slots;  // index 0 unused, slots[1] = 1st-level slots
  std::vector<std::string> spells;
};

struct Creature {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string size;
  std::string type;
  std::string subtype;
  std::string alignment;
  int armor_class = 0;
  std::string armor_note;
  std::string loot_table;
  int hit_points = 0;
  std::string hit_dice;
  int speed_walk = 0;
  AbilityScores abilities;
  int passive_perception = 0;
  int darkvision_feet = 0;
  int view_distance_feet = kDefaultViewDistanceFeet;
  int perception_bonus = 0;
  int stealth_bonus = 0;
  bool perception_proficient = false;
  bool stealth_proficient = false;
  std::string challenge;
  int xp = 0;
  std::string model;
  std::string portrait;
  float model_scale = 1.0f;
  float model_width = 1.0f;
  std::string model_tint;
  std::vector<std::string> model_keep;
  bool model_scale_set = false;
  bool model_width_set = false;
  std::vector<std::string> languages;
  std::vector<NamedText> traits;
  std::vector<CreatureAction> actions;
  std::vector<WeaponAttack> attacks;
  Defenses defenses;
  std::vector<Condition> condition_immunities;
  std::vector<Ability> save_proficiencies;
  LegendaryActions legendary;
  int legendary_resistance = 0;
};

struct Character {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string race;
  std::string class_name;
  std::string model;
  std::string portrait;
  std::string subclass;
  int level = 1;
  std::string size;
  std::string alignment;
  int armor_class = 0;
  std::string armor_note;
  int hit_points = 0;
  std::string hit_dice;
  int speed_walk = 30;
  AbilityScores abilities;
  std::vector<WeaponAttack> attacks;
  std::vector<std::string> equipment;
  std::string equipped_main_hand;
  std::string equipped_off_hand;
  std::string equipped_armor;
  std::vector<std::string> armor_proficiencies;
  std::vector<std::string> weapon_proficiencies;
  std::string fighting_style;
  Defenses defenses;
  std::vector<Ability> save_proficiencies;
  Spellcasting spellcasting;
  std::vector<std::string> features;
  std::vector<std::string> traits;
  int sneak_attack_dice = 0;
  int darkvision_feet = 0;
  int view_distance_feet = kDefaultViewDistanceFeet;
  int passive_perception = 0;
  int perception_bonus = 0;
  int stealth_bonus = 0;
  bool perception_proficient = false;
  bool stealth_proficient = false;
  std::vector<std::string> skills;
  int copper = 0;
  int xp = 0;
};

struct SpellVfxDef {
  bool present = false;
  std::string delivery;
  std::string cast_color;
  std::string impact;
  std::string linger;
  float camera_shake = -1.0f;
};

struct Spell {
  int schema_version = 0;
  std::string id;
  std::string name;
  int level = 0;
  std::string school;
  std::string casting_time;
  std::string range;
  std::string components;
  std::string duration;
  std::string description;
  std::string damage;
  std::string damage_type;
  std::string resolution;  // spell_attack, save, auto, heal
  std::string attack_kind;  // ranged, melee
  std::string save_ability;
  bool half_on_save = false;
  std::string healing;
  int range_feet = 0;
  std::string area;  // cone, none
  int area_size_feet = 0;
  int missiles = 0;
  bool ritual = false;
  bool concentration = false;
  bool ignore_cover = false;
  int max_targets = 1;
  int upcast_missiles = 0;
  std::string upcast_damage;
  std::string upcast_healing;
  std::string cantrip_scale_5;
  std::string cantrip_scale_11;
  std::string cantrip_scale_17;
  std::string reaction_trigger;
  SpellVfxDef vfx;
};

struct EquipmentBundle {
  int choose = 1;
  std::vector<std::vector<std::string>> options;
};

struct SubraceDef {
  std::string id;
  std::string name;
  AbilityScores ability_bonuses;
  std::vector<std::string> traits;
  std::vector<std::string> weapon_proficiencies;
  std::vector<std::string> armor_proficiencies;
  int hp_per_level = 0;
  int extra_languages = 0;
  std::string cantrip_ability;
};

struct RaceDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string size;
  int speed = 30;
  int darkvision_feet = 0;
  std::vector<std::string> languages;
  AbilityScores ability_bonuses;
  std::vector<std::string> traits;
  std::vector<std::string> weapon_proficiencies;
  std::vector<std::string> armor_proficiencies;
  std::vector<std::string> tool_proficiencies;
  std::vector<std::string> tool_choices;
  int tool_choice_count = 0;
  std::vector<std::string> skill_proficiencies;
  int skill_choice_count = 0;
  int extra_languages = 0;
  int flexible_ability_count = 0;
  int flexible_ability_bonus = 0;
  int hp_per_level = 0;
  std::string model;
  float model_scale = 1.0f;
  float model_width = 1.0f;
  std::string model_tint;
  std::vector<SubraceDef> subraces;
};

struct BackgroundDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::vector<std::string> skills;
  int languages = 0;
  std::vector<std::string> tools;
  std::vector<std::string> equipment;
  std::string feature;
};

struct ClassDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  int hit_die = 8;
  std::string spellcasting;  // none, full
  std::string spellcasting_ability;
  std::string spell_prepare;  // prepared, known
  std::vector<std::vector<int>> slots_by_level;  // index 0 = character level 1
  std::vector<std::pair<int, std::vector<std::string>>> features_by_level;
  std::vector<Ability> saving_throws;
  std::vector<std::string> armor_proficiencies;
  std::vector<std::string> weapon_proficiencies;
  std::vector<std::string> tool_proficiencies;
  std::vector<std::string> skill_choices;
  int skill_choice_count = 0;
  int expertise_count = 0;
  int subclass_level = 0;
  std::vector<std::string> subclasses;
  std::vector<std::string> fighting_styles;
  std::vector<int> asi_levels;
  std::vector<int> cantrips_known;     // index 0 = level 1
  std::vector<int> spellbook_spells;   // index 0 = level 1
  std::string spells_prepared_formula;
  std::vector<int> sneak_attack;  // d6 count, index 0 = level 1
  std::vector<std::pair<int, std::vector<std::string>>> domain_spells;
  std::vector<std::pair<int, std::vector<std::string>>> spell_list;
  std::vector<EquipmentBundle> starting_equipment;
  std::string model;
  std::string model_tint;
  std::vector<std::string> model_keep;
};

struct LightDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string kind;
  int bright_feet = 20;
  int dim_feet = 20;
};

struct EncounterSpawn {
  std::string file;
  std::string instance_id;
  int x = 0;
  int y = 0;
};

struct EncounterLight {
  std::string id;
  std::string kind;
  std::string file;
  int x = 0;
  int y = 0;
  int bright_feet = 0;
  int dim_feet = 0;
};

struct EncounterTrigger {
  std::string id;
  std::string kind;  // notice, region, attack
  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;
  int radius_feet = 0;
};

struct EncounterContainer {
  std::string id;
  std::string name;
  std::string loot_table;
  std::string scene_node;
  int x = 0;
  int y = 0;
  bool throwable = false;
  std::string item;  // item dropped when this loose object is thrown
};

// Campaigns react to a room door opening through these YAML effects.
struct DoorOpenEffect {
  std::string type;  // set_flag, start_dialogue, start_combat, start_encounter, set_hostile
  std::string key;
  std::string value;
};

// A door inside one encounter map. Closed doors hide `area` cells until opened.
struct EncounterDoor {
  std::string id;
  std::string name;
  bool closed = true;
  bool locked = false;
  std::vector<std::pair<int, int>> cells;
  std::vector<std::pair<int, int>> area;
  std::vector<DoorOpenEffect> on_open;
};

struct EncounterNpc {
  std::string file;
  std::string instance_id;
  int x = 0;
  int y = 0;
};

struct RestInterrupt {
  std::string encounter;
  int chance = 0;
};

struct SubAreaDef {
  std::string id;
  std::string name;
  float min_x = 0.0f;
  float min_z = 0.0f;
  float max_x = 0.0f;
  float max_z = 0.0f;
  bool interior = false;
  std::string roof_group;
  std::string ambient;
};

struct EncounterDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string region;
  std::string map_scene;
  std::vector<SubAreaDef> sub_areas;
  int width = 0;
  int height = 0;
  AmbientLight ambient = AmbientLight::Bright;
  int join_radius_feet = -1;  // <0 means use campaign rules / default 30
  int notice_radius_feet = -1;  // <0 means use campaign rules / default 35
  struct ElevationCell {
    int x = 0;
    int y = 0;
    int feet = 0;
  };
  struct InitialSurface {
    std::string id;
    std::vector<std::pair<int, int>> cells;
    int duration_rounds = 0;
    int save_dc = 0;
  };
  std::vector<std::pair<int, int>> difficult;
  std::vector<std::pair<int, int>> blocked;
  std::vector<ElevationCell> elevation;
  std::vector<InitialSurface> surfaces;
  std::vector<EncounterSpawn> party;
  std::vector<EncounterSpawn> enemies;
  std::vector<EncounterLight> lights;
  std::vector<EncounterTrigger> triggers;
  std::vector<EncounterContainer> containers;
  std::vector<EncounterNpc> npcs;
  std::vector<EncounterDoor> doors;
  std::vector<EncounterTrap> traps;
  EncounterLair lair;
  ImmersionDef immersion;
  std::string rest = "short";  // none, short, long
  RestInterrupt rest_interrupt;
  ProceduralConfig procedural;
};

inline constexpr const char* kSampleExplorationEncounter =
    "srd51/encounters/sample_exploration.yaml";
inline constexpr const char* kSampleSkirmishEncounter =
    "srd51/encounters/sample_skirmish.yaml";

Creature load_creature_file(const std::string& path,
                            const std::string& schema_path);
Spell load_spell_file(const std::string& path, const std::string& schema_path);
Character load_character_file(const std::string& path,
                              const std::string& schema_path);
EncounterDef load_encounter_file(const std::string& path,
                                 const std::string& schema_path);
LightDef load_light_file(const std::string& path, const std::string& schema_path);
ClassDef load_class_file(const std::string& path, const std::string& schema_path);
RaceDef load_race_file(const std::string& path, const std::string& schema_path);
BackgroundDef load_background_file(const std::string& path, const std::string& schema_path);

Creature load_creature_yaml(const std::string& yaml,
                            const std::string& schema_yaml);
Spell load_spell_yaml(const std::string& yaml, const std::string& schema_yaml);
Character load_character_yaml(const std::string& yaml,
                              const std::string& schema_yaml);
EncounterDef load_encounter_yaml(const std::string& yaml,
                                 const std::string& schema_yaml);
LightDef load_light_yaml(const std::string& yaml, const std::string& schema_yaml);
ClassDef load_class_yaml(const std::string& yaml, const std::string& schema_yaml);
RaceDef load_race_yaml(const std::string& yaml, const std::string& schema_yaml);
BackgroundDef load_background_yaml(const std::string& yaml, const std::string& schema_yaml);

std::vector<int> spell_slots_for_class(const ClassDef& class_def, int level);
std::string scaled_spell_damage(const Spell& spell, int caster_level, int slot_level);
std::string scaled_spell_healing(const Spell& spell, int slot_level);
int scaled_missile_count(const Spell& spell, int slot_level);
int parse_hit_die_sides(const std::string& hit_dice);
int parse_hit_die_count(const std::string& hit_dice);

}  // namespace hexcore

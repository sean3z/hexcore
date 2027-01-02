// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/content.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/grid.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/vision.hpp"

#include <string>
#include <vector>

namespace hexcore {

enum class Side { Party, Enemy, Neutral };

// Who issues intents for this character. Networking is deferred; the host
// still validates that a submitted player_id matches this owner.
enum class ControlKind { Unclaimed, Player, Ai };

struct ControlOwner {
  ControlKind kind = ControlKind::Unclaimed;
  std::string player_id;

  bool is_player() const { return kind == ControlKind::Player; }
  bool is_ai() const { return kind == ControlKind::Ai; }
  bool is_unclaimed() const { return kind == ControlKind::Unclaimed; }
};

inline ControlOwner player_owner(std::string player_id) {
  ControlOwner owner;
  owner.kind = ControlKind::Player;
  owner.player_id = std::move(player_id);
  return owner;
}

inline ControlOwner ai_owner() {
  ControlOwner owner;
  owner.kind = ControlKind::Ai;
  return owner;
}

struct Actor {
  std::string id;
  std::string content_id;
  std::string name;
  Side side = Side::Party;
  bool is_pc = false;
  int level = 1;
  AbilityScores abilities;
  int armor_class = 10;
  int max_hp = 1;
  int hp = 1;
  int speed = 30;
  GridPos position;
  WorldPos world;
  std::vector<WeaponAttack> attacks;
  Inventory inventory;
  int copper = 0;
  std::vector<std::string> armor_proficiencies;
  std::vector<std::string> weapon_proficiencies;
  std::string fighting_style;
  std::string armor_note;
  bool armor_proficient = true;
  bool stealth_disadvantage = false;
  int base_speed = 30;
  Defenses defenses;
  std::vector<Condition> conditions;
  std::vector<Condition> condition_immunities;
  std::vector<Ability> save_proficiencies;
  Spellcasting spellcasting;
  std::vector<int> slots_remaining;
  std::vector<std::string> features;
  std::vector<std::string> traits;

  int darkvision_feet = 0;
  int blindsight_feet = 0;
  bool inspiration = false;
  bool inspiration_armed = false;
  int lucky_remaining = 0;
  bool lucky_ready = false;
  bool breath_weapon_available = false;
  std::string injury;
  int ammo_spent = 0;
  int view_distance_feet = kDefaultViewDistanceFeet;
  int passive_perception = 10;
  int perception_bonus = 0;
  int stealth_bonus = 0;
  bool hidden = false;
  bool grayscale_sight = false;  // darkvision in darkness: no color
  bool in_combat = false;
  int joins_on_round = 0;

  ControlOwner control;
  std::string follow_target_id;  // empty = moves independently
  float follow_stuck_seconds = 0.0f;
  std::vector<WorldPos> explore_path;
  float facing_x = 1.0f;
  float facing_y = 0.0f;

  bool action_available = true;
  bool bonus_available = true;
  bool reaction_available = true;
  bool bonus_spell_cast_this_turn = false;
  bool leveled_spell_cast_this_turn = false;
  int movement_remaining = 30;
  bool dodging = false;
  bool disengaged = false;
  bool second_wind_available = false;
  bool action_surge_available = false;
  bool arcane_recovery_available = false;
  int channel_divinity_remaining = 0;
  int sneak_attack_dice = 0;
  int attacks_remaining = 1;
  bool sneak_attack_used = false;
  bool raging = false;
  int rage_remaining = 0;
  bool reckless = false;
  int ki_remaining = 0;
  int lay_on_hands_remaining = 0;
  int inspiration_die = 0;
  bool stunning_strike_armed = false;
  bool wild_shaped = false;
  int hit_dice_remaining = 1;
  int hit_die_sides = 8;
  std::vector<int> slots_max;
  std::string concentrating_spell;
  std::vector<std::string> bless_targets;
  std::string blessed_by;
  int shield_bonus = 0;
  bool surprised = false;
  bool turned = false;
  int death_successes = 0;
  int death_failures = 0;
  std::string fear_source_id;
  std::string charmed_by;
  std::string grappled_by;
  int exhaustion = 0;
  int aid_bonus = 0;
  int mage_armor_base = 0;
  int faith_bonus = 0;
  int mirror_images = 0;
  bool flying = false;
  bool beacon_of_hope = false;
  bool hasted = false;
  bool blurred = false;
  bool divine_favor = false;
  bool shillelagh = false;
  bool baned = false;
  bool sanctuary = false;
  bool slowed = false;
  bool guided = false;
  bool guiding_bolt = false;
  bool heroism = false;
  int sorcery_points = 0;
  int indomitable_remaining = 0;
  bool divine_intervention_available = false;
  bool wholeness_available = false;
  bool dark_ones_luck_available = false;
  bool divine_strike_used = false;
  bool empowered_spell_armed = false;
  bool countercharm_active = false;
  std::string chosen_resistance;
  bool last_save_failed = false;
  int last_save_natural = 0;
  int last_save_total = 0;
  int last_save_dc = 0;
  bool free_movement = false;
  bool resistance_ready = false;
  bool chill_touch_lock = false;
  bool mockery_disadvantage = false;
  bool branding_smite_armed = false;
  int acid_arrow_pending = 0;
  int magic_weapon_bonus = 0;
  std::string marked_by;
  std::string repeat_save_spell;
  std::string repeat_save_source;
  std::vector<std::string> attuned;
  bool readied = false;
  bool offhand_available = false;
  bool antitoxin = false;
  bool relentless_used = false;
  std::string creature_type;
  std::string race;
  std::string class_name;
  std::string size;
  std::string model;
  std::string portrait;
  int temp_hp = 0;
  float model_scale = 1.0f;
  float model_width = 1.0f;
  std::string model_tint;
  std::vector<std::string> model_keep;
  std::string challenge;
  int xp = 0;
  std::vector<std::string> skills;
  bool is_npc = false;
  std::string disposition;
  std::string dialogue_id;
  std::string hostile_flag;
  bool ambient = false;
  std::string pose;
  int facing_yaw = 0;
  int legendary_max = 0;
  int legendary_remaining = 0;
  std::vector<LegendaryOption> legendary_options;
  int legendary_resistance_max = 0;
  int legendary_resistance_remaining = 0;

  bool has_feature(const std::string& feature) const;
  bool has_trait(const std::string& trait) const;
  bool conscious() const;
  bool alive() const;
  int proficiency() const;
  bool proficient_in_save(Ability ability) const;
  Senses senses() const;
  bool follows() const { return !follow_target_id.empty(); }
};

Actor actor_from_character(const Character& character, const std::string& instance_id,
                           GridPos position);
Actor actor_from_creature(const Creature& creature, const std::string& instance_id,
                          GridPos position);

int weapon_attack_bonus(const Actor& actor, const WeaponAttack& attack);
Ability weapon_attack_ability(const Actor& actor, const WeaponAttack& attack);

void sync_world_from_grid(Actor& actor);
void sync_grid_from_world(Actor& actor);

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/content.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/grid.hpp"

#include <string>
#include <vector>

namespace hexcore {

enum class Side { Party, Enemy };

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
  std::vector<WeaponAttack> attacks;
  Defenses defenses;
  std::vector<Condition> conditions;
  std::vector<Condition> condition_immunities;
  std::vector<Ability> save_proficiencies;
  Spellcasting spellcasting;
  std::vector<int> slots_remaining;
  std::vector<std::string> features;
  std::vector<std::string> traits;

  bool action_available = true;
  bool bonus_available = true;
  bool reaction_available = true;
  int movement_remaining = 30;
  bool dodging = false;
  bool disengaged = false;
  bool second_wind_available = false;
  int death_successes = 0;
  int death_failures = 0;
  std::string fear_source_id;

  bool has_feature(const std::string& feature) const;
  bool has_trait(const std::string& trait) const;
  bool conscious() const;
  bool alive() const;
  int proficiency() const;
  bool proficient_in_save(Ability ability) const;
};

Actor actor_from_character(const Character& character, const std::string& instance_id,
                           GridPos position);
Actor actor_from_creature(const Creature& creature, const std::string& instance_id,
                          GridPos position);

int weapon_attack_bonus(const Actor& actor, const WeaponAttack& attack);
Ability weapon_attack_ability(const Actor& actor, const WeaponAttack& attack);

}  // namespace hexcore

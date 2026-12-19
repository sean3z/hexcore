// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"

#include <string>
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
  int hit_points = 0;
  std::string hit_dice;
  int speed_walk = 0;
  AbilityScores abilities;
  int passive_perception = 0;
  std::string challenge;
  int xp = 0;
  std::vector<std::string> languages;
  std::vector<NamedText> traits;
  std::vector<CreatureAction> actions;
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
};

Creature load_creature_file(const std::string& path,
                            const std::string& schema_path);
Spell load_spell_file(const std::string& path, const std::string& schema_path);

Creature load_creature_yaml(const std::string& yaml,
                            const std::string& schema_yaml);
Spell load_spell_yaml(const std::string& yaml, const std::string& schema_yaml);

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <array>
#include <string_view>

namespace hexcore {

enum class Ability { Strength, Dexterity, Constitution, Intelligence, Wisdom, Charisma };

inline constexpr int kAbilityCount = 6;
inline constexpr int kMinAbilityScore = 1;
inline constexpr int kMaxAbilityScore = 30;
inline constexpr int kMinLevel = 1;
inline constexpr int kMaxLevel = 20;
inline constexpr int kMaxPartySize = 6;

const char* ability_name(Ability ability);
const char* ability_abbrev(Ability ability);
Ability parse_ability(std::string_view text);

// 5E ability modifier: floor((score - 10) / 2).
int ability_modifier(int score);

// Proficiency bonus for character levels 1–20.
int proficiency_bonus(int level);

struct AbilityScores {
  int strength = 10;
  int dexterity = 10;
  int constitution = 10;
  int intelligence = 10;
  int wisdom = 10;
  int charisma = 10;

  int score(Ability ability) const;
  int modifier(Ability ability) const;
  void set(Ability ability, int value);
};

}  // namespace hexcore

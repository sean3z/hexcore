// SPDX-License-Identifier: Apache-2.0
#include "hexcore/ability.hpp"

#include "hexcore/error.hpp"

#include <cctype>
#include <string>

namespace hexcore {
namespace {

std::string lower_copy(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

void validate_score(int score) {
  if (score < kMinAbilityScore || score > kMaxAbilityScore) {
    throw Error("ability score must be between 1 and 30");
  }
}

}  // namespace

const char* ability_name(Ability ability) {
  switch (ability) {
    case Ability::Strength:
      return "Strength";
    case Ability::Dexterity:
      return "Dexterity";
    case Ability::Constitution:
      return "Constitution";
    case Ability::Intelligence:
      return "Intelligence";
    case Ability::Wisdom:
      return "Wisdom";
    case Ability::Charisma:
      return "Charisma";
  }
  throw Error("unknown ability");
}

const char* ability_abbrev(Ability ability) {
  switch (ability) {
    case Ability::Strength:
      return "STR";
    case Ability::Dexterity:
      return "DEX";
    case Ability::Constitution:
      return "CON";
    case Ability::Intelligence:
      return "INT";
    case Ability::Wisdom:
      return "WIS";
    case Ability::Charisma:
      return "CHA";
  }
  throw Error("unknown ability");
}

Ability parse_ability(std::string_view text) {
  const std::string key = lower_copy(text);
  if (key == "str" || key == "strength") {
    return Ability::Strength;
  }
  if (key == "dex" || key == "dexterity") {
    return Ability::Dexterity;
  }
  if (key == "con" || key == "constitution") {
    return Ability::Constitution;
  }
  if (key == "int" || key == "intelligence") {
    return Ability::Intelligence;
  }
  if (key == "wis" || key == "wisdom") {
    return Ability::Wisdom;
  }
  if (key == "cha" || key == "charisma") {
    return Ability::Charisma;
  }
  throw Error("unknown ability name");
}

int ability_modifier(int score) {
  validate_score(score);
  // Integer division toward zero is wrong for negative values, so floor.
  const int delta = score - 10;
  if (delta >= 0) {
    return delta / 2;
  }
  return (delta - 1) / 2;
}

int proficiency_bonus(int level) {
  if (level < kMinLevel || level > kMaxLevel) {
    throw Error("level must be between 1 and 20");
  }
  return 2 + (level - 1) / 4;
}

int AbilityScores::score(Ability ability) const {
  switch (ability) {
    case Ability::Strength:
      return strength;
    case Ability::Dexterity:
      return dexterity;
    case Ability::Constitution:
      return constitution;
    case Ability::Intelligence:
      return intelligence;
    case Ability::Wisdom:
      return wisdom;
    case Ability::Charisma:
      return charisma;
  }
  throw Error("unknown ability");
}

int AbilityScores::modifier(Ability ability) const {
  return ability_modifier(score(ability));
}

void AbilityScores::set(Ability ability, int value) {
  validate_score(value);
  switch (ability) {
    case Ability::Strength:
      strength = value;
      return;
    case Ability::Dexterity:
      dexterity = value;
      return;
    case Ability::Constitution:
      constitution = value;
      return;
    case Ability::Intelligence:
      intelligence = value;
      return;
    case Ability::Wisdom:
      wisdom = value;
      return;
    case Ability::Charisma:
      charisma = value;
      return;
  }
  throw Error("unknown ability");
}

}  // namespace hexcore

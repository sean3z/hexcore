// SPDX-License-Identifier: Apache-2.0
#include "hexcore/damage.hpp"

#include "hexcore/error.hpp"

#include <cctype>

namespace hexcore {
namespace {

std::string lower_copy(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

}  // namespace

const char* damage_type_name(DamageType type) {
  switch (type) {
    case DamageType::Acid:
      return "acid";
    case DamageType::Bludgeoning:
      return "bludgeoning";
    case DamageType::Cold:
      return "cold";
    case DamageType::Fire:
      return "fire";
    case DamageType::Force:
      return "force";
    case DamageType::Lightning:
      return "lightning";
    case DamageType::Necrotic:
      return "necrotic";
    case DamageType::Piercing:
      return "piercing";
    case DamageType::Poison:
      return "poison";
    case DamageType::Psychic:
      return "psychic";
    case DamageType::Radiant:
      return "radiant";
    case DamageType::Slashing:
      return "slashing";
    case DamageType::Thunder:
      return "thunder";
  }
  throw Error("unknown damage type");
}

DamageType parse_damage_type(std::string_view text) {
  const std::string key = lower_copy(text);
  if (key == "acid") {
    return DamageType::Acid;
  }
  if (key == "bludgeoning") {
    return DamageType::Bludgeoning;
  }
  if (key == "cold") {
    return DamageType::Cold;
  }
  if (key == "fire") {
    return DamageType::Fire;
  }
  if (key == "force") {
    return DamageType::Force;
  }
  if (key == "lightning") {
    return DamageType::Lightning;
  }
  if (key == "necrotic") {
    return DamageType::Necrotic;
  }
  if (key == "piercing") {
    return DamageType::Piercing;
  }
  if (key == "poison") {
    return DamageType::Poison;
  }
  if (key == "psychic") {
    return DamageType::Psychic;
  }
  if (key == "radiant") {
    return DamageType::Radiant;
  }
  if (key == "slashing") {
    return DamageType::Slashing;
  }
  if (key == "thunder") {
    return DamageType::Thunder;
  }
  throw Error("unknown damage type");
}

bool has_damage_type(const std::vector<DamageType>& types, DamageType type) {
  for (DamageType entry : types) {
    if (entry == type) {
      return true;
    }
  }
  return false;
}

int apply_defenses(int amount, DamageType type, const Defenses& defenses) {
  if (amount <= 0) {
    return 0;
  }
  if (has_damage_type(defenses.immunities, type)) {
    return 0;
  }
  int result = amount;
  if (has_damage_type(defenses.resistances, type)) {
    result /= 2;
  }
  if (has_damage_type(defenses.vulnerabilities, type)) {
    result *= 2;
  }
  return result;
}

}  // namespace hexcore

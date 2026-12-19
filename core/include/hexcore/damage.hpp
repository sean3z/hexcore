// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace hexcore {

enum class DamageType {
  Acid,
  Bludgeoning,
  Cold,
  Fire,
  Force,
  Lightning,
  Necrotic,
  Piercing,
  Poison,
  Psychic,
  Radiant,
  Slashing,
  Thunder
};

const char* damage_type_name(DamageType type);
DamageType parse_damage_type(std::string_view text);

struct Defenses {
  std::vector<DamageType> resistances;
  std::vector<DamageType> vulnerabilities;
  std::vector<DamageType> immunities;
};

// 2014 order: immunity, then resistance (half, round down), then vulnerability
// (double). Multiple instances of the same kind count once. Resistance and
// vulnerability to the same type cancel after that sequence.
int apply_defenses(int amount, DamageType type, const Defenses& defenses);

bool has_damage_type(const std::vector<DamageType>& types, DamageType type);

}  // namespace hexcore

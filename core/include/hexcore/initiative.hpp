// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/dice.hpp"
#include "hexcore/modifier.hpp"

#include <string>
#include <vector>

namespace hexcore {

struct Combatant {
  std::string id;
  int dexterity = 10;
  bool advantage = false;
};

struct InitiativeEntry {
  std::string id;
  int dexterity = 10;
  int dexterity_modifier = 0;
  int natural = 0;
  int total = 0;
};

// Rolls 1d20 + Dexterity modifier for each combatant.
// Order: higher total first; ties break on higher Dexterity score;
// remaining ties break on combatant id for determinism.
std::vector<InitiativeEntry> roll_initiative(DiceEngine& dice,
                                             const std::vector<Combatant>& combatants,
                                             EventBus* bus = nullptr);

std::string format_initiative_modifier(int modifier);
std::string format_initiative_log(const std::string& display_name, const InitiativeEntry& entry);

}  // namespace hexcore

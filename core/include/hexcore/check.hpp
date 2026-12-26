// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/modifier.hpp"

namespace hexcore {

struct CheckRequest {
  AbilityScores scores;
  Ability ability = Ability::Strength;
  int dc = 10;
  int level = 1;
  bool proficient = false;
  RollMode mode = RollMode::Normal;
  std::string source_id;
};

struct CheckResult {
  int natural = 0;
  int ability_mod = 0;
  int proficiency = 0;
  int extra = 0;
  int total = 0;
  int dc = 0;
  bool success = false;
  RollMode mode = RollMode::Normal;
};

CheckResult ability_check(DiceEngine& dice, const CheckRequest& request,
                          EventBus* bus = nullptr);
CheckResult saving_throw(DiceEngine& dice, const CheckRequest& request,
                         EventBus* bus = nullptr);

}  // namespace hexcore

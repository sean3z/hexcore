// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/check.hpp"

void test_checks() {
  using namespace hexcore;

  DiceEngine dice(123);
  CheckRequest request;
  request.scores.set(Ability::Strength, 16);
  request.ability = Ability::Strength;
  request.dc = 12;
  request.level = 5;
  request.proficient = true;
  request.source_id = "pc-1";

  const CheckResult check = ability_check(dice, request);
  CHECK_EQ(check.ability_mod, 3);
  CHECK_EQ(check.proficiency, 3);
  CHECK_EQ(check.total, check.natural + 6);
  CHECK_EQ(check.success, check.total >= 12);
  CHECK_EQ(dice.log().size(), 1u);

  DiceEngine save_dice(123);
  CheckRequest save = request;
  save.ability = Ability::Dexterity;
  save.scores.set(Ability::Dexterity, 14);
  save.proficient = false;
  save.level = 1;
  save.dc = 13;
  const CheckResult saving = saving_throw(save_dice, save);
  CHECK_EQ(saving.ability_mod, 2);
  CHECK_EQ(saving.proficiency, 0);
  CHECK_EQ(saving.total, saving.natural + 2);
  CHECK_EQ(saving.success, saving.total >= 13);
}

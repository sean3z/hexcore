// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/ability.hpp"

void test_ability() {
  using namespace hexcore;

  CHECK_EQ(ability_modifier(1), -5);
  CHECK_EQ(ability_modifier(8), -1);
  CHECK_EQ(ability_modifier(9), -1);
  CHECK_EQ(ability_modifier(10), 0);
  CHECK_EQ(ability_modifier(11), 0);
  CHECK_EQ(ability_modifier(12), 1);
  CHECK_EQ(ability_modifier(15), 2);
  CHECK_EQ(ability_modifier(20), 5);
  CHECK_EQ(ability_modifier(30), 10);

  CHECK_EQ(proficiency_bonus(1), 2);
  CHECK_EQ(proficiency_bonus(4), 2);
  CHECK_EQ(proficiency_bonus(5), 3);
  CHECK_EQ(proficiency_bonus(8), 3);
  CHECK_EQ(proficiency_bonus(9), 4);
  CHECK_EQ(proficiency_bonus(13), 5);
  CHECK_EQ(proficiency_bonus(17), 6);
  CHECK_EQ(proficiency_bonus(20), 6);

  AbilityScores scores;
  scores.set(Ability::Dexterity, 16);
  CHECK_EQ(scores.modifier(Ability::Dexterity), 3);
  CHECK(parse_ability("dex") == Ability::Dexterity);
  CHECK_EQ(std::string(ability_abbrev(Ability::Wisdom)), "WIS");
  CHECK_EQ(kMaxPartySize, 6);
}

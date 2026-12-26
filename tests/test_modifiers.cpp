// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/check.hpp"
#include "hexcore/modifier.hpp"

void test_modifiers() {
  using namespace hexcore;

  DiceEngine dice(2024);
  EventBus bus;
  ExtraDiceModifier bless_like(EventType::AttackRoll, parse_dice("1d4"));
  bus.subscribe(EventType::AttackRoll, &bless_like);
  CHECK_EQ(bus.listener_count(EventType::AttackRoll), 1u);

  GameEvent attack;
  attack.type = EventType::AttackRoll;
  attack.source_id = "pc-1";
  attack.dice = &dice;
  attack.value = 12;
  bus.emit(attack);
  CHECK(attack.value >= 13 && attack.value <= 16);
  CHECK_EQ(dice.log().size(), 1u);
  CHECK_EQ(dice.log().front().notation, "1d4");

  GameEvent ignored;
  ignored.type = EventType::SavingThrow;
  ignored.value = 10;
  ignored.dice = &dice;
  bus.emit(ignored);
  CHECK_EQ(ignored.value, 10);

  DiceEngine check_dice(50);
  EventBus check_bus;
  FlatBonusModifier guidance(EventType::AbilityCheck, 2);
  check_bus.subscribe(EventType::AbilityCheck, &guidance);

  CheckRequest request;
  request.scores.set(Ability::Wisdom, 10);
  request.ability = Ability::Wisdom;
  request.dc = 10;
  const CheckResult result = ability_check(check_dice, request, &check_bus);
  CHECK_EQ(result.extra, 2);
  CHECK_EQ(result.total, result.natural + 2);
}

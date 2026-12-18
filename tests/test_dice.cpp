// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/dice.hpp"
#include "hexcore/error.hpp"

void test_dice() {
  using namespace hexcore;

  const DiceExpr simple = parse_dice("2d6+3");
  CHECK_EQ(simple.count, 2);
  CHECK_EQ(simple.sides, 6);
  CHECK_EQ(simple.modifier, 3);

  const DiceExpr bare = parse_dice("d20");
  CHECK_EQ(bare.count, 1);
  CHECK_EQ(bare.sides, 20);

  const DiceExpr negative = parse_dice("1d8-1");
  CHECK_EQ(negative.modifier, -1);

  const DiceExpr adv = parse_dice("1d20+5 adv");
  CHECK(adv.mode == RollMode::Advantage);
  CHECK_EQ(adv.modifier, 5);

  CHECK_THROWS(parse_dice(""));
  CHECK_THROWS(parse_dice("2d6*2"));
  CHECK_THROWS(parse_dice("2d6 adv"));

  DiceEngine a(42);
  DiceEngine b(42);
  const RollResult ra = a.roll("3d6+1");
  const RollResult rb = b.roll("3d6+1");
  CHECK_EQ(ra.total, rb.total);
  CHECK_EQ(ra.dice.size(), 3u);
  CHECK_EQ(a.log().size(), 1u);
  CHECK_EQ(a.log().front().notation, "3d6+1");
  CHECK_EQ(a.log().front().total, ra.total);

  DiceEngine c(42);
  const RollResult first = c.roll("1d20");
  const RollResult second = c.roll("1d20");
  DiceEngine d(42);
  CHECK_EQ(d.roll("1d20").total, first.total);
  CHECK_EQ(d.roll("1d20").total, second.total);
  CHECK(first.total >= 1 && first.total <= 20);

  DiceEngine adv_engine(7);
  const RollResult advantage = adv_engine.roll("1d20 adv");
  CHECK_EQ(advantage.dice.size(), 1u);
  CHECK_EQ(advantage.dropped.size(), 1u);
  CHECK(advantage.dice.front() >= advantage.dropped.front());
  CHECK_EQ(adv_engine.log().size(), 1u);
  CHECK(adv_engine.log().front().mode == RollMode::Advantage);

  DiceEngine dis_engine(7);
  const RollResult disadvantage = dis_engine.roll("1d20 dis");
  CHECK(disadvantage.dice.front() <= disadvantage.dropped.front());

  DiceEngine log_engine(99);
  log_engine.roll("1d4");
  log_engine.roll("1d4");
  CHECK_EQ(log_engine.log().size(), 2u);
  CHECK_EQ(log_engine.log()[0].sequence, 1u);
  CHECK_EQ(log_engine.log()[1].sequence, 2u);

  DiceEngine try_engine(3);
  const RollOutcome good = try_engine.try_roll("1d6+1");
  CHECK(good.ok);
  CHECK_EQ(good.value.dice.size(), 1u);
  const RollOutcome bad = try_engine.try_roll("nope");
  CHECK(!bad.ok);
  CHECK(!bad.error.empty());
}

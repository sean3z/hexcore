// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/initiative.hpp"

void test_initiative() {
  using namespace hexcore;

  // Search seeds until two combatants tie on the d20 so the Dexterity
  // tiebreak is observable. The engine is deterministic, so the same seed
  // always yields the same order.
  bool found_tie = false;
  for (std::uint64_t seed = 1; seed < 5000 && !found_tie; ++seed) {
    DiceEngine probe(seed);
    const int first = probe.roll("1d20").dice.front();
    const int second = probe.roll("1d20").dice.front();
    if (first != second) {
      continue;
    }

    DiceEngine dice(seed);
    const std::vector<Combatant> combatants = {
        {"slow", 10},
        {"quick", 16},
    };
    const auto order = roll_initiative(dice, combatants);
    CHECK_EQ(order.size(), 2u);
    CHECK_EQ(order[0].natural, order[1].natural);
    CHECK_EQ(order[0].id, "quick");
    CHECK_EQ(order[1].id, "slow");
    CHECK(order[0].dexterity > order[1].dexterity);
    found_tie = true;
  }
  CHECK(found_tie);

  DiceEngine ordered(1);
  const auto result = roll_initiative(ordered, {{"a", 10}, {"b", 10}});
  CHECK_EQ(result.size(), 2u);
  CHECK(result[0].total >= result[1].total);
  CHECK_EQ(ordered.log().size(), 2u);
}

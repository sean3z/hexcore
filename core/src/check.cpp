// SPDX-License-Identifier: Apache-2.0
#include "hexcore/check.hpp"

#include "hexcore/error.hpp"

namespace hexcore {
namespace {

CheckResult resolve_d20(DiceEngine& dice, const CheckRequest& request, EventType type,
                        EventBus* bus) {
  if (request.dc < 0) {
    throw Error("DC must be non-negative");
  }

  DiceExpr expr;
  expr.count = 1;
  expr.sides = 20;
  expr.mode = request.mode;
  const RollResult rolled = dice.roll(expr);

  CheckResult result;
  result.natural = rolled.dice.empty() ? 0 : rolled.dice.front();
  result.ability_mod = request.scores.modifier(request.ability);
  result.proficiency = request.proficient ? proficiency_bonus(request.level) : 0;
  result.dc = request.dc;
  result.mode = request.mode;
  result.total = result.natural + result.ability_mod + result.proficiency;

  if (bus != nullptr) {
    GameEvent event;
    event.type = type;
    event.source_id = request.source_id;
    event.value = result.total;
    event.dice = &dice;
    bus->emit(event);
    result.extra = event.value - result.total;
    result.total = event.value;
  }

  dice.revise_last(result.ability_mod + result.proficiency + result.extra, result.total);
  if (RollLogEntry* entry = dice.last_entry()) {
    if (entry->actor_id.empty()) {
      entry->actor_id = request.source_id;
    }
    if (entry->label.empty()) {
      entry->label = type == EventType::SavingThrow ? "Save" : "Check";
    }
  }

  // 2014 ability checks and saving throws succeed when the total meets the DC.
  // Natural 20 and natural 1 are not automatic success or failure here.
  result.success = result.total >= result.dc;
  return result;
}

}  // namespace

CheckResult ability_check(DiceEngine& dice, const CheckRequest& request, EventBus* bus) {
  return resolve_d20(dice, request, EventType::AbilityCheck, bus);
}

CheckResult saving_throw(DiceEngine& dice, const CheckRequest& request, EventBus* bus) {
  return resolve_d20(dice, request, EventType::SavingThrow, bus);
}

}  // namespace hexcore

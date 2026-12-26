// SPDX-License-Identifier: Apache-2.0
#include "hexcore/initiative.hpp"

#include "hexcore/ability.hpp"
#include "hexcore/error.hpp"

#include <algorithm>

namespace hexcore {

std::vector<InitiativeEntry> roll_initiative(DiceEngine& dice,
                                             const std::vector<Combatant>& combatants,
                                             EventBus* bus) {
  std::vector<InitiativeEntry> order;
  order.reserve(combatants.size());

  for (const Combatant& combatant : combatants) {
    if (combatant.id.empty()) {
      throw Error("combatant id must not be empty");
    }
    DiceExpr expr;
    expr.count = 1;
    expr.sides = 20;
    if (combatant.advantage) {
      expr.mode = RollMode::Advantage;
    }
    dice.begin_roll_group(combatant.id);
    dice.set_roll_label("Initiative");
    const RollResult rolled = dice.roll(expr);

    InitiativeEntry entry;
    entry.id = combatant.id;
    entry.dexterity = combatant.dexterity;
    entry.dexterity_modifier = ability_modifier(combatant.dexterity);
    entry.natural = rolled.dice.front();
    entry.total = entry.natural + entry.dexterity_modifier;

    if (bus != nullptr) {
      GameEvent event;
      event.type = EventType::InitiativeRoll;
      event.source_id = combatant.id;
      event.value = entry.total;
      event.dice = &dice;
      bus->emit(event);
      entry.total = event.value;
    }
    dice.revise_last(entry.total - entry.natural, entry.total);
    dice.end_roll_group();
    order.push_back(std::move(entry));
  }

  std::stable_sort(order.begin(), order.end(),
                   [](const InitiativeEntry& a, const InitiativeEntry& b) {
                     if (a.total != b.total) {
                       return a.total > b.total;
                     }
                     if (a.dexterity != b.dexterity) {
                       return a.dexterity > b.dexterity;
                     }
                     return a.id < b.id;
                   });
  return order;
}

std::string format_initiative_modifier(int modifier) {
  if (modifier < 0) {
    return std::to_string(modifier);
  }
  return "+" + std::to_string(modifier);
}

std::string format_initiative_log(const std::string& display_name, const InitiativeEntry& entry) {
  return display_name + " initiative " + std::to_string(entry.natural) +
         format_initiative_modifier(entry.dexterity_modifier) + "=" + std::to_string(entry.total);
}

}  // namespace hexcore

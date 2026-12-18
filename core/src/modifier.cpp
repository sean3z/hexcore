// SPDX-License-Identifier: Apache-2.0
#include "hexcore/modifier.hpp"

#include "hexcore/error.hpp"

#include <algorithm>

namespace hexcore {

void EventBus::subscribe(EventType type, Modifier* modifier) {
  if (modifier == nullptr) {
    throw Error("cannot subscribe a null modifier");
  }
  slots_.push_back(Slot{type, modifier});
}

void EventBus::unsubscribe(Modifier* modifier) {
  slots_.erase(std::remove_if(slots_.begin(), slots_.end(),
                              [&](const Slot& slot) { return slot.modifier == modifier; }),
               slots_.end());
}

void EventBus::emit(GameEvent& event) const {
  for (const Slot& slot : slots_) {
    if (slot.type == event.type) {
      slot.modifier->apply(event);
    }
  }
}

std::size_t EventBus::listener_count(EventType type) const {
  return static_cast<std::size_t>(
      std::count_if(slots_.begin(), slots_.end(),
                    [&](const Slot& slot) { return slot.type == type; }));
}

FlatBonusModifier::FlatBonusModifier(EventType type, int bonus)
    : type_(type), bonus_(bonus) {}

void FlatBonusModifier::apply(GameEvent& event) {
  if (event.type == type_) {
    event.value += bonus_;
  }
}

ExtraDiceModifier::ExtraDiceModifier(EventType type, DiceExpr expr)
    : type_(type), expr_(expr) {}

void ExtraDiceModifier::apply(GameEvent& event) {
  if (event.type != type_) {
    return;
  }
  if (event.dice == nullptr) {
    throw Error("extra-dice modifier requires a DiceEngine on the event");
  }
  event.value += event.dice->roll(expr_).total;
}

}  // namespace hexcore

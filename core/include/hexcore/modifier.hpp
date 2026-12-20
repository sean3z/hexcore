// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/dice.hpp"

#include <functional>
#include <string>
#include <vector>

namespace hexcore {

enum class EventType {
  AttackRoll,
  AbilityCheck,
  SavingThrow,
  DamageRoll,
  InitiativeRoll,
  ArmorClass,
  DamageTaken,
  Healing,
  Speed
};

struct GameEvent {
  EventType type = EventType::AttackRoll;
  std::string source_id;
  std::string target_id;
  std::string tag;
  int value = 0;
  DiceEngine* dice = nullptr;
};

// A modifier listens for an event and may change event.value.
// Example: on an attack roll, add 1d4.
class Modifier {
 public:
  virtual ~Modifier() = default;
  virtual void apply(GameEvent& event) = 0;
};

class EventBus {
 public:
  void subscribe(EventType type, Modifier* modifier);
  void unsubscribe(Modifier* modifier);
  void emit(GameEvent& event) const;
  std::size_t listener_count(EventType type) const;

 private:
  struct Slot {
    EventType type;
    Modifier* modifier;
  };
  std::vector<Slot> slots_;
};

// Adds a flat bonus when the matching event fires.
class FlatBonusModifier : public Modifier {
 public:
  FlatBonusModifier(EventType type, int bonus);
  void apply(GameEvent& event) override;

 private:
  EventType type_;
  int bonus_;
};

// Rolls extra dice and adds the total when the matching event fires.
class ExtraDiceModifier : public Modifier {
 public:
  ExtraDiceModifier(EventType type, DiceExpr expr);
  void apply(GameEvent& event) override;

 private:
  EventType type_;
  DiceExpr expr_;
};

}  // namespace hexcore

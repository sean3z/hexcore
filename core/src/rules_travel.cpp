// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"

#include "hexcore/inventory.hpp"

#include <algorithm>

namespace hexcore {

int Encounter::carried_weight(const Actor& actor) const {
  int total = 0;
  const bool bag = find_stack_by_item(actor.inventory, "bag_of_holding") != nullptr;
  for (const ItemStack& stack : actor.inventory.items) {
    const ItemDef* def = find_item(items_, stack.item_id);
    const int weight = def == nullptr ? 1 : def->weight;
    if (bag && stack.item_id != "bag_of_holding") {
      continue;
    }
    total += weight * std::max(1, stack.quantity);
  }
  return total;
}

int Encounter::carry_capacity(const Actor& actor) const {
  int capacity = std::max(1, actor.abilities.strength) * 15;
  if (find_stack_by_item(actor.inventory, "bag_of_holding") != nullptr) {
    capacity += 500;
  }
  return capacity;
}

int Encounter::encumbered_speed(const Actor& actor) const {
  int speed = actor.speed;
  if (!rules_.variant_encumbrance) {
    return speed;
  }
  const int weight = carried_weight(actor);
  const int strength = std::max(1, actor.abilities.strength);
  if (weight > strength * 10) {
    speed -= 20;
  } else if (weight > strength * 5) {
    speed -= 10;
  }
  if (weight > carry_capacity(actor)) {
    speed = 0;
  }
  return std::max(0, speed);
}

IntentResult Encounter::resolve_inspiration(Actor& actor, bool grant) {
  if (!rules_.inspiration) {
    return reject("Inspiration is not enabled");
  }
  if (grant) {
    actor.inspiration = true;
    log_line(actor.name + " gains Inspiration");
  } else {
    if (!actor.inspiration) {
      return reject("no Inspiration to spend");
    }
    actor.inspiration = false;
    actor.inspiration_armed = true;
    log_line(actor.name + " spends Inspiration");
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_travel(Actor& actor, const Intent& intent) {
  if (intent.type == IntentType::Fall) {
    const int feet = std::max(0, intent.quantity) * 10;
    const int dice = std::min(20, std::max(1, feet / 10));
    int damage = 0;
    for (int i = 0; i < dice; ++i) {
      damage += dice_.roll_die(6);
    }
    apply_damage(actor, damage, DamageType::Bludgeoning, false, actor.id);
    if (damage > 0) {
      add_condition(actor.conditions, Condition::Prone);
    }
    log_line(actor.name + " falls " + std::to_string(feet) + " feet for " + std::to_string(damage));
    IntentResult result;
    result.ok = true;
    return result;
  }
  if (!map_.in_bounds(intent.destination)) {
    return reject("destination is out of bounds");
  }
  const int distance = grid_distance_feet(actor.position, intent.destination);
  int limit = actor.abilities.strength;
  int cost = distance;
  if (intent.type == IntentType::Jump) {
    if (actor.movement_remaining < 10) {
      limit = std::max(1, limit / 2);
    }
    if (distance > limit) {
      return reject("jump is farther than Strength allows");
    }
  } else if (intent.type == IntentType::Climb || intent.type == IntentType::Swim) {
    cost = distance * 2;
  }
  if (actor.movement_remaining < cost) {
    return reject("not enough movement");
  }
  actor.movement_remaining -= cost;
  actor.position = intent.destination;
  sync_all_world_from_grid();
  log_line(actor.name + " moves by " + std::string(intent_type_name(intent.type)));
  IntentResult result;
  result.ok = true;
  return result;
}

void Encounter::apply_lingering_injury(Actor& target) {
  if (!target.is_pc) {
    return;
  }
  const int roll = dice_.roll_die(6);
  if (roll <= 2) {
    target.injury = "limp";
    target.speed = std::max(5, target.speed - 5);
  } else if (roll <= 4) {
    target.injury = "broken arm";
  } else {
    target.injury = "internal injury";
    target.max_hp = std::max(1, target.max_hp - 1);
  }
  log_line(target.name + " suffers a lingering injury: " + target.injury);
}

}  // namespace hexcore

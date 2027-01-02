// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"

#include "hexcore/class_features.hpp"
#include "hexcore/check.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/error.hpp"
#include "hexcore/inventory.hpp"

#include <algorithm>
#include <cctype>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

Ability skill_ability(const std::string& skill) {
  const std::string key = lower_copy(skill);
  if (key == "athletics") {
    return Ability::Strength;
  }
  if (key == "acrobatics" || key == "sleight_of_hand" || key == "stealth" ||
      key == "sleight of hand") {
    return Ability::Dexterity;
  }
  if (key == "arcana" || key == "history" || key == "investigation" || key == "nature" ||
      key == "religion") {
    return Ability::Intelligence;
  }
  if (key == "animal_handling" || key == "insight" || key == "medicine" ||
      key == "perception" || key == "survival" || key == "animal handling") {
    return Ability::Wisdom;
  }
  return Ability::Charisma;
}

bool trap_covers(const TrapRuntime& trap, GridPos cell) {
  for (const auto& entry : trap.def.cells) {
    if (entry.first == cell.x && entry.second == cell.y) {
      return true;
    }
  }
  return false;
}

int chebyshev_feet(GridPos a, GridPos b) {
  const int dx = std::abs(a.x - b.x);
  const int dy = std::abs(a.y - b.y);
  return std::max(dx, dy) * 5;
}

}  // namespace

bool Encounter::actor_proficient_in_skill(const Actor& actor, const std::string& skill) const {
  const std::string key = lower_copy(skill);
  for (const std::string& known : actor.skills) {
    if (lower_copy(known) == key) {
      return true;
    }
  }
  if (key == "perception") {
    return actor.perception_bonus > actor.abilities.modifier(Ability::Wisdom);
  }
  return false;
}

int Encounter::skill_bonus(const Actor& actor, const std::string& skill) const {
  const std::string key = lower_copy(skill);
  if (key == "perception") {
    return actor.perception_bonus;
  }
  int bonus = actor.abilities.modifier(skill_ability(skill));
  const bool proficient = actor_proficient_in_skill(actor, skill);
  if (proficient) {
    bonus += actor.proficiency();
  } else {
    bonus += jack_of_all_trades_bonus(actor, false);
  }
  if ((key == "investigation" || key == "sleight_of_hand" || key == "sleight of hand") &&
      !actor_proficient_in_skill(actor, skill)) {
    for (const ItemStack& stack : actor.inventory.items) {
      if (stack.item_id == "thieves_tools" || stack.item_id == "srd51.thieves_tools") {
        bonus += actor.proficiency();
        break;
      }
    }
  }
  return bonus;
}

void Encounter::load_hazards(const EncounterDef& def) {
  traps_.clear();
  for (const EncounterTrap& trap : def.traps) {
    TrapRuntime runtime;
    runtime.def = trap;
    traps_.push_back(std::move(runtime));
  }
  lair_ = def.lair;
  last_lair_action_.clear();
  lair_used_this_round_ = false;
}

void Encounter::restore_traps(const std::vector<TrapRuntime>& traps) {
  for (const TrapRuntime& saved : traps) {
    for (TrapRuntime& trap : traps_) {
      if (trap.def.id == saved.def.id) {
        trap.detected = saved.detected;
        trap.disarmed = saved.disarmed;
        trap.triggered = saved.triggered;
      }
    }
  }
}

int Encounter::legendary_remaining_of(const std::string& actor_id) const {
  const Actor* actor = find_actor(actor_id);
  return actor == nullptr ? 0 : actor->legendary_remaining;
}

void Encounter::apply_save_effect(Actor& target, const std::string& save, int dc,
                                  const std::string& damage, const std::string& damage_type,
                                  bool half_on_save, const std::string& condition,
                                  const std::string& source) {
  if (!target.alive() || target.hp <= 0) {
    return;
  }
  const Ability ability = parse_ability(save);
  CheckRequest request;
  request.scores = target.abilities;
  request.ability = ability;
  request.dc = dc;
  request.level = target.level;
  request.proficient = target.proficient_in_save(ability);
  request.source_id = target.id;
  CheckResult rolled = saving_throw(dice_, request, bus_);
  apply_save_auras(target, rolled);
  target.last_save_failed = !rolled.success;
  target.last_save_natural = rolled.natural;
  target.last_save_total = rolled.total;
  target.last_save_dc = rolled.dc;
  apply_legendary_resistance(target, rolled);
  log_line(target.name + " " + ability_name(ability) + " save vs DC " + std::to_string(dc) +
           ": " + std::to_string(rolled.total) + (rolled.success ? " success" : " failure"));
  if (!damage.empty()) {
    int amount = dice_.roll(damage).total;
    if (rolled.success) {
      amount = half_on_save ? amount / 2 : 0;
    }
    if (amount > 0) {
      apply_damage(target, amount, parse_damage_type(damage_type), false, source);
    }
  }
  if (!rolled.success && !condition.empty() && target.hp > 0) {
    add_condition(target.conditions, parse_condition(condition));
    log_line(target.name + " is " + condition);
  }
}

void Encounter::trigger_traps_at(Actor& actor) {
  if (!actor.conscious() || actor.hp <= 0) {
    return;
  }
  for (TrapRuntime& trap : traps_) {
    if (trap.disarmed || trap.triggered || !trap_covers(trap, actor.position)) {
      continue;
    }
    trap.triggered = true;
    trap.detected = true;
    log_line(actor.name + " triggers " + trap.def.name);
    apply_save_effect(actor, trap.def.save, trap.def.save_dc, trap.def.damage, trap.def.damage_type,
                      trap.def.half_on_save, trap.def.condition_on_fail, trap.def.id);
  }
}

void Encounter::detect_traps_passive() {
  for (TrapRuntime& trap : traps_) {
    if (trap.detected || trap.disarmed || trap.triggered) {
      continue;
    }
    for (const Actor& actor : actors_) {
      if (actor.side != Side::Party || !actor.conscious()) {
        continue;
      }
      bool near = false;
      for (const auto& cell : trap.def.cells) {
        const GridPos trap_cell{cell.first, cell.second};
        const int distance = chebyshev_feet(actor.position, trap_cell);
        if (distance <= 10 ||
            (distance <= 20 && can_see_point(actor, cell_center_feet(trap_cell)))) {
          near = true;
          break;
        }
      }
      if (near && actor.passive_perception >= trap.def.detect_dc) {
        trap.detected = true;
        log_line(actor.name + " notices " + trap.def.name + " (passive Perception " +
                 std::to_string(actor.passive_perception) + ")");
        break;
      }
    }
  }
}

IntentResult Encounter::resolve_search(Actor& actor, const Intent& intent) {
  (void)intent;
  if (!actor.conscious()) {
    return reject("actor cannot search");
  }
  if (mode_ == PlayMode::Combat) {
    if (!actor.action_available) {
      return reject("action already used");
    }
    actor.action_available = false;
  }
  bool found = false;
  for (TrapRuntime& trap : traps_) {
    if (trap.detected || trap.disarmed || trap.triggered) {
      continue;
    }
    bool near = false;
    for (const auto& cell : trap.def.cells) {
      if (chebyshev_feet(actor.position, GridPos{cell.first, cell.second}) <= 15) {
        near = true;
        break;
      }
    }
    if (!near) {
      continue;
    }
    CheckRequest request;
    request.scores = actor.abilities;
    request.ability = skill_ability(trap.def.detect_skill);
    request.dc = trap.def.detect_dc;
    request.level = actor.level;
    request.proficient = actor_proficient_in_skill(actor, trap.def.detect_skill);
    request.source_id = actor.id;
    CheckResult rolled = ability_check(dice_, request, bus_);
    rolled.total = rolled.natural + skill_bonus(actor, trap.def.detect_skill);
    rolled.success = rolled.total >= trap.def.detect_dc;
    log_line(actor.name + " searches (" + trap.def.detect_skill + " " +
             std::to_string(rolled.total) + " vs DC " + std::to_string(trap.def.detect_dc) + ")");
    if (rolled.success) {
      trap.detected = true;
      found = true;
      log_line(actor.name + " finds " + trap.def.name);
    }
  }
  if (!found) {
    log_line(actor.name + " finds no new traps");
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_disarm_trap(Actor& actor, const Intent& intent) {
  TrapRuntime* trap = nullptr;
  for (TrapRuntime& entry : traps_) {
    if (entry.def.id == intent.target_id || entry.def.id == intent.action_id) {
      trap = &entry;
      break;
    }
  }
  if (trap == nullptr) {
    for (TrapRuntime& entry : traps_) {
      if (entry.detected && !entry.disarmed && !entry.triggered && trap_covers(entry, actor.position)) {
        trap = &entry;
        break;
      }
      if (entry.detected && !entry.disarmed && !entry.triggered) {
        for (const auto& cell : entry.def.cells) {
          if (chebyshev_feet(actor.position, GridPos{cell.first, cell.second}) <= 5) {
            trap = &entry;
            break;
          }
        }
      }
      if (trap != nullptr) {
        break;
      }
    }
  }
  if (trap == nullptr) {
    return reject("no detected trap within reach");
  }
  if (!trap->detected) {
    return reject("trap has not been found");
  }
  if (trap->disarmed || trap->triggered) {
    return reject("trap is already spent");
  }
  if (mode_ == PlayMode::Combat) {
    if (!actor.action_available) {
      return reject("action already used");
    }
    actor.action_available = false;
  }
  CheckRequest request;
  request.scores = actor.abilities;
  request.ability = skill_ability(trap->def.disarm_skill);
  request.dc = trap->def.disarm_dc;
  request.level = actor.level;
  request.proficient = actor_proficient_in_skill(actor, trap->def.disarm_skill);
  request.source_id = actor.id;
  CheckResult rolled = ability_check(dice_, request, bus_);
  rolled.total = rolled.natural + skill_bonus(actor, trap->def.disarm_skill);
  rolled.success = rolled.total >= trap->def.disarm_dc;
  log_line(actor.name + " tries to disarm " + trap->def.name + " (" + trap->def.disarm_skill + " " +
           std::to_string(rolled.total) + " vs DC " + std::to_string(trap->def.disarm_dc) + ")");
  if (rolled.success) {
    trap->disarmed = true;
    log_line(trap->def.name + " is disarmed");
  } else if (rolled.natural == 1 && rules_.trap_crit_fail_springs) {
    log_line(trap->def.name + " springs while being disarmed");
    trap->triggered = true;
    apply_save_effect(actor, trap->def.save, trap->def.save_dc, trap->def.damage,
                      trap->def.damage_type, trap->def.half_on_save, trap->def.condition_on_fail,
                      trap->def.id);
  }
  IntentResult result;
  result.ok = true;
  return result;
}

bool Encounter::take_legendary_option(Actor& actor, const LegendaryOption& option) {
  if (actor.legendary_remaining < option.cost || !actor.conscious() || actor.hp <= 0) {
    return false;
  }
  if (has_condition(actor.conditions, Condition::Incapacitated) ||
      has_condition(actor.conditions, Condition::Unconscious)) {
    return false;
  }
  Actor* target = nearest_hostile(actor);
  if (option.kind == "attack") {
    if (target == nullptr) {
      return false;
    }
    const WeaponAttack* attack = find_attack(actor, option.attack);
    if (attack == nullptr && !actor.attacks.empty()) {
      attack = &actor.attacks.front();
    }
    if (attack == nullptr) {
      return false;
    }
    const int dist = grid_distance_feet(actor.position, target->position);
    const int reach = attack->reach_feet > 0 ? attack->reach_feet : 5;
    if (dist > reach && attack->kind != "ranged" && attack->kind != "melee_or_ranged") {
      return false;
    }
    actor.legendary_remaining -= option.cost;
    log_line(actor.name + " uses legendary action: " + option.name);
    resolve_weapon_hit(actor, *target, *attack, false);
    return true;
  }
  if (option.kind == "move") {
    if (target == nullptr) {
      return false;
    }
    actor.legendary_remaining -= option.cost;
    log_line(actor.name + " uses legendary action: " + option.name);
    const int feet = option.feet > 0 ? option.feet : std::max(5, actor.speed / 2);
    auto cells = reachable(actor.id);
    GridPos best = actor.position;
    int best_dist = grid_distance_feet(actor.position, target->position);
    const int saved_move = actor.movement_remaining;
    actor.movement_remaining = feet;
    cells = reachable(actor.id);
    actor.movement_remaining = saved_move;
    for (const auto& cell : cells) {
      const int dist = grid_distance_feet(cell.first, target->position);
      if (dist < best_dist) {
        best = cell.first;
        best_dist = dist;
      }
    }
    actor.position = best;
    sync_world_from_grid(actor);
    trigger_traps_at(actor);
    return true;
  }
  if (option.kind == "save") {
    if (target == nullptr) {
      return false;
    }
    if (grid_distance_feet(actor.position, target->position) > option.range_feet) {
      return false;
    }
    actor.legendary_remaining -= option.cost;
    log_line(actor.name + " uses legendary action: " + option.name);
    apply_save_effect(*target, option.save, option.dc, option.damage, option.damage_type,
                      option.half_on_save, option.condition, actor.id);
    return true;
  }
  return false;
}

bool Encounter::apply_legendary_resistance(Actor& actor, CheckResult& save) {
  if (save.success || actor.legendary_resistance_remaining <= 0) {
    return false;
  }
  actor.legendary_resistance_remaining -= 1;
  save.success = true;
  log_line(actor.name + " uses Legendary Resistance (" +
           std::to_string(actor.legendary_resistance_remaining) + " remaining)");
  return true;
}

int Encounter::initiative_of(const std::string& actor_id) const {
  auto found = initiative_totals_.find(actor_id);
  return found == initiative_totals_.end() ? 0 : found->second;
}

bool Encounter::player_legendary_pending(const Actor* ended) const {
  for (const Actor& actor : actors_) {
    if (actor.legendary_max <= 0 || actor.legendary_remaining <= 0) {
      continue;
    }
    if (ended != nullptr && actor.id == ended->id) {
      continue;
    }
    if (!actor.conscious() || actor.hp <= 0) {
      continue;
    }
    if (actor.control.is_player()) {
      return true;
    }
  }
  return false;
}

void Encounter::close_legendary_window_and_advance() {
  legendary_window_open_ = false;
  legendary_window_ended_id_.clear();
  if (finished_ || turn_order_.empty()) {
    return;
  }
  turn_index_ += 1;
  if (turn_index_ >= static_cast<int>(turn_order_.size())) {
    turn_index_ = 0;
    round_ += 1;
    lair_used_this_round_ = false;
    tick_linger_zones();
    tick_surfaces();
    for (const std::string& id : pending_round_joins_) {
      if (Actor* joining = find_actor(id)) {
        insert_initiative(*joining);
        joining->joins_on_round = 0;
      }
    }
    pending_round_joins_.clear();
  }
  begin_turn();
}

IntentResult Encounter::resolve_legendary_action(Actor& actor, const Intent& intent) {
  if (!legendary_window_open_) {
    return reject("legendary actions can only be used at the end of another creature's turn");
  }
  if (!legendary_window_ended_id_.empty() && actor.id == legendary_window_ended_id_) {
    return reject("a creature cannot take a legendary action at the end of its own turn");
  }
  const LegendaryOption* chosen = nullptr;
  for (const LegendaryOption& option : actor.legendary_options) {
    if (option.name == intent.action_id) {
      chosen = &option;
      break;
    }
  }
  if (chosen == nullptr) {
    return reject("unknown legendary action");
  }
  if (!take_legendary_option(actor, *chosen)) {
    return reject("legendary action cannot be used");
  }
  check_finished();
  if (!finished_ && !player_legendary_pending(find_actor(legendary_window_ended_id_))) {
    close_legendary_window_and_advance();
  }
  IntentResult result;
  result.ok = true;
  return result;
}

void Encounter::maybe_legendary_actions(const Actor* ended) {
  if (mode_ != PlayMode::Combat || finished_) {
    return;
  }
  for (Actor& actor : actors_) {
    if (actor.legendary_max <= 0 || actor.legendary_remaining <= 0) {
      continue;
    }
    if (ended != nullptr && actor.id == ended->id) {
      continue;
    }
    if (!actor.conscious() || actor.hp <= 0) {
      continue;
    }
    if (actor.control.is_player()) {
      continue;
    }
    const LegendaryOption* pick = nullptr;
    Actor* target = nearest_hostile(actor);
    for (const LegendaryOption& option : actor.legendary_options) {
      if (option.cost > actor.legendary_remaining) {
        continue;
      }
      if (option.kind == "attack" && target != nullptr) {
        const WeaponAttack* attack = find_attack(actor, option.attack);
        if (attack == nullptr && !actor.attacks.empty()) {
          attack = &actor.attacks.front();
        }
        if (attack != nullptr) {
          const int dist = grid_distance_feet(actor.position, target->position);
          const int reach = attack->reach_feet > 0 ? attack->reach_feet : 5;
          if (dist <= reach || attack->kind == "ranged" || attack->kind == "melee_or_ranged") {
            pick = &option;
            break;
          }
        }
      }
    }
    if (pick == nullptr) {
      for (const LegendaryOption& option : actor.legendary_options) {
        if (option.cost <= actor.legendary_remaining && option.kind == "save" && target != nullptr &&
            grid_distance_feet(actor.position, target->position) <= option.range_feet) {
          pick = &option;
          break;
        }
      }
    }
    if (pick == nullptr) {
      for (const LegendaryOption& option : actor.legendary_options) {
        if (option.cost <= actor.legendary_remaining && option.kind == "move") {
          pick = &option;
          break;
        }
      }
    }
    if (pick != nullptr) {
      take_legendary_option(actor, *pick);
    }
  }
}

void Encounter::fire_lair_action() {
  if (lair_.creature.empty() || lair_.actions.empty() || mode_ != PlayMode::Combat || finished_ ||
      lair_used_this_round_) {
    return;
  }
  Actor* boss = find_actor(lair_.creature);
  if (boss == nullptr || boss->hp <= 0 || !boss->alive()) {
    return;
  }
  const LairAction* chosen = nullptr;
  for (const LairAction& action : lair_.actions) {
    if (action.id != last_lair_action_) {
      chosen = &action;
      break;
    }
  }
  if (chosen == nullptr) {
    chosen = &lair_.actions.front();
  }
  last_lair_action_ = chosen->id;
  lair_used_this_round_ = true;
  log_line("Lair action: " + chosen->name + " (initiative count 20)");
  for (Actor& actor : actors_) {
    if (actor.side != Side::Party || !actor.conscious() || actor.hp <= 0) {
      continue;
    }
    apply_save_effect(actor, chosen->save, chosen->dc, chosen->damage, chosen->damage_type,
                      chosen->half_on_save, chosen->condition, lair_.creature);
  }
}

void Encounter::maybe_lair_at_round_start() {
  if (lair_used_this_round_ || turn_order_.empty()) {
    return;
  }
  for (const std::string& id : turn_order_) {
    if (initiative_of(id) >= 20) {
      return;
    }
  }
  fire_lair_action();
}

void Encounter::maybe_lair_action(const Actor* ended) {
  if (lair_.creature.empty() || lair_.actions.empty() || mode_ != PlayMode::Combat || finished_ ||
      lair_used_this_round_) {
    return;
  }
  const int ended_init = ended == nullptr ? 0 : initiative_of(ended->id);
  int next_init = -1;
  if (!turn_order_.empty()) {
    const int next_index = turn_index_ + 1;
    if (next_index < static_cast<int>(turn_order_.size())) {
      next_init = initiative_of(turn_order_[static_cast<std::size_t>(next_index)]);
    }
  }
  // Initiative count 20, losing ties: fire after the last creature with 20+.
  if (ended_init >= 20 && next_init < 20) {
    fire_lair_action();
  }
}

}  // namespace hexcore

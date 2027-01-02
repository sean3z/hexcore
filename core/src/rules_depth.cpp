// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"

#include "hexcore/class_features.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/error.hpp"

#include <algorithm>
#include <cctype>
#include <string>

namespace hexcore {
namespace {

std::string lower_copy(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

}  // namespace

Cover Encounter::cover_against(const std::string& attacker_id,
                               const std::string& target_id) const {
  const Actor* attacker = find_actor(attacker_id);
  const Actor* target = find_actor(target_id);
  if (attacker == nullptr || target == nullptr) {
    return Cover::None;
  }
  return cover_from_obstacles(map_, attacker->position, target->position);
}

int Encounter::effective_armor_class(const Actor& attacker, const Actor& target,
                                     bool ignore_cover) const {
  int ac = target.armor_class + target.shield_bonus + magic_item_ac_bonus(target);
  if (target.mage_armor_base > 0) {
    ac = std::max(ac, target.mage_armor_base + target.abilities.modifier(Ability::Dexterity) + target.shield_bonus);
  }
  if (target.slowed) {
    ac -= 2;
  }
  if (!ignore_cover) {
    ac += cover_ac_bonus(cover_from_obstacles(map_, attacker.position, target.position));
  }
  return ac;
}

bool Encounter::should_prompt(const Actor& reactor) const {
  return prompt_reactions_ && reactor.side == Side::Party && reactor.conscious();
}

bool Encounter::knows_spell(const Actor& actor, const std::string& spell_id) const {
  for (const std::string& id : actor.spellcasting.spells) {
    if (id == spell_id) {
      return true;
    }
  }
  return false;
}

int Encounter::choose_slot_level(const Actor& actor, const Spell& spell, int requested) const {
  if (spell.level <= 0) {
    return 0;
  }
  int slot = requested > 0 ? requested : spell.level;
  if (slot < spell.level) {
    slot = spell.level;
  }
  if (requested <= 0) {
    for (int level = spell.level; level < static_cast<int>(actor.slots_remaining.size());
         ++level) {
      if (actor.slots_remaining[static_cast<std::size_t>(level)] > 0) {
        return level;
      }
    }
  }
  return slot;
}

std::string Encounter::current_spell_damage(const Actor& caster, const Spell& spell,
                                            int slot_level) const {
  return scaled_spell_damage(spell, caster.level, slot_level);
}

void Encounter::apply_class_resources(Actor& actor) {
  if (actor.slots_remaining.empty() && actor.spellcasting.present) {
    auto found = classes_.find(lower_copy(actor.content_id));
    (void)found;
  }
}

void Encounter::end_concentration(Actor& actor, const std::string& reason) {
  if (actor.concentrating_spell.empty()) {
    return;
  }
  const std::string spell_id = actor.concentrating_spell;
  actor.concentrating_spell.clear();
  if (spell_id == "srd51.bless") {
    for (const std::string& target_id : actor.bless_targets) {
      Actor* target = find_actor(target_id);
      if (target != nullptr && target->blessed_by == actor.id) {
        target->blessed_by.clear();
      }
    }
    actor.bless_targets.clear();
  }
  log_line(actor.name + " loses concentration on " + spell_id +
           (reason.empty() ? "" : " (" + reason + ")"));
  expire_lingers_for(actor.id, spell_id, reason.empty() ? "concentration" : reason);
}

void Encounter::check_concentration_after_damage(Actor& target, int applied) {
  if (applied <= 0 || target.concentrating_spell.empty()) {
    return;
  }
  if (!target.conscious() || has_condition(target.conditions, Condition::Incapacitated) ||
      has_condition(target.conditions, Condition::Unconscious) ||
      has_condition(target.conditions, Condition::Dead)) {
    end_concentration(target, "incapacitated");
    return;
  }
  const int dc = std::max(10, applied / 2);
  CheckRequest request;
  request.scores = target.abilities;
  request.ability = Ability::Constitution;
  request.dc = dc;
  request.level = target.level;
  request.proficient = target.proficient_in_save(Ability::Constitution);
  request.source_id = target.id;
  dice_.begin_roll_group(target.id);
  dice_.set_roll_label("Save");
  CheckResult save = saving_throw(dice_, request, bus_);
  if (!target.blessed_by.empty()) {
    dice_.set_roll_label("Bless");
    save.total += dice_.roll("1d4").total;
    save.success = save.total >= save.dc;
  }
  apply_save_auras(target, save);
  target.last_save_failed = !save.success;
  target.last_save_natural = save.natural;
  target.last_save_total = save.total;
  target.last_save_dc = save.dc;
  apply_legendary_resistance(target, save);
  log_line(target.name + " CON save to keep concentration: " + std::to_string(save.total) +
           " vs DC " + std::to_string(dc) + (save.success ? " SUCCESS" : " FAIL"));
  dice_.tag_group(save.success ? "Save succeeded (DC " + std::to_string(dc) + ")"
                               : "Save failed (DC " + std::to_string(dc) + ")");
  dice_.end_roll_group();
  if (!save.success) {
    end_concentration(target, "failed save");
  }
}

void Encounter::apply_on_hit_rider(Actor& attacker, Actor& target, const WeaponAttack& attack) {
  if (target.alive() && target.marked_by == attacker.id) {
    dice_.set_roll_label("Hunter's Mark");
    apply_damage(target, dice_.roll("1d6").total, DamageType::Force, false, attacker.id);
  }
  if (target.alive() && attacker.divine_favor) {
    dice_.set_roll_label("Divine Favor");
    apply_damage(target, dice_.roll("1d4").total, DamageType::Radiant, false, attacker.id);
  }
  if (attack.on_hit_save.empty() || !target.conscious()) {
    return;
  }
  const Ability ability = parse_ability(attack.on_hit_save);
  dice_.set_roll_label("Save");
  CheckRequest request;
  request.scores = target.abilities;
  request.ability = ability;
  request.dc = attack.on_hit_dc > 0 ? attack.on_hit_dc : 10;
  request.level = target.level;
  request.proficient = target.proficient_in_save(ability);
  request.source_id = target.id;
  CheckResult save = saving_throw(dice_, request, bus_);
  apply_save_auras(target, save);
  target.last_save_failed = !save.success;
  target.last_save_natural = save.natural;
  target.last_save_total = save.total;
  target.last_save_dc = save.dc;
  apply_legendary_resistance(target, save);
  log_line(target.name + " " + ability_abbrev(ability) + " save vs " + attack.name + ": " +
           std::to_string(save.total) + " vs DC " + std::to_string(save.dc) +
           (save.success ? " SUCCESS" : " FAIL"));
  if (!save.success && !attack.on_hit_condition.empty()) {
    const Condition condition = parse_condition(attack.on_hit_condition);
    if (!has_condition(target.condition_immunities, condition)) {
      add_condition(target.conditions, condition);
      log_line(target.name + " is " + condition_name(condition));
    }
  }
  (void)attacker;
}

bool Encounter::flanking_advantage(const Actor& attacker, const Actor& target) const {
  if (!rules_.flanking) {
    return false;
  }
  if (grid_distance_feet(attacker.position, target.position) > 5) {
    return false;
  }
  const int ax = attacker.position.x - target.position.x;
  const int ay = attacker.position.y - target.position.y;
  for (const Actor& ally : actors_) {
    if (ally.id == attacker.id || hostile(attacker, ally) || !ally.conscious()) {
      continue;
    }
    if (grid_distance_feet(ally.position, target.position) > 5) {
      continue;
    }
    const int bx = ally.position.x - target.position.x;
    const int by = ally.position.y - target.position.y;
    if (ax * bx + ay * by < 0) {
      return true;
    }
  }
  return false;
}

void Encounter::determine_surprise() {
  bool any_hidden = false;
  for (const Actor& actor : actors_) {
    if (actor.hidden && actor.conscious()) {
      any_hidden = true;
      break;
    }
  }
  if (!any_hidden) {
    return;
  }
  log_line("Checking surprise");
  for (Actor& actor : actors_) {
    if (!actor.conscious() || !actor.in_combat) {
      continue;
    }
    bool saw_threat = false;
    bool facing_hidden = false;
    for (Actor& other : actors_) {
      if (!hostile(actor, other) || !other.conscious() || !other.in_combat) {
        continue;
      }
      if (other.hidden) {
        facing_hidden = true;
        const NoticeResult notice = notice_check(actor, other);
        if (notice.noticed) {
          saw_threat = true;
          other.hidden = false;
        }
      } else if (can_see(actor, other) || can_see(other, actor)) {
        saw_threat = true;
      }
    }
    if (facing_hidden && !saw_threat) {
      actor.surprised = true;
      log_line(actor.name + " is surprised");
    }
  }
}

bool Encounter::offer_or_take_opportunity(Actor& reactor, Actor& mover, GridPos from,
                                          GridPos to) {
  if (reactor.surprised || !reactor.reaction_available || !reactor.conscious()) {
    return false;
  }
  const WeaponAttack* melee = nullptr;
  for (const WeaponAttack& attack : reactor.attacks) {
    if (attack.kind == "melee" || attack.kind == "melee_or_ranged") {
      melee = &attack;
      break;
    }
  }
  if (melee == nullptr) {
    return false;
  }
  if (should_prompt(reactor)) {
    pending_.active = true;
    pending_.reactor_id = reactor.id;
    pending_.kind = "opportunity_attack";
    pending_.trigger_id = mover.id;
    pending_.attack_name = melee->name;
    pending_.from = from;
    pending_.to = to;
    log_line(reactor.name + " can make an opportunity attack against " + mover.name);
    return true;
  }
  reactor.reaction_available = false;
  log_line(reactor.name + " makes an opportunity attack against " + mover.name);
  resolve_weapon_hit(reactor, mover, *melee, true);
  return false;
}

bool Encounter::offer_or_take_shield(Actor& target, Actor& attacker, int attack_total,
                                     int natural, bool opportunity,
                                     const WeaponAttack& attack) {
  if (!knows_spell(target, "srd51.shield") || !target.reaction_available || target.surprised ||
      !target.conscious()) {
    return false;
  }
  bool has_slot = false;
  for (std::size_t lvl = 1; lvl < target.slots_remaining.size(); ++lvl) {
    if (target.slots_remaining[lvl] > 0) {
      has_slot = true;
      break;
    }
  }
  if (!has_slot) {
    return false;
  }
  const int ac = effective_armor_class(attacker, target, false);
  const bool would_hit = natural != 1 && (natural >= 20 || attack_total >= ac);
  if (!would_hit) {
    return false;
  }
  if (should_prompt(target)) {
    pending_.active = true;
    pending_.reactor_id = target.id;
    pending_.kind = "shield";
    pending_.trigger_id = attacker.id;
    pending_.attack_name = attack.name;
    paused_hit_.active = true;
    paused_hit_.attacker_id = attacker.id;
    paused_hit_.target_id = target.id;
    paused_hit_.attack = attack;
    paused_hit_.opportunity = opportunity;
    paused_hit_.attack_total = attack_total;
    paused_hit_.natural = natural;
    paused_hit_.crit = natural >= (attacker.has_feature("improved_critical") ? 19 : 20);
    log_line(target.name + " can cast Shield");
    return true;
  }
  return false;
}

void Encounter::finish_pending_hit(bool shielded) {
  if (!paused_hit_.active) {
    return;
  }
  Actor* attacker = find_actor(paused_hit_.attacker_id);
  Actor* target = find_actor(paused_hit_.target_id);
  paused_hit_.active = false;
  if (attacker == nullptr || target == nullptr) {
    return;
  }
  if (shielded) {
    target->shield_bonus = 5;
    target->reaction_available = false;
    for (std::size_t lvl = 1; lvl < target->slots_remaining.size(); ++lvl) {
      if (target->slots_remaining[lvl] > 0) {
        target->slots_remaining[lvl] -= 1;
        break;
      }
    }
    log_line(target->name + " casts Shield (+5 AC until the start of their next turn)");
  }
  const int ac = effective_armor_class(*attacker, *target, false);
  const bool fumble = paused_hit_.natural == 1;
  const bool hit =
      !fumble && (paused_hit_.crit || paused_hit_.attack_total >= ac);
  log_line(attacker->name +
           (paused_hit_.opportunity ? " opportunity-attacks " : " attacks ") + target->name +
           " with " + paused_hit_.attack.name + ": " + std::to_string(paused_hit_.attack_total) +
           " vs AC " + std::to_string(ac) + (hit ? " HIT" : " MISS"));
  if (!hit) {
    return;
  }
  dice_.begin_roll_group(attacker->id);
  const int damage = roll_weapon_damage(*attacker, paused_hit_.attack, paused_hit_.crit);
  apply_damage(*target, damage, paused_hit_.attack.damage_type, paused_hit_.crit, attacker->id);
  dice_.tag_group(paused_hit_.crit ? "Critical!" : "Hit vs AC " + std::to_string(ac));
  apply_on_hit_rider(*attacker, *target, paused_hit_.attack);
  dice_.end_roll_group();
}

void Encounter::continue_paused_move() {
  if (!paused_move_.active) {
    return;
  }
  Actor* actor = find_actor(paused_move_.mover_id);
  if (actor == nullptr) {
    paused_move_.active = false;
    return;
  }
  GridPos cursor = actor->position;
  for (std::size_t i = paused_move_.next_index; i < paused_move_.steps.size(); ++i) {
    const GridPos step = paused_move_.steps[i];
    if (!actor->disengaged && actor->conscious() && !paused_move_.step_reactions_resolved) {
      for (Actor& reactor : actors_) {
        if (!hostile(*actor, reactor) || !reactor.conscious() || !reactor.reaction_available) {
          continue;
        }
        const WeaponAttack* melee = nullptr;
        for (const WeaponAttack& attack : reactor.attacks) {
          if (attack.kind == "melee" || attack.kind == "melee_or_ranged") {
            melee = &attack;
            break;
          }
        }
        if (melee == nullptr) {
          continue;
        }
        const int reach = melee->reach_feet > 0 ? melee->reach_feet : 5;
        const bool was_in = grid_distance_feet(reactor.position, cursor) <= reach;
        const bool stays_in = grid_distance_feet(reactor.position, step) <= reach;
        if (was_in && !stays_in && can_see(reactor, *actor)) {
          paused_move_.next_index = i;
          if (offer_or_take_opportunity(reactor, *actor, cursor, step)) {
            return;
          }
          if (!actor->conscious()) {
            break;
          }
        }
      }
    }
    paused_move_.step_reactions_resolved = false;
    if (!actor->conscious()) {
      break;
    }
    cursor = step;
    actor->position = step;
    paused_move_.next_index = i + 1;
  }
  actor->movement_remaining -= paused_move_.cost_feet;
  if (actor->movement_remaining < 0) {
    actor->movement_remaining = 0;
  }
  log_line(actor->name + " moves to (" + std::to_string(actor->position.x) + "," +
           std::to_string(actor->position.y) + ") for " + std::to_string(paused_move_.cost_feet) +
           " ft");
  sync_world_from_grid(*actor);
  trigger_traps_at(*actor);
  apply_surface_effect_to(*actor);
  paused_move_.active = false;
  check_finished();
}

IntentResult Encounter::resolve_reaction(const Intent& intent, bool accept) {
  if (!pending_.active) {
    return reject("no reaction is pending");
  }
  if (intent.actor_id != pending_.reactor_id) {
    return reject("that actor is not the pending reactor");
  }
  Actor* reactor = find_actor(pending_.reactor_id);
  if (reactor == nullptr) {
    pending_ = PendingReaction{};
    return reject("unknown reactor");
  }
  const PendingReaction current = pending_;
  pending_ = PendingReaction{};
  if (current.kind == "opportunity_attack") {
    if (accept) {
      Actor* mover = find_actor(current.trigger_id);
      const WeaponAttack* melee = find_attack(*reactor, current.attack_name);
      if (mover != nullptr && melee != nullptr) {
        reactor->reaction_available = false;
        log_line(reactor->name + " makes an opportunity attack against " + mover->name);
        resolve_weapon_hit(*reactor, *mover, *melee, true);
      }
    } else {
      log_line(reactor->name + " declines the opportunity attack");
    }
    paused_move_.step_reactions_resolved = true;
    continue_paused_move();
  } else if (current.kind == "shield") {
    finish_pending_hit(accept);
    if (paused_move_.active) {
      continue_paused_move();
    }
  } else if (current.kind == "protection") {
    Actor* attacker = find_actor(paused_hit_.attacker_id);
    Actor* target = find_actor(paused_hit_.target_id);
    const WeaponAttack attack = paused_hit_.attack;
    const bool opportunity = paused_hit_.opportunity;
    paused_hit_.active = false;
    if (accept) {
      reactor->reaction_available = false;
      protection_pending_accept_ = true;
      log_line(reactor->name + " uses Protection");
    }
    if (attacker != nullptr && target != nullptr) {
      resolve_weapon_hit(*attacker, *target, attack, opportunity);
    }
  } else if (current.kind == "counterspell") {
    if (accept && reactor->reaction_available) {
      reactor->reaction_available = false;
      if (!reactor->slots_remaining.empty() && reactor->slots_remaining.size() > 3 &&
          reactor->slots_remaining[3] > 0) {
        reactor->slots_remaining[3] -= 1;
      }
      log_line(reactor->name + " counterspells");
      paused_cast_cancelled_ = true;
    }
    finish_paused_cast();
  } else if (current.kind == "hellish_rebuke") {
    if (accept && reactor->reaction_available) {
      reactor->reaction_available = false;
      Actor* source = find_actor(current.trigger_id);
      if (source != nullptr) {
        const int damage = dice_.roll("2d10").total;
        apply_damage(*source, damage, DamageType::Fire, false, reactor->id);
        log_line(reactor->name + " casts Hellish Rebuke");
      }
    }
  }
  IntentResult result;
  result.ok = true;
  result.needs_reaction = pending_.active;
  return result;
}

IntentResult Encounter::resolve_action_surge(Actor& actor) {
  if (!actor.has_feature("action_surge") || !actor.action_surge_available) {
    return reject("Action Surge is not available");
  }
  actor.action_surge_available = false;
  actor.action_available = true;
  actor.attacks_remaining = attacks_per_action(actor);
  log_line(actor.name + " uses Action Surge");
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_channel_divinity(Actor& actor) {
  if (!actor.has_feature("channel_divinity") || actor.channel_divinity_remaining <= 0) {
    return reject("Channel Divinity is not available");
  }
  if (!actor.action_available) {
    return reject("no action remaining");
  }
  actor.action_available = false;
  actor.channel_divinity_remaining -= 1;
  log_line(actor.name + " uses Channel Divinity: Turn Undead");
  const int dc = actor.spellcasting.save_dc > 0
                     ? actor.spellcasting.save_dc
                     : 8 + actor.proficiency() + actor.abilities.modifier(Ability::Wisdom);
  for (Actor& other : actors_) {
    if (!hostile(actor, other) || !other.conscious()) {
      continue;
    }
    if (lower_copy(other.creature_type) != "undead") {
      continue;
    }
    if (grid_distance_feet(actor.position, other.position) > 30) {
      continue;
    }
    if (!can_see(other, actor) && !can_see(actor, other)) {
      continue;
    }
    CheckRequest request;
    request.scores = other.abilities;
    request.ability = Ability::Wisdom;
    request.dc = dc;
    request.level = other.level;
    request.proficient = other.proficient_in_save(Ability::Wisdom);
    request.source_id = other.id;
    CheckResult save = saving_throw(dice_, request, bus_);
    apply_save_auras(other, save);
    other.last_save_failed = !save.success;
    other.last_save_natural = save.natural;
    other.last_save_total = save.total;
    other.last_save_dc = save.dc;
    apply_legendary_resistance(other, save);
    log_line(other.name + " WIS save vs Turn Undead: " + std::to_string(save.total) +
             " vs DC " + std::to_string(dc) + (save.success ? " SUCCESS" : " FAIL"));
    if (!save.success) {
      double cr = 0.0;
      try {
        cr = std::stod(other.challenge);
      } catch (...) {
        cr = 0.0;
      }
      const double destroy_cr = actor.level >= 17 ? 4.0
                                : actor.level >= 14 ? 3.0
                                : actor.level >= 11 ? 2.0
                                : actor.level >= 8  ? 1.0
                                : actor.level >= 5  ? 0.5
                                                    : -1.0;
      if (actor.has_feature("destroy_undead") && destroy_cr >= 0.0 && cr <= destroy_cr) {
        other.hp = 0;
        add_condition(other.conditions, Condition::Dead);
        log_line(other.name + " is destroyed by Destroy Undead");
        continue;
      }
      other.turned = true;
      if (!aura_blocks_condition(other, Condition::Frightened)) {
        add_condition(other.conditions, Condition::Frightened);
        other.fear_source_id = actor.id;
      }
      log_line(other.name + " is turned");
    }
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_arcane_recovery(Actor& actor, const Intent& intent) {
  if (!actor.has_feature("arcane_recovery") || !actor.arcane_recovery_available) {
    return reject("Arcane Recovery is not available");
  }
  const int budget = (actor.level + 1) / 2;
  int slot = intent.slot_level > 0 ? intent.slot_level : 1;
  if (slot >= 6) {
    return reject("Arcane Recovery cannot restore a slot of 6th level or higher");
  }
  if (slot > budget) {
    return reject("Arcane Recovery slot level exceeds the recovered-slot budget");
  }
  if (static_cast<int>(actor.slots_remaining.size()) <= slot ||
      static_cast<int>(actor.slots_max.size()) <= slot) {
    return reject("no such spell slot");
  }
  if (actor.slots_remaining[static_cast<std::size_t>(slot)] >=
      actor.slots_max[static_cast<std::size_t>(slot)]) {
    return reject("that slot is already full");
  }
  actor.slots_remaining[static_cast<std::size_t>(slot)] += 1;
  actor.arcane_recovery_available = false;
  log_line(actor.name + " uses Arcane Recovery to restore a level " + std::to_string(slot) +
           " slot");
  IntentResult result;
  result.ok = true;
  return result;
}

void Encounter::recharge_short_rest(Actor& actor) {
  if (actor.has_feature("second_wind")) {
    actor.second_wind_available = true;
  }
  if (actor.has_trait("breath_weapon") || actor.has_trait("Breath Weapon")) {
    actor.breath_weapon_available = true;
  }
  if (actor.has_feature("action_surge")) {
    actor.action_surge_available = true;
  }
  if (actor.has_feature("channel_divinity")) {
    std::string klass = actor.class_name;
    for (char& ch : klass) {
      ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    const bool cleric = klass.find("cleric") != std::string::npos;
    actor.channel_divinity_remaining =
        cleric && actor.level >= 18 ? 3 : (cleric && actor.level >= 6 ? 2 : 1);
  }
  if (actor.has_feature("ki")) {
    actor.ki_remaining = actor.level;
  }
  if (actor.has_feature("dark_ones_own_luck")) {
    actor.dark_ones_luck_available = true;
  }
  if (actor.has_feature("pact_magic") || actor.has_feature("font_of_inspiration")) {
    actor.slots_remaining = actor.slots_max;
  }
  if (actor.has_feature("song_of_rest") && actor.hp > 0 && actor.hp < actor.max_hp) {
    actor.hp = std::min(actor.max_hp, actor.hp + 1);
  }
}

void Encounter::recharge_long_rest(Actor& actor) {
  recharge_short_rest(actor);
  actor.hp = actor.max_hp;
  const int max_dice = std::max(1, actor.level);
  const int regain = std::max(1, max_dice / 2);
  actor.hit_dice_remaining = std::min(max_dice, actor.hit_dice_remaining + regain);
  actor.slots_remaining = actor.slots_max;
  actor.raging = false;
  clear_rage_resistance(actor);
  seed_class_resources(actor);
  if (actor.has_feature("arcane_recovery")) {
    actor.arcane_recovery_available = true;
  }
  actor.temp_hp = 0;
  if (actor.exhaustion > 0) {
    actor.exhaustion -= 1;
    if (actor.exhaustion == 0) {
      remove_condition(actor.conditions, Condition::Exhaustion);
    }
  }
  actor.surprised = false;
  actor.turned = false;
  actor.shield_bonus = 0;
  actor.legendary_resistance_remaining = actor.legendary_resistance_max;
  remove_condition(actor.conditions, Condition::Unconscious);
  remove_condition(actor.conditions, Condition::Prone);
  refresh_death_state(actor);
}

IntentResult Encounter::resolve_spend_hit_die(Actor& actor, const Intent& intent) {
  if (mode_ != PlayMode::Exploration) {
    return reject("hit dice can be spent during a rest in exploration");
  }
  const int dice = std::max(1, intent.hit_dice);
  if (actor.hit_dice_remaining < dice) {
    return reject("not enough hit dice remaining");
  }
  for (int i = 0; i < dice; ++i) {
    DiceExpr expr;
    expr.count = 1;
    expr.sides = actor.hit_die_sides;
    expr.modifier = actor.abilities.modifier(Ability::Constitution);
    const int healing = std::max(0, dice_.roll(expr).total);
    actor.hit_dice_remaining -= 1;
    apply_healing(actor, healing, actor.id);
  }
  log_line(actor.name + " spends " + std::to_string(dice) + " hit dice");
  IntentResult result;
  result.ok = true;
  return result;
}


}  // namespace hexcore

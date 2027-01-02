// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"
#include "hexcore/class_features.hpp"

#include "hexcore/condition.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/vision.hpp"

#include <algorithm>

namespace hexcore {
namespace {

bool carried(const Actor& actor, const std::string& item_id) {
  for (const ItemStack& stack : actor.inventory.items) {
    if (stack.item_id == item_id && stack.quantity > 0) {
      return true;
    }
  }
  return actor.inventory.equipped.main_hand == item_id || actor.inventory.equipped.off_hand == item_id ||
         actor.inventory.equipped.armor == item_id;
}

std::string spell_key(const Spell& spell) {
  const auto dot = spell.id.rfind('.');
  return dot == std::string::npos ? spell.id : spell.id.substr(dot + 1);
}

}  // namespace

bool Encounter::item_attuned_and_carried(const Actor& actor, const std::string& item_id) const {
  if (!carried(actor, item_id)) {
    return false;
  }
  return std::find(actor.attuned.begin(), actor.attuned.end(), item_id) != actor.attuned.end();
}

int Encounter::magic_item_ac_bonus(const Actor& actor) const {
  int bonus = 0;
  if (item_attuned_and_carried(actor, "ring_of_protection")) {
    bonus += 1;
  }
  if (item_attuned_and_carried(actor, "cloak_of_protection")) {
    bonus += 1;
  }
  return bonus + actor.faith_bonus;
}

void Encounter::apply_failed_save_effect(Actor& caster, Actor& target, const Spell& spell) {
  const std::string key = spell_key(spell);
  auto mark_repeat = [&](Condition condition) {
    if (aura_blocks_condition(target, condition)) {
      return;
    }
    add_condition(target.conditions, condition);
    target.repeat_save_spell = spell.id;
    target.repeat_save_source = caster.id;
  };
  if (key == "hold_person") {
    mark_repeat(Condition::Paralyzed);
    add_condition(target.conditions, Condition::Incapacitated);
  } else if (key == "web") {
    mark_repeat(Condition::Restrained);
  } else if (key == "grease") {
    add_condition(target.conditions, Condition::Prone);
  } else if (key == "fear") {
    mark_repeat(Condition::Frightened);
    target.fear_source_id = caster.id;
  } else if (key == "hold_monster") {
    mark_repeat(Condition::Paralyzed);
    add_condition(target.conditions, Condition::Incapacitated);
  } else if (key == "banishment") {
    mark_repeat(Condition::Incapacitated);
  } else if (key == "command") {
    target.action_available = false;
    log_line(target.name + " is commanded and loses the next action");
  } else if (key == "charm_person") {
    if (!aura_blocks_condition(target, Condition::Charmed)) {
      add_condition(target.conditions, Condition::Charmed);
      target.charmed_by = caster.id;
    }
  } else if (key == "hideous_laughter") {
    mark_repeat(Condition::Prone);
    add_condition(target.conditions, Condition::Incapacitated);
  } else if (key == "hypnotic_pattern") {
    add_condition(target.conditions, Condition::Incapacitated);
    target.movement_remaining = 0;
    target.repeat_save_spell = spell.id;
    target.repeat_save_source = caster.id;
  } else if (key == "slow") {
    target.slowed = true;
    target.repeat_save_spell = spell.id;
    target.repeat_save_source = caster.id;
  } else if (key == "bane") {
    target.baned = true;
  }
  if (!target.repeat_save_spell.empty() || key == "bane" || key == "charm_person" || key == "command") {
    log_line(target.name + " is affected by " + spell.name);
  }
  apply_srd_failed_save(caster, target, spell);
}

void Encounter::apply_srd_failed_save(Actor& caster, Actor& target, const Spell& spell) {
  const std::string key = spell_key(spell);
  auto impose = [&](Condition condition) {
    if (aura_blocks_condition(target, condition) || has_condition(target.condition_immunities, condition)) {
      return;
    }
    add_condition(target.conditions, condition);
    target.repeat_save_spell = spell.id;
    target.repeat_save_source = caster.id;
    log_line(target.name + " is affected by " + spell.name);
  };
  if (key == "animal_friendship" || key == "suggestion" || key == "dominate_beast" || key == "dominate_person" ||
      key == "geas" || key == "planar_binding") {
    if (!aura_blocks_condition(target, Condition::Charmed)) {
      add_condition(target.conditions, Condition::Charmed);
      target.charmed_by = caster.id;
      log_line(target.name + " is charmed by " + spell.name);
    }
  } else if (key == "entangle") {
    impose(Condition::Restrained);
  } else if (key == "blindness_deafness" || key == "color_spray") {
    impose(Condition::Blinded);
  } else if (key == "calm_emotions") {
    remove_condition(target.conditions, Condition::Charmed);
    remove_condition(target.conditions, Condition::Frightened);
    log_line(target.name + " is calmed");
  } else if (key == "enlarge_reduce") {
    log_line(target.name + " changes size");
  } else if (key == "enthrall") {
    log_line(target.name + " is enthralled");
  } else if (key == "gust_of_wind") {
    log_line(target.name + " is pushed by the wind");
  } else if (key == "levitate") {
    target.flying = true;
    log_line(target.name + " levitates");
  } else if (key == "ray_of_enfeeblement") {
    target.slowed = true;
    log_line(target.name + " is enfeebled");
  } else if (key == "zone_of_truth") {
    log_line(target.name + " cannot speak a deliberate lie");
  } else if (key == "bestow_curse") {
    impose(Condition::Poisoned);
  } else if (key == "sleet_storm") {
    impose(Condition::Prone);
  } else if (key == "stinking_cloud") {
    target.action_available = false;
    log_line(target.name + " spends the turn retching");
  } else if (key == "compulsion") {
    log_line(target.name + " is compelled to move");
  } else if (key == "confusion") {
    impose(Condition::Incapacitated);
  } else if (key == "phantasmal_killer") {
    impose(Condition::Frightened);
    target.fear_source_id = caster.id;
  } else if (key == "polymorph") {
    log_line(target.name + " is polymorphed");
  } else if (key == "modify_memory" || key == "scrying") {
    log_line(target.name + " fails the save against " + spell.name);
  } else if (key == "contagion") {
    impose(Condition::Poisoned);
  } else if (key == "black_tentacles") {
    impose(Condition::Restrained);
  } else if (key == "resilient_sphere") {
    impose(Condition::Incapacitated);
    impose(Condition::Restrained);
  }
}

void Encounter::apply_spell_effects(Actor& actor, const Spell& spell, const Intent& intent, int slot_level) {
  const std::string key = spell_key(spell);
  Actor* target = find_actor(intent.target_id.empty() ? actor.id : intent.target_id);
  if (target == nullptr) {
    target = &actor;
  }
  if (key == "aid") {
    const int bonus = 5 + 5 * std::max(0, slot_level - 2);
    for (const std::string& id : intent.bless_targets.empty() ? std::vector<std::string>{target->id}
                                                              : intent.bless_targets) {
      Actor* ally = find_actor(id);
      if (ally == nullptr) {
        continue;
      }
      ally->max_hp += bonus;
      ally->hp += bonus;
      ally->aid_bonus += bonus;
    }
    log_line(actor.name + " casts Aid");
  } else if (key == "beacon_of_hope") {
    target->beacon_of_hope = true;
  } else if (key == "fly") {
    target->flying = true;
  } else if (key == "guidance") {
    target->guided = true;
  } else if (key == "invisibility" || key == "greater_invisibility") {
    add_condition(target->conditions, Condition::Invisible);
  } else if (key == "stoneskin") {
    for (DamageType type : {DamageType::Bludgeoning, DamageType::Piercing, DamageType::Slashing}) {
      if (!has_damage_type(target->defenses.resistances, type)) {
        target->defenses.resistances.push_back(type);
      }
    }
  } else if (key == "lesser_restoration") {
    remove_condition(target->conditions, Condition::Blinded);
    remove_condition(target->conditions, Condition::Deafened);
    remove_condition(target->conditions, Condition::Paralyzed);
    remove_condition(target->conditions, Condition::Poisoned);
  } else if (key == "mage_armor") {
    target->mage_armor_base = 13;
  } else if (key == "mirror_image") {
    target->mirror_images = 3;
  } else if (key == "shield_of_faith") {
    target->faith_bonus = 2;
  } else if (key == "sanctuary") {
    target->sanctuary = true;
  } else if (key == "spare_the_dying") {
    if (target->hp <= 0 && target->alive()) {
      add_condition(target->conditions, Condition::Stable);
      log_line(target->name + " is stabilized");
    }
  } else if (key == "revivify") {
    if (has_condition(target->conditions, Condition::Dead)) {
      remove_condition(target->conditions, Condition::Dead);
      remove_condition(target->conditions, Condition::Unconscious);
      target->hp = 1;
      log_line(target->name + " returns to life");
    }
  } else if (key == "sleep") {
    int pool = dice_.roll(slot_level > 1 ? std::to_string(5 + 2 * (slot_level - 1)) + "d8" : "5d8").total;
    std::vector<Actor*> victims;
    for (Actor& other : actors_) {
      if (other.conscious() && other.id != actor.id) {
        victims.push_back(&other);
      }
    }
    std::sort(victims.begin(), victims.end(), [](Actor* a, Actor* b) { return a->hp < b->hp; });
    for (Actor* victim : victims) {
      if (victim->hp > pool) {
        continue;
      }
      pool -= victim->hp;
      add_condition(victim->conditions, Condition::Unconscious);
      log_line(victim->name + " falls asleep");
    }
  } else if (key == "misty_step") {
    if (map_.in_bounds(intent.aim) && grid_distance_feet(actor.position, intent.aim) <= 30) {
      actor.position = intent.aim;
      actor.world = cell_center_feet(intent.aim);
      log_line(actor.name + " misty steps");
    }
  } else if (key == "dimension_door") {
    if (map_.in_bounds(intent.aim) && grid_distance_feet(actor.position, intent.aim) <= 500) {
      actor.position = intent.aim;
      actor.world = cell_center_feet(intent.aim);
      log_line(actor.name + " steps through a dimension door");
    }
  } else if (key == "hunters_mark" || key == "hunter_s_mark") {
    target->marked_by = actor.id;
  } else if (key == "fire_shield") {
    if (!has_damage_type(target->defenses.resistances, DamageType::Fire)) {
      target->defenses.resistances.push_back(DamageType::Fire);
    }
    log_line(target->name + " is wreathed in a fire shield");
  } else if (key == "freedom_of_movement") {
    target->free_movement = true;
    log_line(target->name + " ignores difficult terrain and magical restraint");
  } else if (key == "haste") {
    target->hasted = true;
    target->armor_class += 2;
  } else if (key == "blur") {
    target->blurred = true;
  } else if (key == "heroism") {
    target->heroism = true;
    target->temp_hp = std::max(target->temp_hp, std::max(1, actor.abilities.modifier(actor.spellcasting.ability)));
  } else if (key == "divine_favor") {
    actor.divine_favor = true;
  } else if (key == "magic_weapon") {
    actor.magic_weapon_bonus = 1;
  } else if (key == "shillelagh") {
    actor.shillelagh = true;
  } else if (key == "bane") {
    for (Actor& other : actors_) {
      if (hostile(actor, other) && other.conscious()) {
        other.baned = true;
      }
    }
  } else if (key == "dispel_magic") {
    target->concentrating_spell.clear();
    target->blessed_by.clear();
    target->faith_bonus = 0;
    target->flying = false;
    target->hasted = false;
    target->blurred = false;
    remove_condition(target->conditions, Condition::Invisible);
    log_line("Dispel Magic ends spells on " + target->name);
  } else if (key == "counterspell") {
    log_line(actor.name + " counterspells");
  } else if (spell.resolution == "buff" || spell.resolution == "utility" || key == "druidcraft" ||
             key == "prestidigitation" || key == "thaumaturgy" || key == "mage_hand" ||
             key == "minor_illusion" || key == "identify" || key == "light") {
    apply_srd_buff(actor, *target, spell, slot_level);
  }
}

void Encounter::apply_srd_buff(Actor& actor, Actor& target, const Spell& spell, int slot_level) {
  const std::string key = spell_key(spell);
  if (key == "false_life") {
    target.temp_hp = std::max(target.temp_hp, dice_.roll("1d4").total + 4 + 5 * std::max(0, slot_level - 1));
    log_line(target.name + " gains temporary hit points");
  } else if (key == "longstrider") {
    target.speed += 10;
    log_line(target.name + " gains 10 feet of speed");
  } else if (key == "barkskin") {
    target.armor_class = std::max(target.armor_class, 16);
    log_line(target.name + "'s AC cannot be less than 16");
  } else if (key == "darkvision") {
    target.darkvision_feet = std::max(target.darkvision_feet, 60);
    log_line(target.name + " gains darkvision");
  } else if (key == "protection_from_poison") {
    remove_condition(target.conditions, Condition::Poisoned);
    if (!has_damage_type(target.defenses.resistances, DamageType::Poison)) {
      target.defenses.resistances.push_back(DamageType::Poison);
    }
    log_line(target.name + " is protected from poison");
  } else if (key == "see_invisibility" || key == "enhance_ability" || key == "spider_climb" || key == "jump" ||
             key == "expeditious_retreat" || key == "true_strike" || key == "alter_self" ||
             key == "gaseous_form" || key == "tongues" || key == "water_breathing" || key == "water_walk" ||
             key == "nondetection" || key == "death_ward" || key == "protection_from_evil_and_good" ||
             key == "dispel_evil_and_good" || key == "antilife_shell" || key == "blink" || key == "mislead" ||
             key == "seeming" || key == "warding_bond") {
    if (key == "mislead") {
      add_condition(target.conditions, Condition::Invisible);
    }
    if (key == "gaseous_form") {
      target.flying = true;
    }
    log_line(target.name + " gains " + spell.name);
  } else if (key == "greater_restoration") {
    remove_condition(target.conditions, Condition::Charmed);
    remove_condition(target.conditions, Condition::Petrified);
    remove_condition(target.conditions, Condition::Poisoned);
    target.exhaustion = std::max(0, target.exhaustion - 1);
    log_line(target.name + " receives Greater Restoration");
  } else if (key == "raise_dead" || key == "reincarnate") {
    if (has_condition(target.conditions, Condition::Dead) || target.hp <= 0) {
      remove_condition(target.conditions, Condition::Dead);
      remove_condition(target.conditions, Condition::Unconscious);
      target.hp = 1;
      log_line(target.name + " returns to life");
    } else {
      log_line(spell.name + " needs a dead creature");
    }
  } else if (key == "goodberry") {
    apply_healing(target, 1, actor.id);
  } else if (key == "resistance") {
    target.resistance_ready = true;
    log_line(target.name + " can add 1d4 to one saving throw");
  } else if (key == "branding_smite") {
    actor.branding_smite_armed = true;
    log_line(actor.name + " readies Branding Smite");
  } else if (key == "find_traps") {
    log_line(actor.name + " senses whether a trap is within 120 feet");
  } else if (key == "tiny_hut" || key == "private_sanctum" || key == "faithful_hound" || key == "secret_chest" ||
             key == "arcanists_magic_aura" || key == "telepathic_bond") {
    log_line(actor.name + " casts " + spell.name + " and the ward or link takes effect");
  } else {
    log_line(actor.name + " casts " + spell.name + " and it takes effect");
  }
}

void Encounter::tick_spell_effects(Actor& actor) {
  if (actor.repeat_save_spell.empty()) {
    return;
  }
  Actor* source = find_actor(actor.repeat_save_source);
  const int dc = source == nullptr ? 10 : source->spellcasting.save_dc;
  CheckRequest request;
  request.scores = actor.abilities;
  Ability repeat_ability = Ability::Wisdom;
  if (actor.repeat_save_spell.find("banishment") != std::string::npos) {
    repeat_ability = Ability::Charisma;
  } else if (actor.repeat_save_spell.find("hold_person") != std::string::npos) {
    repeat_ability = Ability::Wisdom;
  }
  request.ability = repeat_ability;
  request.dc = dc;
  request.level = actor.level;
  request.proficient = actor.proficient_in_save(repeat_ability);
  CheckResult save = saving_throw(dice_, request, bus_);
  apply_save_auras(actor, save);
  actor.last_save_failed = !save.success;
  actor.last_save_natural = save.natural;
  actor.last_save_total = save.total;
  actor.last_save_dc = save.dc;
  log_line(actor.name + " repeats a save against " + actor.repeat_save_spell + ": " +
           std::to_string(save.total) + " vs DC " + std::to_string(dc));
  if (!save.success) {
    return;
  }
  remove_condition(actor.conditions, Condition::Paralyzed);
  remove_condition(actor.conditions, Condition::Restrained);
  remove_condition(actor.conditions, Condition::Frightened);
  remove_condition(actor.conditions, Condition::Incapacitated);
  actor.slowed = false;
  actor.repeat_save_spell.clear();
  actor.repeat_save_source.clear();
}

void Encounter::apply_linger_effects() {
  for (const LingerZone& zone : linger_zones_) {
    Actor* caster = find_actor(zone.caster_id);
    for (Actor& actor : actors_) {
      if (!actor.alive()) {
        continue;
      }
      bool inside = false;
      for (const GridPos& cell : zone.cells) {
        if (cell.x == actor.position.x && cell.y == actor.position.y) {
          inside = true;
          break;
        }
      }
      if (!inside) {
        continue;
      }
      const std::string key = zone.spell_id.substr(zone.spell_id.rfind('.') + 1);
      if (key == "spirit_guardians" || key == "moonbeam" || key == "flaming_sphere" || key == "call_lightning" ||
          key == "wall_of_fire" || key == "cloudkill" || key == "insect_plague") {
        std::string notation = key == "spirit_guardians" ? "3d8" : "2d10";
        DamageType type = key == "moonbeam" ? DamageType::Radiant : DamageType::Fire;
        if (key == "wall_of_fire") {
          notation = "5d8";
          type = DamageType::Fire;
        } else if (key == "cloudkill") {
          notation = "5d8";
          type = DamageType::Poison;
        } else if (key == "insect_plague") {
          notation = "4d10";
          type = DamageType::Piercing;
        }
        int damage = dice_.roll(notation).total;
        apply_damage(actor, damage, type, false, zone.caster_id);
      } else if (key == "web") {
        add_condition(actor.conditions, Condition::Restrained);
      } else if (key == "grease") {
        add_condition(actor.conditions, Condition::Prone);
      } else if (key == "darkness") {
        add_condition(actor.conditions, Condition::Blinded);
      }
      (void)caster;
    }
  }
}

IntentResult Encounter::resolve_help(Actor& actor, const Intent& intent) {
  if (!actor.action_available) {
    return reject("no action remaining");
  }
  Actor* target = find_actor(intent.target_id);
  if (target == nullptr || !target->alive()) {
    return reject("help needs a target");
  }
  if (grid_distance_feet(actor.position, target->position) > 5) {
    return reject("target is out of reach");
  }
  actor.action_available = false;
  if (target->hp <= 0 && target->is_pc && target->alive()) {
    CheckRequest request;
    request.scores = actor.abilities;
    request.ability = Ability::Wisdom;
    request.dc = 10;
    request.level = actor.level;
    request.proficient = std::find(actor.skills.begin(), actor.skills.end(), "medicine") !=
                         actor.skills.end();
    CheckResult check = ability_check(dice_, request, bus_);
    if (check.success) {
      add_condition(target->conditions, Condition::Stable);
      log_line(actor.name + " stabilizes " + target->name);
    } else {
      log_line(actor.name + " fails to stabilize " + target->name);
    }
  } else {
    target->guided = true;
    log_line(actor.name + " helps " + target->name);
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_ready(Actor& actor) {
  if (!actor.action_available) {
    return reject("no action remaining");
  }
  actor.action_available = false;
  actor.readied = true;
  log_line(actor.name + " readies an action");
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_shove(Actor& actor, const Intent& intent) {
  Actor* target = find_actor(intent.target_id);
  if (target == nullptr || !target->alive() || !actor.action_available) {
    return reject("cannot shove");
  }
  if (grid_distance_feet(actor.position, target->position) > 5) {
    return reject("target is out of melee reach");
  }
  actor.action_available = false;
  const bool ath = std::find(actor.skills.begin(), actor.skills.end(), "athletics") != actor.skills.end();
  const int attack = dice_.roll("1d20").total + actor.abilities.modifier(Ability::Strength) +
                     (ath ? actor.proficiency() : 0);
  const int def_str = target->abilities.modifier(Ability::Strength) +
                      (std::find(target->skills.begin(), target->skills.end(), "athletics") != target->skills.end()
                           ? target->proficiency() : 0);
  const int def_dex = target->abilities.modifier(Ability::Dexterity) +
                      (std::find(target->skills.begin(), target->skills.end(), "acrobatics") != target->skills.end()
                           ? target->proficiency() : 0);
  const int defense = dice_.roll("1d20").total + std::max(def_str, def_dex);
  if (attack >= defense) {
    add_condition(target->conditions, Condition::Prone);
    log_line(actor.name + " shoves " + target->name + " prone");
  } else {
    log_line(actor.name + " fails to shove " + target->name);
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_grapple(Actor& actor, const Intent& intent) {
  Actor* target = find_actor(intent.target_id);
  if (target == nullptr || !target->alive() || !actor.action_available) {
    return reject("cannot grapple");
  }
  if (grid_distance_feet(actor.position, target->position) > 5) {
    return reject("target is out of melee reach");
  }
  actor.action_available = false;
  const bool ath = std::find(actor.skills.begin(), actor.skills.end(), "athletics") != actor.skills.end();
  const int bonus = actor.abilities.modifier(Ability::Strength) + (ath ? actor.proficiency() : 0);
  const int attack = dice_.roll("1d20").total + bonus;
  const int def_str = target->abilities.modifier(Ability::Strength) +
                      (std::find(target->skills.begin(), target->skills.end(), "athletics") != target->skills.end()
                           ? target->proficiency() : 0);
  const int def_dex = target->abilities.modifier(Ability::Dexterity) +
                      (std::find(target->skills.begin(), target->skills.end(), "acrobatics") != target->skills.end()
                           ? target->proficiency() : 0);
  const int defense = dice_.roll("1d20").total + std::max(def_str, def_dex);
  if (attack >= defense) {
    add_condition(target->conditions, Condition::Grappled);
    target->grappled_by = actor.id;
    target->movement_remaining = 0;
    log_line(actor.name + " grapples " + target->name);
  } else {
    log_line(actor.name + " fails to grapple " + target->name);
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_offhand(Actor& actor, const Intent& intent) {
  if (!actor.bonus_available) {
    return reject("no bonus action remaining");
  }
  const bool style = actor.fighting_style == "two_weapon_fighting" || actor.fighting_style == "two-weapon fighting";
  (void)style;
  actor.bonus_available = false;
  Intent attack = intent;
  attack.type = IntentType::Attack;
  IntentResult result = resolve_attack(actor, attack, false);
  if (result.ok && !style) {
    log_line(actor.name + " makes an off-hand attack without the ability modifier");
  }
  return result;
}

IntentResult Encounter::resolve_attune(Actor& actor, const Intent& intent) {
  const std::string item = intent.action_id.empty() ? intent.item_instance : intent.action_id;
  if (item.empty() || !carried(actor, item)) {
    return reject("that item is not carried");
  }
  if (actor.attuned.size() >= 3) {
    return reject("already attuned to three items");
  }
  if (std::find(actor.attuned.begin(), actor.attuned.end(), item) == actor.attuned.end()) {
    actor.attuned.push_back(item);
  }
  log_line(actor.name + " attunes to " + item);
  IntentResult result;
  result.ok = true;
  return result;
}


namespace {

struct ThrowChoice {
  bool ok = false;
  std::string error;
  std::string item_id;
  std::string source;  // inventory, drop, container
  std::string source_id;
  bool weapon = false;
};

bool item_can_throw(const ItemDef& item) {
  return item_has_property(item, "thrown") || item.throwable;
}

ThrowChoice choose_throw(const Encounter& encounter, const Actor& actor, const std::string& item_ref,
                         const ItemCatalog& items, const std::vector<WorldDrop>& drops,
                         const std::vector<ContainerState>& containers) {
  ThrowChoice choice;
  auto from_item = [&](const std::string& item_id, const std::string& source, const std::string& source_id) {
    const ItemDef* def = find_item(items, item_id);
    if (def == nullptr) {
      choice.error = "unknown item";
      return;
    }
    if (!item_can_throw(*def) && source != "container") {
      choice.error = "item cannot be thrown";
      return;
    }
    choice.ok = true;
    choice.item_id = def->id;
    choice.source = source;
    choice.source_id = source_id;
    choice.weapon = item_has_property(*def, "thrown");
  };

  if (item_ref.empty()) {
    const ItemStack* held = find_stack(actor.inventory, actor.inventory.equipped.main_hand);
    if (held == nullptr) {
      choice.error = "nothing to throw";
      return choice;
    }
    from_item(held->item_id, "inventory", held->instance_id);
    return choice;
  }

  if (const ItemStack* stack = find_stack(actor.inventory, item_ref)) {
    from_item(stack->item_id, "inventory", stack->instance_id);
    return choice;
  }
  if (const ItemStack* stack = find_stack_by_item(actor.inventory, item_ref)) {
    from_item(stack->item_id, "inventory", stack->instance_id);
    return choice;
  }
  for (const WorldDrop& drop : drops) {
    if (drop.id != item_ref || drop.items.empty()) {
      continue;
    }
    if (grid_distance_feet(actor.position, GridPos{drop.x, drop.y}) > 5) {
      choice.error = "loose object is too far away";
      return choice;
    }
    from_item(drop.items.front().item_id, "drop", drop.id);
    return choice;
  }
  for (const ContainerState& container : containers) {
    if (container.id != item_ref) {
      continue;
    }
    if (!container.throwable) {
      choice.error = "object is not throwable";
      return choice;
    }
    if (grid_distance_feet(actor.position, GridPos{container.x, container.y}) > 5) {
      choice.error = "loose object is too far away";
      return choice;
    }
    const std::string item_id = container.item.empty() ? container.id : container.item;
    const ItemDef* def = find_item(items, item_id);
    if (def == nullptr) {
      choice.error = "throwable object has no item";
      return choice;
    }
    choice.ok = true;
    choice.item_id = def->id;
    choice.source = "container";
    choice.source_id = container.id;
    choice.weapon = item_has_property(*def, "thrown");
    return choice;
  }
  choice.error = "nothing to throw";
  (void)encounter;
  return choice;
}

WeaponAttack throw_attack(const Actor& actor, const ItemDef& item, bool weapon) {
  if (weapon) {
    WeaponAttack attack = attack_from_weapon(actor, item, false);
    attack.kind = "ranged";
    if (attack.range_normal <= 0) {
      attack.range_normal = 20;
    }
    if (attack.range_long <= 0) {
      attack.range_long = 60;
    }
    return attack;
  }
  WeaponAttack attack;
  attack.name = item.name;
  attack.kind = "ranged";
  attack.ability = Ability::Strength;
  attack.ability_set = true;
  attack.proficient = actor.has_feature("improvised_weapons") || actor.has_feature("tavern_brawler");
  const int mod = actor.abilities.modifier(Ability::Strength);
  attack.bonus = mod + (attack.proficient ? actor.proficiency() : 0);
  attack.bonus_set = true;
  attack.range_normal = 20;
  attack.range_long = 60;
  attack.damage = "1d4" + std::string(mod >= 0 ? "+" : "") + std::to_string(mod);
  attack.damage_type = DamageType::Bludgeoning;
  return attack;
}

}  // namespace

IntentResult Encounter::resolve_throw(Actor& actor, const Intent& intent) {
  if (!actor.action_available && actor.attacks_remaining <= 0) {
    return reject("no action remaining");
  }
  Actor* target = find_actor(intent.target_id);
  if (target == nullptr || !target->alive()) {
    return reject("invalid target");
  }
  if (!hostile(actor, *target)) {
    return reject("target is not hostile");
  }
  const std::string item_ref = intent.item_instance.empty() ? intent.action_id : intent.item_instance;
  ThrowChoice choice = choose_throw(*this, actor, item_ref, items_, drops_, containers_);
  if (!choice.ok) {
    return reject(choice.error.empty() ? "nothing to throw" : choice.error);
  }
  const ItemDef* item = find_item(items_, choice.item_id);
  if (item == nullptr) {
    return reject("unknown item");
  }
  if (cover_from_obstacles(map_, actor.position, target->position) == Cover::Total ||
      !has_line_of_sight(actor.id, target->id)) {
    return reject("target has total cover (no line of sight)");
  }
  WeaponAttack attack = throw_attack(actor, *item, choice.weapon);
  const int dist = grid_distance_feet(actor.position, target->position);
  const int max_range = attack.range_long > 0 ? attack.range_long : attack.range_normal;
  if (dist > max_range) {
    return reject("target is out of range");
  }

  if (actor.attacks_remaining <= 0) {
    actor.attacks_remaining = attacks_per_action(actor);
  }
  actor.attacks_remaining -= 1;
  if (actor.attacks_remaining <= 0) {
    actor.action_available = false;
  }

  if (choice.source == "inventory") {
    ItemStack* stack = find_stack_mut(actor.inventory, choice.source_id);
    if (stack != nullptr) {
      if (actor.inventory.equipped.main_hand == stack->instance_id && stack->quantity <= 1) {
        actor.inventory.equipped.main_hand.clear();
      }
      if (actor.inventory.equipped.off_hand == stack->instance_id && stack->quantity <= 1) {
        actor.inventory.equipped.off_hand.clear();
      }
      stack->quantity -= 1;
      if (stack->quantity <= 0) {
        const std::string gone = stack->instance_id;
        actor.inventory.items.erase(
            std::remove_if(actor.inventory.items.begin(), actor.inventory.items.end(),
                           [&](const ItemStack& entry) { return entry.instance_id == gone; }),
            actor.inventory.items.end());
      }
      recompute_loadout(actor, items_, bus_);
    }
  } else if (choice.source == "drop") {
    auto it = std::find_if(drops_.begin(), drops_.end(),
                           [&](const WorldDrop& drop) { return drop.id == choice.source_id; });
    if (it != drops_.end()) {
      if (!it->items.empty()) {
        it->items.front().quantity -= 1;
        if (it->items.front().quantity <= 0) {
          it->items.erase(it->items.begin());
        }
      }
      if (it->items.empty() && it->gold_copper <= 0) {
        drops_.erase(it);
      }
    }
  } else if (choice.source == "container") {
    containers_.erase(std::remove_if(containers_.begin(), containers_.end(),
                                     [&](const ContainerState& container) {
                                       return container.id == choice.source_id;
                                     }),
                      containers_.end());
  }

  log_line(actor.name + " throws " + item->name + " at " + target->name);
  resolve_weapon_hit(actor, *target, attack, false);

  GridPos land = target->position;
  bool placed = false;
  for (GridPos adj : neighbors8(target->position)) {
    if (!map_.in_bounds(adj) || map_.is_blocked(adj)) {
      continue;
    }
    bool occupied = false;
    for (const Actor& other : actors_) {
      if (other.alive() && other.position == adj) {
        occupied = true;
        break;
      }
    }
    if (!occupied) {
      land = adj;
      placed = true;
      break;
    }
  }
  if (!placed && map_.is_blocked(land)) {
    land = target->position;
  }
  WorldDrop drop;
  drop.id = "drop-" + std::to_string(next_drop_++);
  drop.source_id = actor.id;
  drop.x = land.x;
  drop.y = land.y;
  ItemStack landed;
  landed.item_id = item->id;
  landed.quantity = 1;
  landed.instance_id = drop.id;
  drop.items.push_back(landed);
  drops_.push_back(std::move(drop));
  log_line(item->name + " lands at (" + std::to_string(land.x) + "," + std::to_string(land.y) + ")");

  if (combat_from_exploration_ && !target->in_combat) {
    join_combatant(*target, "targeted");
  }
  check_finished();
  IntentResult result;
  result.ok = true;
  return result;
}

AttackPreview Encounter::preview_throw(const std::string& actor_id, const std::string& target_id,
                                       const std::string& item_ref) const {
  AttackPreview out;
  const Actor* actor = find_actor(actor_id);
  const Actor* target = find_actor(target_id);
  if (actor == nullptr || target == nullptr || !actor->alive() || !target->alive()) {
    out.error = "invalid attacker or target";
    return out;
  }
  ThrowChoice choice = choose_throw(*this, *actor, item_ref, items_, drops_, containers_);
  if (!choice.ok) {
    out.error = choice.error.empty() ? "nothing to throw" : choice.error;
    return out;
  }
  const ItemDef* item = find_item(items_, choice.item_id);
  if (item == nullptr) {
    out.error = "unknown item";
    return out;
  }
  WeaponAttack attack = throw_attack(*actor, *item, choice.weapon);
  out.ok = true;
  out.distance_feet = grid_distance_feet(actor->position, target->position);
  out.range_feet = attack.range_long;
  out.in_range = out.distance_feet <= attack.range_long;
  if (!out.in_range) {
    out.reasons.push_back("Out of range");
  }
  const Cover cov = cover_from_obstacles(map_, actor->position, target->position);
  out.cover = cover_name(cov);
  out.cover_ac_bonus = cover_ac_bonus(cov);
  if (cov == Cover::Total || !has_line_of_sight(actor->id, target->id)) {
    out.hit_chance = 0;
    out.in_range = false;
    out.reasons.push_back("Total Cover");
    return out;
  }
  const RollMode mode = attack_roll_mode(*actor, *target, attack, false);
  out.advantage = mode == RollMode::Advantage;
  out.disadvantage = mode == RollMode::Disadvantage;
  out.attack_bonus = attack.bonus + high_ground_modifier(*actor, *target);
  out.target_ac = effective_armor_class(*actor, *target, false);
  out.damage_dice = attack.damage;
  out.damage_type = damage_type_name(attack.damage_type);
  if (out.distance_feet > attack.range_normal) {
    out.reasons.push_back("Long range");
  }
  int hits = 0;
  for (int face = 1; face <= 20; ++face) {
    if (face == 1) {
      continue;
    }
    if (face == 20 || face + out.attack_bonus >= out.target_ac) {
      hits += 1;
    }
  }
  out.hit_chance = hits * 5;
  if (mode == RollMode::Disadvantage) {
    out.hit_chance = out.hit_chance * out.hit_chance / 100;
  } else if (mode == RollMode::Advantage) {
    const int miss = 100 - out.hit_chance;
    out.hit_chance = 100 - miss * miss / 100;
  }
  if (!out.in_range) {
    out.hit_chance = 0;
  }
  out.crit_chance = mode == RollMode::Advantage ? 10 : 5;
  return out;
}

}  // namespace hexcore

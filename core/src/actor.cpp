// SPDX-License-Identifier: Apache-2.0
#include "hexcore/actor.hpp"

#include "hexcore/class_features.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/error.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

bool list_has(const std::vector<std::string>& values, const std::string& needle) {
  const std::string key = lower_copy(needle);
  for (const std::string& value : values) {
    if (lower_copy(value) == key) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool Actor::has_feature(const std::string& feature) const {
  return list_has(features, feature);
}

bool Actor::has_trait(const std::string& trait) const {
  return list_has(traits, trait);
}

bool Actor::conscious() const {
  return hp > 0 && !has_condition(conditions, Condition::Dead) &&
         !has_condition(conditions, Condition::Unconscious) &&
         !has_condition(conditions, Condition::Paralyzed) &&
         !has_condition(conditions, Condition::Stunned) &&
         !has_condition(conditions, Condition::Petrified) &&
         !has_condition(conditions, Condition::Incapacitated);
}

bool Actor::alive() const { return !has_condition(conditions, Condition::Dead); }

int Actor::proficiency() const { return proficiency_bonus(level); }

bool Actor::proficient_in_save(Ability ability) const {
  return std::find(save_proficiencies.begin(), save_proficiencies.end(), ability) !=
         save_proficiencies.end();
}

Senses Actor::senses() const {
  Senses senses;
  senses.darkvision_feet = darkvision_feet;
  senses.view_distance_feet = view_distance_feet;
  return senses;
}

void sync_world_from_grid(Actor& actor) {
  actor.world = cell_center_feet(actor.position);
}

void sync_grid_from_world(Actor& actor) {
  actor.position = feet_to_cell(actor.world);
}

Actor actor_from_character(const Character& character, const std::string& instance_id,
                           GridPos position) {
  Actor actor;
  actor.id = instance_id.empty() ? character.id : instance_id;
  actor.content_id = character.id;
  actor.name = character.name;
  actor.side = Side::Party;
  actor.is_pc = true;
  actor.race = character.race;
  actor.class_name = character.class_name;
  actor.size = character.size;
  actor.model = character.model;
  actor.portrait = character.portrait;
  actor.level = character.level;
  actor.copper = character.copper;
  actor.xp = character.xp > 0 ? character.xp : xp_for_level(character.level);
  actor.abilities = character.abilities;
  actor.armor_class = character.armor_class;
  actor.armor_note = character.armor_note;
  actor.max_hp = character.hit_points;
  actor.hp = character.hit_points;
  actor.speed = character.speed_walk;
  actor.base_speed = character.speed_walk;
  actor.position = position;
  actor.attacks = character.attacks;
  actor.armor_proficiencies = character.armor_proficiencies;
  actor.weapon_proficiencies = character.weapon_proficiencies;
  actor.fighting_style = character.fighting_style;
  actor.defenses = character.defenses;
  actor.save_proficiencies = character.save_proficiencies;
  actor.spellcasting = character.spellcasting;
  actor.slots_remaining = character.spellcasting.slots;
  actor.slots_max = character.spellcasting.slots;
  actor.features = character.features;
  actor.traits = character.traits;
  actor.breath_weapon_available = actor.has_trait("breath_weapon") || actor.has_trait("Breath Weapon");
  actor.hit_die_sides = parse_hit_die_sides(character.hit_dice);
  actor.hit_dice_remaining = parse_hit_die_count(character.hit_dice);
  actor.creature_type = "humanoid";
  actor.skills = character.skills;
  if (character.perception_proficient) {
    actor.skills.push_back("perception");
  }
  if (character.stealth_proficient) {
    actor.skills.push_back("stealth");
  }
  actor.darkvision_feet = character.darkvision_feet;
  actor.view_distance_feet = character.view_distance_feet;
  actor.perception_bonus = character.perception_bonus;
  actor.stealth_bonus = character.stealth_bonus;
  actor.passive_perception = character.passive_perception > 0
                                 ? character.passive_perception
                                 : 10 + character.perception_bonus;
  actor.control = ControlOwner{};
  actor.movement_remaining = actor.speed;
  actor.second_wind_available = actor.has_feature("second_wind");
  actor.action_surge_available = actor.has_feature("action_surge");
  actor.arcane_recovery_available = actor.has_feature("arcane_recovery");
  actor.channel_divinity_remaining = actor.has_feature("channel_divinity") ? 1 : 0;
  actor.sneak_attack_dice = character.sneak_attack_dice;
  seed_class_resources(actor);
  sync_world_from_grid(actor);
  if (actor.spellcasting.present) {
    if (actor.spellcasting.save_dc == 0) {
      actor.spellcasting.save_dc =
          8 + actor.proficiency() + actor.abilities.modifier(actor.spellcasting.ability);
    }
    if (actor.spellcasting.attack_bonus == 0) {
      actor.spellcasting.attack_bonus =
          actor.proficiency() + actor.abilities.modifier(actor.spellcasting.ability);
    }
  }
  return actor;
}

Actor actor_from_creature(const Creature& creature, const std::string& instance_id,
                          GridPos position) {
  Actor actor;
  actor.id = instance_id.empty() ? creature.id : instance_id;
  actor.content_id = creature.id;
  actor.name = creature.name;
  actor.side = Side::Enemy;
  actor.is_pc = false;
  actor.size = creature.size;
  actor.model = creature.model;
  actor.portrait = creature.portrait;
  actor.model_scale = creature.model_scale;
  actor.model_width = creature.model_width;
  actor.model_tint = creature.model_tint;
  actor.model_keep = creature.model_keep;
  actor.level = 1;
  actor.abilities = creature.abilities;
  actor.armor_class = creature.armor_class;
  actor.armor_note = creature.armor_note;
  actor.max_hp = creature.hit_points;
  actor.hp = creature.hit_points;
  actor.speed = creature.speed_walk;
  actor.base_speed = creature.speed_walk;
  actor.position = position;
  actor.attacks = creature.attacks;
  actor.defenses = creature.defenses;
  actor.condition_immunities = creature.condition_immunities;
  actor.save_proficiencies = creature.save_proficiencies;
  actor.darkvision_feet = creature.darkvision_feet;
  actor.view_distance_feet = creature.view_distance_feet;
  actor.perception_bonus = creature.perception_bonus;
  actor.stealth_bonus = creature.stealth_bonus;
  actor.passive_perception = creature.passive_perception > 0
                                 ? creature.passive_perception
                                 : 10 + creature.perception_bonus;
  actor.control = ai_owner();
  actor.movement_remaining = actor.speed;
  actor.hit_die_sides = parse_hit_die_sides(creature.hit_dice);
  actor.hit_dice_remaining = parse_hit_die_count(creature.hit_dice);
  actor.creature_type = creature.type;
  actor.challenge = creature.challenge;
  actor.xp = creature.xp;
  actor.legendary_max = creature.legendary.count;
  actor.legendary_remaining = creature.legendary.count;
  actor.legendary_options = creature.legendary.options;
  actor.legendary_resistance_max = creature.legendary_resistance;
  actor.legendary_resistance_remaining = creature.legendary_resistance;
  sync_world_from_grid(actor);
  for (const NamedText& trait : creature.traits) {
    actor.traits.push_back(trait.name);
  }
  if (actor.attacks.empty()) {
    for (const CreatureAction& action : creature.actions) {
      if (action.damage.empty() || action.attack_bonus.empty()) {
        continue;
      }
      WeaponAttack attack;
      attack.name = action.name;
      attack.kind = "melee";
      attack.bonus_set = true;
      std::string bonus = action.attack_bonus;
      if (!bonus.empty() && bonus.front() == '+') {
        bonus.erase(bonus.begin());
      }
      attack.bonus = std::stoi(bonus);
      attack.damage = action.damage;
      attack.damage_type = DamageType::Bludgeoning;
      actor.attacks.push_back(std::move(attack));
    }
  }
  return actor;
}

Ability weapon_attack_ability(const Actor& actor, const WeaponAttack& attack) {
  if (attack.ability_set) {
    return attack.ability;
  }
  if (attack.kind == "ranged") {
    return Ability::Dexterity;
  }
  if (attack.finesse) {
    return actor.abilities.modifier(Ability::Dexterity) >
                   actor.abilities.modifier(Ability::Strength)
               ? Ability::Dexterity
               : Ability::Strength;
  }
  return Ability::Strength;
}

int weapon_attack_bonus(const Actor& actor, const WeaponAttack& attack) {
  if (attack.bonus_set) {
    return attack.bonus;
  }
  const Ability ability = weapon_attack_ability(actor, attack);
  int bonus = actor.abilities.modifier(ability);
  if (attack.proficient) {
    bonus += actor.proficiency();
  }
  bonus += archery_bonus(actor, attack);
  return bonus;
}

}  // namespace hexcore

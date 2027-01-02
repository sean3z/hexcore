// SPDX-License-Identifier: Apache-2.0
#include "hexcore/class_features.hpp"

#include "hexcore/damage.hpp"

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

bool wearing_heavy_or_medium_note(const Actor& actor) {
  const std::string note = lower_copy(actor.armor_note);
  return note.find("chain") != std::string::npos || note.find("plate") != std::string::npos ||
         note.find("scale") != std::string::npos || note.find("breast") != std::string::npos ||
         note.find("half") != std::string::npos || note.find("hide") != std::string::npos ||
         note.find("splint") != std::string::npos || note.find("ring") != std::string::npos;
}

}  // namespace

bool class_casts_spells(const ClassDef& class_def) {
  return class_def.spellcasting == "full" || class_def.spellcasting == "half" ||
         class_def.spellcasting == "pact";
}

void seed_class_resources(Actor& actor) {
  actor.attacks_remaining = attacks_per_action(actor);
  actor.sneak_attack_used = false;
  actor.reckless = false;
  actor.stunning_strike_armed = false;
  if (actor.has_feature("rage")) {
    if (actor.level >= 20) {
      actor.rage_remaining = 99;
    } else if (actor.level >= 17) {
      actor.rage_remaining = 6;
    } else if (actor.level >= 12) {
      actor.rage_remaining = 5;
    } else if (actor.level >= 6) {
      actor.rage_remaining = 4;
    } else if (actor.level >= 3) {
      actor.rage_remaining = 3;
    } else {
      actor.rage_remaining = 2;
    }
  }
  if (actor.has_feature("ki")) {
    actor.ki_remaining = actor.level;
  }
  if (actor.has_feature("font_of_magic")) {
    actor.sorcery_points = actor.level;
  }
  if (actor.has_feature("channel_divinity")) {
    const std::string klass = lower_copy(actor.class_name);
    const bool cleric = klass.find("cleric") != std::string::npos;
    actor.channel_divinity_remaining =
        cleric && actor.level >= 18 ? 3 : (cleric && actor.level >= 6 ? 2 : 1);
  }
  if (actor.has_feature("indomitable")) {
    actor.indomitable_remaining = actor.level >= 17 ? 3 : (actor.level >= 13 ? 2 : 1);
  }
  actor.divine_intervention_available = actor.has_feature("divine_intervention");
  actor.wholeness_available = actor.has_feature("wholeness_of_body");
  actor.dark_ones_luck_available = actor.has_feature("dark_ones_own_luck");
  actor.divine_strike_used = false;
  actor.empowered_spell_armed = false;
  actor.countercharm_active = false;
  if (actor.has_feature("fiendish_resilience") && actor.chosen_resistance.empty()) {
    actor.chosen_resistance = "fire";
  }
  if (actor.has_feature("purity_of_body") || actor.has_feature("natures_ward")) {
    if (!has_damage_type(actor.defenses.immunities, DamageType::Poison)) {
      actor.defenses.immunities.push_back(DamageType::Poison);
    }
  }
  if (actor.has_feature("fiendish_resilience") && !actor.chosen_resistance.empty()) {
    const DamageType chosen = parse_damage_type(actor.chosen_resistance);
    if (!has_damage_type(actor.defenses.resistances, chosen)) {
      actor.defenses.resistances.push_back(chosen);
    }
  }
  if (actor.has_feature("lay_on_hands")) {
    actor.lay_on_hands_remaining = actor.level * 5;
  }
  if (actor.has_feature("bardic_inspiration")) {
    actor.inspiration_die = actor.level >= 15 ? 12 : (actor.level >= 10 ? 10 : (actor.level >= 5 ? 8 : 6));
  }
  if (actor.sneak_attack_dice <= 0 && actor.has_feature("sneak_attack")) {
    actor.sneak_attack_dice = (actor.level + 1) / 2;
  }
  actor.breath_weapon_available =
      actor.has_trait("breath_weapon") || actor.has_trait("Breath Weapon");
  apply_rage_resistance(actor);
}

int attacks_per_action(const Actor& actor) {
  if (actor.has_feature("extra_attack_3")) {
    return 4;
  }
  if (actor.has_feature("extra_attack_2")) {
    return 3;
  }
  return actor.has_feature("extra_attack") ? 2 : 1;
}

int rage_damage_bonus(const Actor& actor) {
  if (!actor.raging) {
    return 0;
  }
  if (actor.level >= 16) {
    return 4;
  }
  return actor.level >= 9 ? 3 : 2;
}

int sneak_attack_bonus(Actor& attacker, const Actor& target, const WeaponAttack& attack,
                       bool advantage, bool ally_adjacent, DiceEngine& dice, bool critical,
                       bool disadvantage) {
  (void)target;
  if (!attacker.has_feature("sneak_attack") || attacker.sneak_attack_used || disadvantage) {
    return 0;
  }
  const bool finesse_or_ranged = attack.finesse || attack.kind == "ranged" ||
                                 attack.kind == "melee_or_ranged";
  if (!finesse_or_ranged) {
    return 0;
  }
  if (!advantage && !ally_adjacent) {
    return 0;
  }
  attacker.sneak_attack_used = true;
  const int dice_count = std::max(1, attacker.sneak_attack_dice) * (critical ? 2 : 1);
  DiceExpr expr;
  expr.count = dice_count;
  expr.sides = 6;
  return dice.roll(expr).total;
}

void apply_rage_resistance(Actor& actor) {
  if (!actor.raging) {
    return;
  }
  for (DamageType type : {DamageType::Bludgeoning, DamageType::Piercing, DamageType::Slashing}) {
    if (!has_damage_type(actor.defenses.resistances, type)) {
      actor.defenses.resistances.push_back(type);
    }
  }
}

void clear_rage_resistance(Actor& actor) {
  auto& resist = actor.defenses.resistances;
  resist.erase(std::remove_if(resist.begin(), resist.end(),
                              [](DamageType type) {
                                return type == DamageType::Bludgeoning ||
                                       type == DamageType::Piercing || type == DamageType::Slashing;
                              }),
               resist.end());
}

int unarmored_defense_ac(const Actor& actor, bool wearing_armor, bool has_shield) {
  if (wearing_armor) {
    return 0;
  }
  const int dex = actor.abilities.modifier(Ability::Dexterity);
  if (actor.has_feature("unarmored_defense") && actor.has_feature("rage") && !has_shield) {
    return 10 + dex + actor.abilities.modifier(Ability::Constitution);
  }
  if (actor.has_feature("unarmored_defense") && actor.has_feature("rage") && has_shield) {
    return 10 + dex + actor.abilities.modifier(Ability::Constitution);
  }
  if (actor.has_feature("unarmored_defense") && actor.has_feature("martial_arts") && !has_shield) {
    return 10 + dex + actor.abilities.modifier(Ability::Wisdom);
  }
  if (actor.has_feature("draconic_resilience") && !has_shield) {
    return 13 + dex;
  }
  return 0;
}

int feature_speed_bonus(const Actor& actor, bool wearing_armor, bool has_shield) {
  int bonus = 0;
  if (actor.has_feature("fast_movement") && !wearing_heavy_or_medium_note(actor)) {
    bonus += 10;
  }
  if (actor.has_feature("unarmored_movement") && !wearing_armor && !has_shield) {
    bonus += actor.level >= 6 ? 15 : 10;
  }
  return bonus;
}

int jack_of_all_trades_bonus(const Actor& actor, bool proficient) {
  if (!actor.has_feature("jack_of_all_trades") || proficient) {
    return 0;
  }
  return actor.proficiency() / 2;
}

void apply_martial_arts_unarmed(Actor& actor) {
  if (!actor.has_feature("martial_arts")) {
    return;
  }
  for (WeaponAttack& attack : actor.attacks) {
    if (attack.name != "Unarmed Strike") {
      continue;
    }
    const int dex = actor.abilities.modifier(Ability::Dexterity);
    const int str = actor.abilities.modifier(Ability::Strength);
    const int mod = std::max(dex, str);
    attack.ability = dex >= str ? Ability::Dexterity : Ability::Strength;
    attack.ability_set = true;
    attack.finesse = true;
    attack.bonus = mod + actor.proficiency();
    attack.bonus_set = true;
    const int die = actor.level >= 5 ? 6 : 4;
    attack.damage = "1d" + std::to_string(die) + (mod >= 0 ? "+" : "") + std::to_string(mod);
    attack.damage_type = DamageType::Bludgeoning;
  }
}

int archery_bonus(const Actor& actor, const WeaponAttack& attack) {
  if (actor.fighting_style == "archery" &&
      (attack.kind == "ranged" || attack.kind == "melee_or_ranged")) {
    return 2;
  }
  return 0;
}

int dueling_bonus(const Actor& actor, bool off_hand_weapon, bool shield) {
  if (actor.fighting_style == "dueling" && !off_hand_weapon) {
    (void)shield;
    return 2;
  }
  return 0;
}

int favored_enemy_bonus(const Actor& actor, const Actor& target) {
  if (!actor.has_feature("favored_enemy")) {
    return 0;
  }
  const std::string type = lower_copy(target.creature_type);
  if (type == "humanoid" || type == "beast" || type == "monstrosity" || type == "undead") {
    return 2;
  }
  return 0;
}

ClassFeatureModifier::ClassFeatureModifier(EventType type) : type_(type) {}

void ClassFeatureModifier::apply(GameEvent& event) {
  if (event.type != type_) {
    return;
  }
  if (event.tag == "rage" && event.type == EventType::DamageRoll) {
    event.value += 2;
  }
  if (event.tag == "dueling" && event.type == EventType::DamageRoll) {
    event.value += 2;
  }
  if (event.tag == "favored_enemy" && event.type == EventType::DamageRoll) {
    event.value += 2;
  }
  if (event.tag == "archery" && event.type == EventType::AttackRoll) {
    event.value += 2;
  }
  if (event.tag == "jack_of_all_trades" && event.type == EventType::AbilityCheck) {
    event.value += 1;
  }
}

}  // namespace hexcore

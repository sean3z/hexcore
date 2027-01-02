// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/modifier.hpp"

namespace hexcore {

bool class_casts_spells(const ClassDef& class_def);
void seed_class_resources(Actor& actor);
int attacks_per_action(const Actor& actor);
int rage_damage_bonus(const Actor& actor);
int sneak_attack_bonus(Actor& attacker, const Actor& target, const WeaponAttack& attack,
                       bool advantage, bool ally_adjacent, DiceEngine& dice, bool critical,
                       bool disadvantage = false);
void apply_rage_resistance(Actor& actor);
void clear_rage_resistance(Actor& actor);
int unarmored_defense_ac(const Actor& actor, bool wearing_armor, bool has_shield);
int feature_speed_bonus(const Actor& actor, bool wearing_armor, bool has_shield);
int jack_of_all_trades_bonus(const Actor& actor, bool proficient);
void apply_martial_arts_unarmed(Actor& actor);
int archery_bonus(const Actor& actor, const WeaponAttack& attack);
int dueling_bonus(const Actor& actor, bool off_hand_weapon, bool shield);
int favored_enemy_bonus(const Actor& actor, const Actor& target);

class ClassFeatureModifier : public Modifier {
 public:
  explicit ClassFeatureModifier(EventType type);
  void apply(GameEvent& event) override;

 private:
  EventType type_;
};

}  // namespace hexcore

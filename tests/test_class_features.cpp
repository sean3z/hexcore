// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/class_features.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/modifier.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string data_root() { return std::string(HEXCORE_SOURCE_DIR) + "/data"; }

hexcore::Intent make_intent(hexcore::IntentType type, const std::string& actor) {
  hexcore::Intent intent;
  intent.type = type;
  intent.actor_id = actor;
  return intent;
}

void force_turn(hexcore::Encounter& encounter, const std::string& actor_id) {
  int guard = 0;
  while (encounter.current_actor() != nullptr && encounter.current_actor()->id != actor_id &&
         guard < 32) {
    hexcore::Intent end = make_intent(hexcore::IntentType::EndTurn, encounter.current_actor()->id);
    encounter.submit(end);
    ++guard;
  }
}

}  // namespace

void test_class_features() {
  using namespace hexcore;

  DiceEngine dice(7);
  Encounter encounter(dice);
  encounter.load_from_data_root(data_root());
  encounter.start();

  Actor* fighter = encounter.find_actor("fighter");
  CHECK(fighter != nullptr);
  fighter->features.push_back("extra_attack");
  fighter->features.push_back("rage");
  fighter->features.push_back("sneak_attack");
  fighter->sneak_attack_dice = 2;
  seed_class_resources(*fighter);
  CHECK_EQ(attacks_per_action(*fighter), 2);

  force_turn(encounter, "fighter");
  Actor* goblin = encounter.find_actor("goblin-1");
  CHECK(goblin != nullptr);
  goblin->hp = 80;
  goblin->max_hp = 80;
  fighter->position = goblin->position;
  fighter->position.x = std::max(0, goblin->position.x - 1);
  fighter->attacks_remaining = 2;
  fighter->action_available = true;

  Intent first = make_intent(IntentType::Attack, "fighter");
  first.target_id = "goblin-1";
  first.action_id = fighter->attacks.empty() ? "" : fighter->attacks.front().name;
  const IntentResult hit1 = encounter.submit(first);
  CHECK(hit1.ok);
  CHECK(encounter.find_actor("fighter")->action_available);
  CHECK_EQ(encounter.find_actor("fighter")->attacks_remaining, 1);

  Intent second = make_intent(IntentType::Attack, "fighter");
  second.target_id = "goblin-1";
  second.action_id = first.action_id;
  const IntentResult hit2 = encounter.submit(second);
  CHECK(hit2.ok);
  CHECK(!encounter.find_actor("fighter")->action_available);

  force_turn(encounter, "fighter");
  Intent rage = make_intent(IntentType::Rage, "fighter");
  CHECK(encounter.submit(rage).ok);
  CHECK(encounter.find_actor("fighter")->raging);
  CHECK_EQ(rage_damage_bonus(*encounter.find_actor("fighter")), 2);

  EventBus bus;
  ClassFeatureModifier rage_hook(EventType::DamageRoll);
  bus.subscribe(EventType::DamageRoll, &rage_hook);
  GameEvent damage;
  damage.type = EventType::DamageRoll;
  damage.tag = "rage";
  damage.value = 5;
  bus.emit(damage);
  CHECK_EQ(damage.value, 7);

  Actor barb;
  barb.features = {"unarmored_defense", "rage"};
  barb.abilities.dexterity = 14;
  barb.abilities.constitution = 16;
  CHECK_EQ(unarmored_defense_ac(barb, false, false), 15);

  Actor monk;
  monk.features = {"unarmored_defense", "martial_arts"};
  monk.abilities.dexterity = 16;
  monk.abilities.wisdom = 14;
  CHECK_EQ(unarmored_defense_ac(monk, false, false), 15);

  Actor bard;
  bard.features = {"jack_of_all_trades"};
  bard.level = 5;
  CHECK_EQ(jack_of_all_trades_bonus(bard, false), 1);
  CHECK_EQ(jack_of_all_trades_bonus(bard, true), 0);

  Actor rogue;
  rogue.features = {"sneak_attack"};
  rogue.sneak_attack_dice = 3;
  WeaponAttack rapier;
  rapier.name = "Rapier";
  rapier.kind = "melee";
  rapier.finesse = true;
  DiceEngine sneak_dice(3);
  Actor dummy;
  const int sneak = sneak_attack_bonus(rogue, dummy, rapier, true, false, sneak_dice, false);
  CHECK(sneak >= 3 && sneak <= 18);
  CHECK(rogue.sneak_attack_used);

  Actor monk_ten;
  monk_ten.features = {"evasion", "lands_stride", "purity_of_body", "ki"};
  monk_ten.level = 10;
  seed_class_resources(monk_ten);
  CHECK(has_damage_type(monk_ten.defenses.immunities, DamageType::Poison));

  DiceEngine feature_dice(11);
  Encounter feature_fight(feature_dice);
  feature_fight.load_from_data_root(data_root());
  feature_fight.start();
  Actor barbarian;
  barbarian.features = {"brutal_critical", "feral_instinct"};
  barbarian.level = 9;
  CHECK(barbarian.has_feature("brutal_critical"));
  CHECK(barbarian.has_feature("feral_instinct"));
}

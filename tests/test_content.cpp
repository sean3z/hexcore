// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/content.hpp"
#include "hexcore/error.hpp"
#include "hexcore/rules.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_content() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const Creature bugbear = load_creature_file(
      root + "/data/srd51/creatures/bugbear.yaml",
      root + "/schemas/v1/creature.schema.yaml");
  CHECK_EQ(bugbear.id, "srd51.bugbear");
  CHECK_EQ(bugbear.name, "Bugbear");
  CHECK_EQ(bugbear.armor_class, 16);
  CHECK_EQ(bugbear.hit_points, 27);
  CHECK_EQ(bugbear.abilities.strength, 15);
  CHECK_EQ(bugbear.abilities.modifier(Ability::Dexterity), 2);
  CHECK_EQ(bugbear.challenge, "1");
  CHECK(!bugbear.actions.empty());
  CHECK_EQ(bugbear.model, "res://assets/kaykit/adventurers/Barbarian.glb");

  const Creature skeleton = load_creature_file(
      root + "/data/srd51/creatures/skeleton.yaml",
      root + "/schemas/v1/creature.schema.yaml");
  CHECK_EQ(skeleton.model, "res://assets/kaykit/skeletons/Skeleton_Warrior.glb");
  const Creature modeled = load_creature_yaml(
      "schema_version: 1\nid: srd51.wolf\nname: Wolf\nsize: Medium\ntype: beast\nalignment: unaligned\narmor_class: 13\nhit_points: 11\nhit_dice: 2d8+2\nspeed:\n  walk: 40\nabilities:\n  str: 12\n  dex: 15\n  con: 12\n  int: 3\n  wis: 12\n  cha: 6\npassive_perception: 13\nchallenge: \"1/4\"\nxp: 50\nmodel: res://assets/example.glb\nmodel_scale: 0.4\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  name: string\n  size: string\n  type: string\n  alignment: string\n  armor_class: int\n  hit_points: int\n  hit_dice: string\n  speed: map\n  abilities: map\n  passive_perception: int\n  challenge: string\n  xp: int\n");
  CHECK_EQ(modeled.model, "res://assets/example.glb");
  CHECK_EQ(modeled.model_scale, 0.4f);

  const Spell fire_bolt = load_spell_file(root + "/data/srd51/spells/fire_bolt.yaml",
                                          root + "/schemas/v1/spell.schema.yaml");
  CHECK_EQ(fire_bolt.id, "srd51.fire_bolt");
  CHECK_EQ(fire_bolt.name, "Fire Bolt");
  CHECK_EQ(fire_bolt.level, 0);
  CHECK_EQ(fire_bolt.damage, "1d10");
  CHECK_EQ(fire_bolt.damage_type, "fire");

  const RulesConfig rules = load_rules_file(root + "/examples/rules.yaml",
                                            root + "/schemas/v1/rules.schema.yaml");
  CHECK_EQ(rules.max_party_size, 6);
  CHECK_EQ(rules.feats, false);
  CHECK_EQ(rules.inspiration, true);
  CHECK_EQ(rules.combat_join_radius_feet, 30);
  CHECK_EQ(rules.max_players, 6);
  CHECK_EQ(rules.shared_party_vision, false);
  CHECK_EQ(rules.reaction_timeout_ms, 15000);
  CHECK_EQ(rules.disconnect_policy, "ai");

  CHECK_THROWS(load_creature_yaml("schema_version: 1\nid: broken\n",
                                  "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  name: string\n"));
  CHECK_THROWS(load_spell_yaml("not: [valid", "schema_version: 1\nrequired:\n  schema_version: int\n"));
}

// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/content.hpp"
#include "hexcore/error.hpp"
#include "hexcore/rules.hpp"

#include <exception>
#include <fstream>
#include <sstream>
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
  CHECK_EQ(skeleton.model, "res://assets/kaykit/skeletons/Skeleton_Minion.glb");
  const Creature modeled = load_creature_yaml(
      "schema_version: 1\nid: srd51.wolf\nname: Wolf\nsize: Medium\ntype: beast\nalignment: unaligned\narmor_class: 13\nhit_points: 11\nhit_dice: 2d8+2\nspeed:\n  walk: 40\nabilities:\n  str: 12\n  dex: 15\n  con: 12\n  int: 3\n  wis: 12\n  cha: 6\npassive_perception: 13\nchallenge: \"1/4\"\nxp: 50\nmodel: res://assets/example.glb\nmodel_scale: 0.4\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  name: string\n  size: string\n  type: string\n  alignment: string\n  armor_class: int\n  hit_points: int\n  hit_dice: string\n  speed: map\n  abilities: map\n  passive_perception: int\n  challenge: string\n  xp: int\noptional:\n  model: string\n  model_scale: float\n");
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

  auto read_schema = [](const std::string& path) {
    std::ifstream in(path);
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
  };
  const std::string creature_schema = read_schema(root + "/schemas/v1/creature.schema.yaml");
  const std::string spell_schema = read_schema(root + "/schemas/v1/spell.schema.yaml");
  const std::string character_schema = read_schema(root + "/schemas/v1/character.schema.yaml");

  bool bad_attack = false;
  try {
    load_creature_yaml(
        "schema_version: 1\nid: srd51.bad_attacker\nname: Bad Attacker\nsize: Medium\ntype: humanoid\nalignment: unaligned\narmor_class: 10\nhit_points: 4\nhit_dice: 1d8\nspeed:\n  walk: 30\nabilities:\n  str: 10\n  dex: 10\n  con: 10\n  int: 10\n  wis: 10\n  cha: 10\npassive_perception: 10\nchallenge: \"0\"\nxp: 10\nattacks:\n  - name: Club\n    kind: melee\n    bonus: 2\n    damage: banana\n    damage_type: bludgeoning\n",
        creature_schema);
  } catch (const std::exception& ex) {
    bad_attack = std::string(ex.what()).find("srd51.bad_attacker") != std::string::npos;
  }
  CHECK(bad_attack);

  bool huge_attack = false;
  try {
    load_character_yaml(
        "schema_version: 1\nid: huge_fighter\nname: Huge Fighter\nclass: fighter\nlevel: 1\narmor_class: 16\nhit_points: 12\nhit_dice: 1d10\nspeed:\n  walk: 30\nabilities:\n  str: 16\n  dex: 12\n  con: 14\n  int: 10\n  wis: 10\n  cha: 10\nattacks:\n  - name: Greatclub\n    kind: melee\n    damage: 1000000d6\n    damage_type: bludgeoning\n",
        character_schema);
  } catch (const std::exception& ex) {
    huge_attack = std::string(ex.what()).find("huge_fighter") != std::string::npos;
  }
  CHECK(huge_attack);

  bool bad_spell_damage = false;
  try {
    load_spell_yaml(
        "schema_version: 1\nid: srd51.bad_bolt\nname: Bad Bolt\nlevel: 0\nschool: evocation\ncasting_time: 1 action\nrange: 60 feet\ncomponents: V, S\nduration: Instantaneous\ndescription: A bad bolt.\ndamage: banana\ndamage_type: fire\n",
        spell_schema);
  } catch (const std::exception& ex) {
    bad_spell_damage = std::string(ex.what()).find("srd51.bad_bolt") != std::string::npos;
  }
  CHECK(bad_spell_damage);

  bool bad_spell_heal = false;
  try {
    load_spell_yaml(
        "schema_version: 1\nid: srd51.bad_aid\nname: Bad Aid\nlevel: 1\nschool: abjuration\ncasting_time: 1 action\nrange: Touch\ncomponents: V, S\nduration: Instantaneous\ndescription: A bad heal.\nhealing: 1000000d6\n",
        spell_schema);
  } catch (const std::exception& ex) {
    bad_spell_heal = std::string(ex.what()).find("srd51.bad_aid") != std::string::npos;
  }
  CHECK(bad_spell_heal);

  const Spell aid = load_spell_file(root + "/data/srd51/spells/aid.yaml",
                                    root + "/schemas/v1/spell.schema.yaml");
  CHECK_EQ(aid.healing, "5");
}

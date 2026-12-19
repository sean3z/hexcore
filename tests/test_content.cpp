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

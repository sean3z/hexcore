// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/xp.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_encounter() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const std::string schema = root + "/schemas/v1/encounter.schema.yaml";

  const EncounterDef manor = load_encounter_file(
      root + "/tests/fixtures/briarwatch_manor/encounters/manor_entry_hall.yaml", schema);
  CHECK_EQ(manor.id, "hexcore.encounter.manor_entry_hall");
  CHECK_EQ(manor.map_scene, "res://maps/manor_entry_hall.tscn");
  CHECK_EQ(manor.width, 16);
  CHECK_EQ(manor.height, 12);
  CHECK(manor.ambient == AmbientLight::Dim);
  CHECK_EQ(manor.join_radius_feet, 25);
  CHECK_EQ(manor.party.size(), 3u);
  CHECK_EQ(manor.enemies.size(), 2u);
  CHECK_EQ(manor.lights.size(), 4u);
  CHECK_EQ(manor.lights[0].bright_feet, 30);
  CHECK_EQ(manor.lights[1].bright_feet, 20);
  CHECK_EQ(manor.triggers.size(), 2u);
  CHECK_EQ(manor.triggers[0].kind, "notice");
  CHECK_EQ(manor.triggers[1].kind, "region");

  const EncounterDef exploration = load_encounter_file(
      root + "/data/srd51/encounters/sample_exploration.yaml", schema);
  CHECK_EQ(exploration.map_scene, "res://maps/sample_exploration.tscn");
  CHECK_EQ(exploration.lights[0].dim_feet, 20);

  const EncounterDef skirmish = load_encounter_file(
      root + "/data/srd51/encounters/sample_skirmish.yaml", schema);
  CHECK_EQ(skirmish.map_scene, "res://maps/sample_skirmish.tscn");

  CHECK_THROWS(load_encounter_yaml(
      "schema_version: 1\nid: broken\nname: Broken\nmap:\n  width: 4\n  height: 4\nparty: []\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  name: string\n  map: map\n  party: seq\n  enemies: seq\n"));
  CHECK_THROWS(load_encounter_yaml(
      "schema_version: 1\nid: bad\nname: Bad\nmap:\n  width: 4\n  height: 4\nparty:\n  - file: characters/fighter.yaml\n    id: fighter\n    x: 9\n    y: 0\nenemies: []\n",
      schema));
  CHECK_THROWS(load_encounter_yaml(
      "schema_version: 1\nid: bad\nname: Bad\nmap:\n  width: 4\n  height: 4\nparty: []\nenemies: []\ntriggers:\n  - kind: explode\n",
      schema));

  CHECK_EQ(xp_for_challenge("0"), 10);
  CHECK_EQ(xp_for_challenge("1/8"), 25);
  CHECK_EQ(xp_for_challenge("1/4"), 50);
  CHECK_EQ(xp_for_challenge("1/2"), 100);
  CHECK_EQ(xp_for_challenge("1"), 200);
  CHECK_EQ(split_xp(100, 3), 33);
  CHECK_EQ(split_xp(50, 0), 0);

  DiceEngine dice(7);
  Encounter encounter(dice);
  encounter.load_from_data_root(root + "/data", "srd51/encounters/manor_entry_hall.yaml");
  encounter.start_exploration();
  CHECK_EQ(encounter.map_scene(), "res://maps/manor_entry_hall.tscn");
  CHECK_EQ(encounter.join_radius_feet(), 25);
  CHECK(encounter.ambient() == AmbientLight::Dim);
  encounter.set_hp_for_test("skeleton", 0);
  encounter.set_hp_for_test("zombie", 0);
  CHECK_EQ(defeated_enemy_xp(encounter.actors()), 100);
  CHECK_EQ(party_xp_share(encounter.actors()), 33);
}

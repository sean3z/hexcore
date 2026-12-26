// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/immersion.hpp"
#include "hexcore/narrative.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_immersion() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const EncounterDef manor = load_encounter_file(
      root + "/tests/fixtures/briarwatch_manor/encounters/manor_entry_hall.yaml",
      root + "/schemas/v1/encounter.schema.yaml");
  CHECK_EQ(manor.immersion.ambient, "res://assets/audio/ambient_manor.ogg");
  CHECK_EQ(manor.immersion.music, "res://assets/audio/music_manor.ogg");
  CHECK(!manor.immersion.read_aloud.empty());
  CHECK(manor.immersion.camera.enabled);
  CHECK(manor.immersion.camera.skippable);
  CHECK_EQ(manor.immersion.lighting.ambient_color, "#1a1520");
  CHECK(!manor.immersion.lighting.volumetric);

  const EncounterDef den = load_encounter_file(
      root + "/tests/fixtures/goblin_den/encounters/den_mouth.yaml",
      root + "/schemas/v1/encounter.schema.yaml");
  CHECK_EQ(den.immersion.ambient, "res://assets/audio/ambient_den.ogg");
  CHECK(!den.immersion.read_aloud.empty());

  const Creature goblin = load_creature_file(root + "/data/srd51/creatures/goblin.yaml",
                                             root + "/schemas/v1/creature.schema.yaml");
  CHECK_EQ(goblin.portrait, "res://assets/portraits/goblin.png");
  const Character fighter = load_character_file(root + "/data/srd51/characters/fighter.yaml",
                                                root + "/schemas/v1/character.schema.yaml");
  CHECK_EQ(fighter.portrait, "res://assets/portraits/fighter.png");
  const NpcDef pell = load_npc_file(root + "/tests/fixtures/briarwatch_manor/npcs/pell.yaml",
                                    root + "/schemas/v1/npc.schema.yaml",
                                    root + "/schemas/v1/creature.schema.yaml",
                                    root + "/data");
  CHECK_EQ(pell.portrait, "res://assets/portraits/pell.png");

  ImmersionDef base = default_immersion();
  ImmersionDef overlay;
  overlay.read_aloud = "Room text";
  overlay.lighting.ambient_energy = 0.4f;
  overlay.lighting.ambient_energy_set = true;
  const ImmersionDef merged = merge_immersion(base, overlay);
  CHECK_EQ(merged.read_aloud, "Room text");
  CHECK(merged.lighting.ambient_energy > 0.39f);

  CHECK_THROWS(load_encounter_yaml(
      "schema_version: 1\nid: bad\nname: Bad\nmap:\n  width: 4\n  height: 4\nparty:\n  - file: characters/fighter.yaml\n    id: fighter\n    x: 0\n    y: 0\nenemies: []\nimmersion:\n  lighting:\n    fog_density: 9\n",
      root + "/schemas/v1/encounter.schema.yaml"));
  CHECK_THROWS(load_encounter_yaml(
      "schema_version: 1\nid: bad\nname: Bad\nmap:\n  width: 4\n  height: 4\nparty:\n  - file: characters/fighter.yaml\n    id: fighter\n    x: 0\n    y: 0\nenemies: []\nimmersion:\n  ambient: res://assets/audio/missing.mp3\n",
      root + "/schemas/v1/encounter.schema.yaml"));

  DiceEngine dice(11);
  Encounter encounter(dice);
  encounter.load_from_data_root(root + "/data", "srd51/encounters/manor_entry_hall.yaml");
  encounter.start_exploration();
  CHECK_EQ(encounter.immersion().read_aloud.empty(), false);
  const Actor* pell_actor = encounter.find_actor("pell");
  CHECK(pell_actor != nullptr);
  if (pell_actor != nullptr) {
    CHECK_EQ(pell_actor->portrait, "res://assets/portraits/pell.png");
  }
  Intent search;
  search.type = IntentType::Search;
  search.actor_id = "fighter";
  search.player_id = "player-1";
  const auto log_before = dice.log().size();
  encounter.submit(search);
  CHECK(dice.log().size() >= log_before);

  DiceEngine campaign_dice(11);
  Encounter campaign_encounter(campaign_dice);
  CampaignSession campaign(campaign_dice, campaign_encounter);
  campaign.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK(!campaign.current_immersion().read_aloud.empty());
  CHECK_EQ(campaign.current_immersion().ambient, "res://assets/audio/ambient_manor.ogg");
}

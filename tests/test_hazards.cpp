// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_hazards() {
  using namespace hexcore;
  const std::string root = HEXCORE_SOURCE_DIR;

  const Creature steward = load_creature_file(
      root + "/data/srd51/creatures/briar_steward.yaml",
      root + "/schemas/v1/creature.schema.yaml");
  CHECK_EQ(steward.legendary.count, 2);
  CHECK(steward.legendary.options.size() >= 3u);

  DiceEngine dice(21);
  Encounter gallery(dice);
  gallery.load_from_data_root(root + "/data", "srd51/encounters/manor_west_gallery.yaml");
  gallery.start_exploration();
  gallery.setup_single_player("player-1", "fighter");
  CHECK(!gallery.traps().empty());
  Actor* fighter = gallery.find_actor("fighter");
  CHECK(fighter != nullptr);
  fighter->position = GridPos{7, 4};
  sync_world_from_grid(*fighter);
  const int hp_before = fighter->hp;
  gallery.advance_exploration(0.05);
  CHECK(gallery.traps().front().triggered);
  CHECK(fighter->hp <= hp_before);

  DiceEngine dice_search(7);
  Encounter search_room(dice_search);
  search_room.load_from_data_root(root + "/data", "srd51/encounters/manor_west_gallery.yaml");
  search_room.start_exploration();
  search_room.setup_single_player("player-1", "cleric");
  Actor* cleric = search_room.find_actor("cleric");
  CHECK(cleric != nullptr);
  cleric->position = GridPos{7, 5};
  sync_world_from_grid(*cleric);
  Intent search;
  search.type = IntentType::Search;
  search.actor_id = "cleric";
  CHECK(search_room.submit(search).ok);
  bool detected = false;
  for (int i = 0; i < 8 && !detected; ++i) {
    detected = search_room.traps().front().detected;
    if (!detected) {
      search_room.submit(search);
    }
  }
  CHECK(detected);
  if (detected && !search_room.traps().front().triggered) {
    Intent disarm;
    disarm.type = IntentType::DisarmTrap;
    disarm.actor_id = "cleric";
    disarm.target_id = "gallery-pit";
    CHECK(search_room.submit(disarm).ok);
  }

  DiceEngine dice_door(3);
  Encounter chapel(dice_door);
  CampaignSession session(dice_door, chapel);
  session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  // Hidden doors start unrevealed.
  bool hidden_found = false;
  for (const CampaignDoor& door : session.campaign().doors) {
    if (door.id == "chapel_to_crypt") {
      hidden_found = door.hidden;
      CHECK_EQ(door.perception_dc, 13);
    }
  }
  CHECK(hidden_found);
  CHECK(session.door_states().at("chapel_to_crypt").revealed == false);

  DiceEngine boss_dice(11);
  Encounter sanctum(boss_dice);
  sanctum.load_from_data_root(root + "/data", "srd51/encounters/manor_sanctum.yaml");
  sanctum.start();
  sanctum.set_prompt_reactions(false);
  Actor* boss = sanctum.find_actor("steward");
  CHECK(boss != nullptr);
  CHECK_EQ(boss->legendary_max, 2);
  CHECK_EQ(boss->legendary_remaining, 2);
  int guard = 0;
  bool saw_legendary = false;
  while (!sanctum.finished() && guard < 40) {
    const Actor* current = sanctum.current_actor();
    if (current != nullptr && current->side == Side::Party) {
      Intent end;
      end.type = IntentType::EndTurn;
      end.actor_id = current->id;
      sanctum.submit(end);
    } else {
      sanctum.run_ai_if_needed();
    }
    for (const CombatLogLine& line : sanctum.combat_log()) {
      if (line.text.find("legendary action") != std::string::npos) {
        saw_legendary = true;
      }
    }
    ++guard;
  }
  CHECK(saw_legendary);
}

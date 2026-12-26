// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/sounds.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_doors() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const EncounterDef upstairs = load_encounter_file(
      root + "/tests/fixtures/inn_upstairs/encounters/mothwick_inn_upstairs.yaml",
      root + "/schemas/v1/encounter.schema.yaml");
  CHECK_EQ(upstairs.doors.size(), 4u);
  CHECK(upstairs.doors[2].closed);
  CHECK_EQ(upstairs.doors[2].id, "guest_sw");
  CHECK(!upstairs.doors[2].on_open.empty());
  CHECK_EQ(upstairs.doors[2].on_open[0].type, "start_dialogue");
  CHECK_EQ(upstairs.doors[2].on_open[0].key, "ulric");

  set_active_campaign_pack(root + "/tests/fixtures/inn_upstairs");
  mount_campaign_pack(root, root + "/tests/fixtures/inn_upstairs");
  DiceEngine dice(11);
  Encounter encounter(dice);
  encounter.load_from_data_root(root + "/data",
                                "srd51/encounters/mothwick_inn_upstairs.yaml");
  encounter.start_exploration();
  encounter.setup_single_player("player-1", "fighter");

  CHECK(encounter.map().is_blocked(GridPos{3, 7}));
  CHECK(encounter.cell_hidden_by_closed_door(GridPos{3, 8}));
  CHECK(!encounter.cell_hidden_by_closed_door(GridPos{8, 6}));
  const Actor* guest = encounter.find_actor("ulric");
  CHECK(guest != nullptr);
  CHECK(encounter.actor_hidden_by_closed_door(*guest));
  CHECK(!encounter.party_can_see_actor(*guest));
  CHECK(encounter.party_fog_at(GridPos{3, 8}) == FogState::Unseen);

  Actor* fighter = encounter.find_actor("fighter");
  CHECK(fighter != nullptr);
  fighter->position = GridPos{3, 6};
  fighter->world = cell_center_feet(fighter->position);

  Intent open;
  open.type = IntentType::OpenDoor;
  open.actor_id = "fighter";
  open.action_id = "guest_sw";
  open.player_id = "player-1";
  const IntentResult opened = encounter.submit(open);
  CHECK(opened.ok);
  CHECK(!encounter.map().is_blocked(GridPos{3, 7}));
  CHECK(!encounter.cell_hidden_by_closed_door(GridPos{3, 8}));
  guest = encounter.find_actor("ulric");
  CHECK(guest != nullptr);
  CHECK(!encounter.actor_hidden_by_closed_door(*guest));
  CHECK(encounter.dialogue().active);
  CHECK(encounter.dialogue().text.find("Get out") != std::string::npos);
  bool heard_open = false;
  for (const GameplayEvent& event : encounter.gameplay_events()) {
    if (event.key == "door_open" && event.source_id == "guest_sw") {
      heard_open = true;
    }
  }
  CHECK(heard_open);
  CHECK(encounter.close_area_door("guest_sw", fighter));
  CHECK(encounter.map().is_blocked(GridPos{3, 7}));
  CHECK(!encounter.cell_hidden_by_closed_door(GridPos{3, 8}));
  bool heard_close = false;
  for (const GameplayEvent& event : encounter.gameplay_events()) {
    if (event.key == "door_close" && event.source_id == "guest_sw") {
      heard_close = true;
    }
  }
  CHECK(heard_close);

  Intent apologize;
  apologize.type = IntentType::ChooseDialogue;
  apologize.actor_id = "fighter";
  apologize.action_id = "apologize";
  apologize.player_id = "player-1";
  CHECK(encounter.submit(apologize).ok);
  if (encounter.dialogue().active) {
    Intent end;
    end.type = IntentType::EndDialogue;
    end.actor_id = "fighter";
    end.player_id = "player-1";
    encounter.submit(end);
  }
  guest = encounter.find_actor("ulric");
  CHECK(guest != nullptr);
  CHECK(guest->side != Side::Enemy);

  CHECK(encounter.open_area_door("guest_nw", fighter));
  CHECK(!encounter.cell_hidden_by_closed_door(GridPos{2, 2}));
  CHECK(encounter.capture_area_doors().size() == 4u);
}

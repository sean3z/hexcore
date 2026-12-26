// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/actor.hpp"
#include "hexcore/areas.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/signals.hpp"

#include <string>
#include <vector>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_areas() {
  using namespace hexcore;

  live_areas().clear();
  AreaRecord hall;
  hall.id = "great_hall";
  hall.kind = "area";
  hall.min_x = 0;
  hall.min_z = 0;
  hall.max_x = 20;
  hall.max_z = 15;
  live_areas().register_node(hall);
  CHECK(live_areas().find("great_hall") != nullptr);
  CHECK_EQ(live_areas().list().size(), 1u);

  std::vector<std::string> seen;
  const int listener = runtime_signals().subscribe([&](const RuntimeSignal& signal) {
    seen.push_back(signal.name + ":" + signal.subject);
  });
  live_areas().fire_trigger("ambush", "in_place");
  live_areas().set_door_open("oak", true);
  live_areas().set_door_open("oak", false);
  live_areas().request_transition("east_gate", "courtyard");
  runtime_signals().unsubscribe(listener);
  CHECK(seen.size() >= 4);
  CHECK_EQ(seen[0], "areas.trigger_fired:ambush");
  CHECK_EQ(seen[1], "areas.door_opened:oak");
  CHECK_EQ(seen[2], "areas.door_closed:oak");
  CHECK_EQ(seen[3], "areas.transition_requested:east_gate");

  const GridMap grid = derive_combat_grid(0, 0, 20, 15);
  CHECK_EQ(grid.width, 4);
  CHECK_EQ(grid.height, 3);
  const GridPos snapped = snap_feet_to_cell(12.4f, 7.1f);
  CHECK_EQ(snapped.x, 2);
  CHECK_EQ(snapped.y, 1);

  const std::string root = HEXCORE_SOURCE_DIR;
  const EncounterDef yaml_room = load_encounter_file(
      root + "/tests/fixtures/briarwatch_manor/encounters/manor_entry_hall.yaml",
      root + "/schemas/v1/encounter.schema.yaml");
  CHECK_EQ(yaml_room.id.empty(), false);

  DiceEngine dice(11);
  Encounter encounter(dice);
  encounter.load_from_data_root(root + "/data", "srd51/encounters/sample_exploration.yaml");
  encounter.start_exploration();
  encounter.setup_single_player("player-1", "fighter");
  encounter.set_world_for_test("fighter", WorldPos{100.0f, 60.0f});
  encounter.set_world_for_test("goblin-1", WorldPos{105.0f, 60.0f});
  encounter.set_world_for_test("cleric", WorldPos{100.0f, 55.0f});
  Actor* fighter = encounter.find_actor("fighter");
  CHECK(fighter != nullptr);
  std::string far_id;
  if (const Actor* wizard = encounter.find_actor("wizard")) {
    far_id = wizard->id;
    encounter.set_world_for_test(far_id, WorldPos{5.0f, 5.0f});
    encounter.find_actor(far_id)->control.kind = ControlKind::Player;
    encounter.find_actor(far_id)->control.player_id = "player-2";
  }
  encounter.start_in_place_combat("ambush", 30);
  CHECK(encounter.combat_active());
  CHECK(encounter.find_actor("fighter")->in_combat);
  if (!far_id.empty()) {
    CHECK(!encounter.find_actor(far_id)->in_combat);
    encounter.set_world_for_test(far_id, encounter.find_actor("fighter")->world);
    encounter.start_in_place_combat("step-in", 30);
    CHECK(encounter.find_actor(far_id)->in_combat);
    CHECK(encounter.find_actor(far_id)->joins_on_round > encounter.round());
  }
  encounter.apply_combat_grid(grid);
  CHECK(encounter.find_actor("fighter")->position.x >= 0);

  live_areas().clear();
}

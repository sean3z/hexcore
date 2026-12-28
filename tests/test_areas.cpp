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

  // Seamless regions: chunk streaming, sub-areas, interior roof cutaway, and formations.
  auto chunks = active_chunks_around(85.0f, 165.0f, 80.0f, 1);
  CHECK_EQ(chunks.size(), static_cast<std::size_t>(9));
  CHECK_EQ(chunks[4].cx, 1);
  CHECK_EQ(chunks[4].cz, 2);

  DiceEngine dice_r(21);
  Encounter reg(dice_r);
  reg.load_from_data_root(std::string(HEXCORE_SOURCE_DIR) + "/data");
  reg.start_exploration();
  reg.set_formation("column");
  CHECK_EQ(reg.formation(), std::string("column"));
  reg.set_formation("wedge");

  std::vector<std::string> seen_signals;
  int sub_id = runtime_signals().subscribe([&](const RuntimeSignal& sig) {
    seen_signals.push_back(sig.name + ":" + sig.subject + ":" + sig.detail);
  });

  SubAreaDef square;
  square.id = "village_square";
  square.name = "Mothwick Square";
  square.min_x = 0.0f;
  square.min_z = 0.0f;
  square.max_x = 80.0f;
  square.max_z = 80.0f;
  square.interior = false;
  reg.register_sub_area(square);

  SubAreaDef tavern;
  tavern.id = "mothwick_inn";
  tavern.name = "The Hearth & Lantern";
  tavern.min_x = 20.0f;
  tavern.min_z = 20.0f;
  tavern.max_x = 40.0f;
  tavern.max_z = 40.0f;
  tavern.interior = true;
  tavern.roof_group = "Roof_Tavern";
  reg.register_sub_area(tavern);

  Actor* leader = reg.find_actor(reg.leader_id());
  CHECK(leader != nullptr);
  leader->world = WorldPos{10.0f, 10.0f};
  reg.evaluate_sub_areas();
  CHECK_EQ(reg.current_sub_area_id(), std::string("village_square"));
  CHECK(!reg.in_interior());
  CHECK(reg.active_roof_groups().empty());

  // Walk inside the tavern interior: nested volume takes precedence & roof group activates.
  leader->world = WorldPos{30.0f, 30.0f};
  reg.evaluate_sub_areas();
  CHECK_EQ(reg.current_sub_area_id(), std::string("mothwick_inn"));
  CHECK(reg.in_interior());
  CHECK_EQ(reg.active_roof_groups().size(), static_cast<std::size_t>(1));
  CHECK_EQ(reg.active_roof_groups()[0], std::string("Roof_Tavern"));

  // Walk back out: roof group clears.
  leader->world = WorldPos{10.0f, 10.0f};
  reg.evaluate_sub_areas();
  CHECK_EQ(reg.current_sub_area_id(), std::string("village_square"));
  CHECK(!reg.in_interior());
  CHECK(reg.active_roof_groups().empty());
  CHECK(!seen_signals.empty());

  runtime_signals().unsubscribe(sub_id);
}

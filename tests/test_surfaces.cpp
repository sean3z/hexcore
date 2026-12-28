// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/surface.hpp"

#include <string>
#include <vector>

using namespace hexcore;

void test_surfaces() {
  const std::string schema = std::string(HEXCORE_SOURCE_DIR) + "/schemas/v1/surface.schema.yaml";
  const std::string dir = std::string(HEXCORE_SOURCE_DIR) + "/data/srd51/surfaces";
  auto defs = load_surfaces_dir(dir, schema);
  CHECK(defs.count("grease") == 1);
  CHECK(defs.count("fire") == 1);
  CHECK(defs.count("water") == 1);
  CHECK(defs.count("ice") == 1);
  CHECK(defs.count("poison_cloud") == 1);
  CHECK(defs.count("steam") == 1);

  GridMap map;
  map.width = 10;
  map.height = 10;
  map.blocked.assign(100, 0);
  map.difficult.assign(100, 0);

  SurfaceLayer layer;
  layer.set_definitions(defs);

  // Fire ignites connected grease patch into fire + produces burst damage entries.
  auto r1 = layer.apply_surface(map, "grease", {{2, 2}, {3, 2}, {4, 2}}, 10, 12, "wizard");
  CHECK(r1.created.size() == 3);
  CHECK(layer.is_difficult({2, 2}));

  auto r2 = layer.apply_surface(map, "fire", {{2, 2}}, 3, 12, "wizard");
  CHECK(r2.changed.size() == 3);
  CHECK(r2.bursts.size() == 3);
  CHECK_EQ(layer.at({4, 2})->surface_id, std::string("fire"));

  // Water douses fire into steam.
  auto r3 = layer.apply_surface(map, "water", {{2, 2}}, 10, 12, "cleric");
  CHECK(r3.changed.size() == 1);
  CHECK_EQ(layer.at({2, 2})->surface_id, std::string("steam"));
  CHECK(layer.is_obscured({2, 2}));

  // Fire melts connected ice into water; ice freezes connected water into ice.
  layer.apply_surface(map, "water", {{6, 6}, {7, 6}}, 10, 12, "cleric");
  auto r4 = layer.apply_surface(map, "ice", {{6, 6}}, 5, 12, "wizard");
  CHECK(r4.changed.size() == 2);
  CHECK_EQ(layer.at({7, 6})->surface_id, std::string("ice"));
  CHECK(layer.is_difficult({7, 6}));

  auto r5 = layer.apply_surface(map, "fire", {{6, 6}}, 3, 12, "wizard");
  CHECK(r5.changed.size() == 2);
  CHECK_EQ(layer.at({7, 6})->surface_id, std::string("water"));

  // Duration ticks down and expires.
  layer.clear();
  layer.apply_surface(map, "fire", {{1, 1}}, 1, 12, "wizard");
  CHECK(layer.at({1, 1}) != nullptr);
  auto expired = layer.tick_round();
  CHECK(expired.size() == 1);
  CHECK(layer.at({1, 1}) == nullptr);

  // Encounter integration: fire surface damages actor and grease ignition deals burst damage.
  DiceEngine dice(17);
  Encounter enc(dice);
  enc.load_from_data_root(std::string(HEXCORE_SOURCE_DIR) + "/data");
  enc.start();
  Actor* gob = enc.find_actor("goblin-1");
  CHECK(gob != nullptr);
  gob->position = GridPos{4, 4};
  const int hp_before = gob->hp;
  enc.create_surface("grease", {{4, 4}, {5, 4}}, 10, 12, "wizard");
  CHECK(enc.surfaces().at({4, 4}) != nullptr);
  CHECK(enc.map().is_difficult({4, 4}));
  enc.create_surface("fire", {{5, 4}}, 3, 12, "wizard");
  CHECK_EQ(enc.surfaces().at({4, 4})->surface_id, std::string("fire"));
  CHECK(gob->hp < hp_before);
}

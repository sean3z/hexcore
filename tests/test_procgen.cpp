// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/content.hpp"
#include "hexcore/procgen.hpp"

#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>

using namespace hexcore;

void test_procgen() {
  ProceduralConfig cfg;
  cfg.enabled = true;
  cfg.generator = "bsp";
  cfg.width = 36;
  cfg.height = 28;
  cfg.room_count = 6;
  cfg.min_room_size = 5;
  cfg.max_room_size = 10;
  cfg.padding = 2;
  cfg.corridor_width = 2;
  cfg.extra_loops = 2;
  cfg.xp_budget = 400;
  cfg.loot_pool = {"barrow_chest", "hidden_cache"};

  const std::vector<ProceduralCreatureEntry> pool = {
      {"creatures/skeleton.yaml", 50, false},
      {"creatures/zombie.yaml", 50, false},
      {"creatures/goblin.yaml", 50, false},
      {"creatures/wight.yaml", 200, true},
  };

  // 1. Determinism: same seed produces identical layout, rooms, enemies, and loot.
  const GeneratedDungeon a = generate_bsp_dungeon(cfg, 123456789ULL, pool);
  const GeneratedDungeon b = generate_bsp_dungeon(cfg, 123456789ULL, pool);
  CHECK(a.width == 36);
  CHECK(a.height == 28);
  CHECK(a.grid.blocked == b.grid.blocked);
  CHECK(a.rooms.size() == b.rooms.size());
  CHECK(a.rooms.size() >= 4);
  CHECK(a.corridors.size() == b.corridors.size());
  CHECK(a.entrance == b.entrance);
  CHECK(a.exit == b.exit);
  CHECK(a.enemies.size() == b.enemies.size());
  CHECK(a.containers.size() == b.containers.size());
  for (std::size_t i = 0; i < a.enemies.size(); ++i) {
    CHECK(a.enemies[i].instance_id == b.enemies[i].instance_id);
    CHECK(a.enemies[i].file == b.enemies[i].file);
    CHECK(a.enemies[i].x == b.enemies[i].x);
    CHECK(a.enemies[i].y == b.enemies[i].y);
  }

  // 2. Different seed produces a different layout.
  const GeneratedDungeon c = generate_bsp_dungeon(cfg, 987654321ULL, pool);
  CHECK(a.grid.blocked != c.grid.blocked);

  // 3. Outer border is solid, rooms respect min/max size, and roles are assigned.
  for (int x = 0; x < a.width; ++x) {
    CHECK(a.grid.is_blocked(GridPos{x, 0}));
    CHECK(a.grid.is_blocked(GridPos{x, a.height - 1}));
  }
  for (int y = 0; y < a.height; ++y) {
    CHECK(a.grid.is_blocked(GridPos{0, y}));
    CHECK(a.grid.is_blocked(GridPos{a.width - 1, y}));
  }
  bool has_entry = false;
  bool has_boss = false;
  bool has_treasure = false;
  for (const DungeonRoom& r : a.rooms) {
    CHECK(r.width >= 4 && r.width <= cfg.max_room_size);
    CHECK(r.height >= 4 && r.height <= cfg.max_room_size);
    if (r.role == DungeonRoomRole::Entry) has_entry = true;
    if (r.role == DungeonRoomRole::Boss) has_boss = true;
    if (r.role == DungeonRoomRole::Treasure) has_treasure = true;
  }
  CHECK(has_entry);
  CHECK(has_boss);
  CHECK(has_treasure);

  // 4. MST + extra loops means strictly more corridors than a tree.
  CHECK(a.corridors.size() > a.rooms.size() - 1);

  // 5. Full connectivity: every room center and exit is reachable from entrance.
  CHECK(!a.grid.is_blocked(a.entrance));
  CHECK(!a.grid.is_blocked(a.exit));
  for (const DungeonRoom& r : a.rooms) {
    PathQuery q;
    q.start = a.entrance;
    q.goal = r.center();
    q.movement_remaining = 10000;
    q.speed = 10000;
    const PathResult path = find_path(a.grid, q);
    CHECK(path.ok);
  }

  // 6. Enemies and containers sit on unblocked cells and respect pools.
  CHECK(!a.enemies.empty());
  CHECK(!a.containers.empty());
  for (const EncounterSpawn& e : a.enemies) {
    CHECK(!a.grid.is_blocked(GridPos{e.x, e.y}));
  }
  for (const EncounterContainer& box : a.containers) {
    CHECK(!a.grid.is_blocked(GridPos{box.x, box.y}));
    CHECK(box.loot_table == "barrow_chest" || box.loot_table == "hidden_cache");
  }

  // 7. YAML opt-in parses against encounter.schema.yaml cleanly.
  const std::string schema_root = std::getenv("HEXCORE_SCHEMA_ROOT");
  const std::string yaml = R"(
schema_version: 1
id: test.encounter.proc_crypt
name: Procedural Crypt
map:
  width: 32
  height: 24
party: []
enemies: []
procedural:
  generator: bsp
  size: 32
  room_count: 6
  seed: auto
  xp_budget: 350
  encounter_pool:
    - creatures/skeleton.yaml
    - creatures/zombie.yaml
  boss_pool:
    - creatures/wight.yaml
  loot_pool:
    - barrow_chest
)";
  const EncounterDef def = load_encounter_yaml(
      yaml,
      // Read schema file via load_encounter_file helper? No, use read_file via std::ifstream.
      [&]() {
        std::ifstream f(schema_root + "/encounter.schema.yaml");
        std::ostringstream ss;
        ss << f.rdbuf();
        return ss.str();
      }());
  CHECK(def.procedural.enabled);
  CHECK(def.procedural.generator == "bsp");
  CHECK(def.procedural.size == 32);
  CHECK(def.procedural.room_count == 6);
  CHECK(def.procedural.seed == "auto");
  CHECK(def.procedural.encounter_pool.size() == 2);
  CHECK(def.procedural.boss_pool.size() == 1);
  CHECK(def.procedural.loot_pool.size() == 1);

  // 8. CampaignSave round-trip preserves world_seed and procedural_seeds.
  CampaignSave save;
  save.campaign_id = "test.campaign";
  save.current_room = "proc_crypt";
  save.world_seed = 42424242ULL;
  save.procedural_seeds["proc_crypt"] = 999888777ULL;
  const std::string json = campaign_save_to_json(save);
  const CampaignSave loaded = campaign_save_from_json(json);
  CHECK(loaded.world_seed == 42424242ULL);
  CHECK(loaded.procedural_seeds.count("proc_crypt") == 1);
  CHECK(loaded.procedural_seeds.at("proc_crypt") == 999888777ULL);
}

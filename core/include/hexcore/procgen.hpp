// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/grid.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hexcore {

struct EncounterDef;
struct EncounterSpawn;
struct EncounterContainer;
struct EncounterLight;
struct SubAreaDef;

enum class DungeonRoomRole {
  Entry,
  Combat,
  Treasure,
  Rest,
  Boss,
};

std::string dungeon_room_role_name(DungeonRoomRole role);

struct ProceduralConfig {
  bool enabled = false;
  std::string generator;  // "bsp"
  int width = 0;          // 5 ft grid cells; 0 falls back to size or map.width
  int height = 0;         // 5 ft grid cells; 0 falls back to size or map.height
  int size = 0;           // square shorthand when width/height are omitted
  int room_count = 6;
  int min_room_size = 5;
  int max_room_size = 11;
  int padding = 2;
  int corridor_width = 2;
  int extra_loops = 2;
  std::string seed = "auto";
  int xp_budget = 400;
  std::vector<std::string> encounter_pool;
  std::vector<std::string> boss_pool;
  std::vector<std::string> loot_pool;
};

struct DungeonRoom {
  int id = 0;
  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;
  DungeonRoomRole role = DungeonRoomRole::Combat;
  std::string name;

  GridPos center() const { return GridPos{x + width / 2, y + height / 2}; }
  bool contains(GridPos pos) const {
    return pos.x >= x && pos.x < x + width && pos.y >= y && pos.y < y + height;
  }
};

struct DungeonCorridor {
  int from_room = -1;
  int to_room = -1;
  bool is_loop = false;
  std::vector<GridPos> cells;
};

struct ProceduralCreatureEntry {
  std::string file;  // relative to srd51/, e.g. "creatures/skeleton.yaml"
  int xp = 50;
  bool boss_candidate = false;
};

struct GeneratedDungeon {
  std::uint64_t seed = 0;
  int width = 0;
  int height = 0;
  GridMap grid;
  std::vector<DungeonRoom> rooms;
  std::vector<DungeonCorridor> corridors;
  GridPos entrance{1, 1};
  GridPos exit{1, 1};
  std::vector<std::pair<int, int>> return_door_cells;
  std::vector<GridPos> doorways;
  std::vector<EncounterSpawn> enemies;
  std::vector<EncounterContainer> containers;
  std::vector<EncounterLight> lights;
  std::vector<SubAreaDef> sub_areas;
};

// Deterministic seed mixing so each procedural room in a campaign gets its own
// reproducible layout from the campaign's world seed.
std::uint64_t derive_procedural_seed(std::uint64_t world_seed, std::string_view room_id);

// Resolves config.seed ("auto" or explicit uint64) into a concrete seed.
std::uint64_t resolve_procedural_seed(const ProceduralConfig& config,
                                      std::uint64_t world_seed,
                                      std::string_view room_id);

// Seeded BSP dungeon generator operating on the 5 ft core grid.
GeneratedDungeon generate_bsp_dungeon(
    const ProceduralConfig& config,
    std::uint64_t seed,
    const std::vector<ProceduralCreatureEntry>& creature_pool = {});

// Populates an EncounterDef's map, enemies, containers, lights, and sub-areas
// from a generated dungeon.
void apply_generated_dungeon(EncounterDef& def, const GeneratedDungeon& dungeon);

}  // namespace hexcore

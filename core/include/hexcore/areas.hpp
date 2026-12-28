// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/grid.hpp"

#include <string>
#include <utility>
#include <vector>

namespace hexcore {

struct AreaRecord {
  std::string id;
  std::string kind;
  float min_x = 0;
  float min_z = 0;
  float max_x = 0;
  float max_z = 0;
  bool open = false;
  std::string target;
};

class AreaRegistry {
 public:
  void clear();
  void register_node(const AreaRecord& record);
  void unregister_node(const std::string& id);
  const AreaRecord* find(const std::string& id) const;
  std::vector<AreaRecord> list() const;

  void fire_trigger(const std::string& id, const std::string& detail = {});
  void set_door_open(const std::string& id, bool open);
  void request_transition(const std::string& link_id, const std::string& target_area);

 private:
  std::vector<AreaRecord> nodes_;
};

AreaRegistry& live_areas();

// 5 ft grid covering [min, max] in feet. Navmesh samples, when present, mark
// cells whose centers fall outside every sample as blocked.
GridMap derive_combat_grid(float min_x, float min_z, float max_x, float max_z,
                           const std::vector<std::pair<float, float>>& walkable_samples = {});

GridPos snap_feet_to_cell(float x_feet, float z_feet);

struct ChunkCoord {
  int cx = 0;
  int cz = 0;
  float min_x = 0.0f;
  float min_z = 0.0f;
  float max_x = 0.0f;
  float max_z = 0.0f;
};

std::vector<ChunkCoord> active_chunks_around(float x_feet, float z_feet,
                                             float chunk_size_feet = 80.0f,
                                             int radius_chunks = 1);

}  // namespace hexcore

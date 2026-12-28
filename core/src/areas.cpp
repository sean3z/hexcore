// SPDX-License-Identifier: Apache-2.0
#include "hexcore/areas.hpp"

#include "hexcore/signals.hpp"

#include <algorithm>
#include <cmath>

namespace hexcore {

void AreaRegistry::clear() { nodes_.clear(); }

void AreaRegistry::register_node(const AreaRecord& record) {
  unregister_node(record.id);
  nodes_.push_back(record);
}

void AreaRegistry::unregister_node(const std::string& id) {
  nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(),
                              [&](const AreaRecord& node) { return node.id == id; }),
               nodes_.end());
}

const AreaRecord* AreaRegistry::find(const std::string& id) const {
  for (const AreaRecord& node : nodes_) {
    if (node.id == id) {
      return &node;
    }
  }
  return nullptr;
}

std::vector<AreaRecord> AreaRegistry::list() const { return nodes_; }

void AreaRegistry::fire_trigger(const std::string& id, const std::string& detail) {
  emit_runtime_signal("areas.trigger_fired", id, detail);
}

void AreaRegistry::set_door_open(const std::string& id, bool open) {
  if (AreaRecord* node = const_cast<AreaRecord*>(find(id))) {
    node->open = open;
  }
  emit_runtime_signal(open ? "areas.door_opened" : "areas.door_closed", id);
}

void AreaRegistry::request_transition(const std::string& link_id, const std::string& target_area) {
  emit_runtime_signal("areas.transition_requested", link_id, target_area);
}

AreaRegistry& live_areas() {
  static AreaRegistry registry;
  return registry;
}

GridMap derive_combat_grid(float min_x, float min_z, float max_x, float max_z,
                           const std::vector<std::pair<float, float>>& walkable_samples) {
  if (max_x < min_x) {
    std::swap(min_x, max_x);
  }
  if (max_z < min_z) {
    std::swap(min_z, max_z);
  }
  GridMap map;
  map.width = std::max(1, static_cast<int>(std::ceil((max_x - min_x) / kFeetPerSquare)));
  map.height = std::max(1, static_cast<int>(std::ceil((max_z - min_z) / kFeetPerSquare)));
  map.blocked.assign(static_cast<std::size_t>(map.width * map.height), 0);
  map.difficult.assign(static_cast<std::size_t>(map.width * map.height), 0);
  if (walkable_samples.empty()) {
    return map;
  }
  for (int y = 0; y < map.height; ++y) {
    for (int x = 0; x < map.width; ++x) {
      const float cx = min_x + (static_cast<float>(x) + 0.5f) * kFeetPerSquare;
      const float cz = min_z + (static_cast<float>(y) + 0.5f) * kFeetPerSquare;
      bool walkable = false;
      for (const auto& sample : walkable_samples) {
        const float dx = sample.first - cx;
        const float dz = sample.second - cz;
        if (dx * dx + dz * dz <= (kFeetPerSquare * 0.75f) * (kFeetPerSquare * 0.75f)) {
          walkable = true;
          break;
        }
      }
      map.set_blocked({x, y}, !walkable);
    }
  }
  return map;
}

GridPos snap_feet_to_cell(float x_feet, float z_feet) {
  return GridPos{static_cast<int>(std::floor(x_feet / kFeetPerSquare)),
                 static_cast<int>(std::floor(z_feet / kFeetPerSquare))};
}

std::vector<ChunkCoord> active_chunks_around(float x_feet, float z_feet,
                                             float chunk_size_feet,
                                             int radius_chunks) {
  const float size = chunk_size_feet > 5.0f ? chunk_size_feet : 80.0f;
  const int rad = std::clamp(radius_chunks, 0, 8);
  const int base_x = static_cast<int>(std::floor(x_feet / size));
  const int base_z = static_cast<int>(std::floor(z_feet / size));
  std::vector<ChunkCoord> out;
  out.reserve(static_cast<std::size_t>((2 * rad + 1) * (2 * rad + 1)));
  for (int dz = -rad; dz <= rad; ++dz) {
    for (int dx = -rad; dx <= rad; ++dx) {
      ChunkCoord c;
      c.cx = base_x + dx;
      c.cz = base_z + dz;
      c.min_x = static_cast<float>(c.cx) * size;
      c.min_z = static_cast<float>(c.cz) * size;
      c.max_x = c.min_x + size;
      c.max_z = c.min_z + size;
      out.push_back(c);
    }
  }
  return out;
}

}  // namespace hexcore

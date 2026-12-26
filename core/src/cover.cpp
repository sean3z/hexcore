// SPDX-License-Identifier: Apache-2.0
#include "hexcore/cover.hpp"

#include "hexcore/error.hpp"
#include "hexcore/vision.hpp"

#include <algorithm>
#include <cmath>

namespace hexcore {
namespace {

bool ray_blocked(const GridMap& map, WorldPos from, WorldPos to, GridPos ignore_a,
                 GridPos ignore_b) {
  const GridPos start = feet_to_cell(from);
  const GridPos end = feet_to_cell(to);
  if (!map.in_bounds(start) || !map.in_bounds(end)) {
    return true;
  }
  const float dx = to.x - from.x;
  const float dy = to.y - from.y;
  const int steps =
      std::max(1, static_cast<int>(std::ceil(std::max(std::fabs(dx), std::fabs(dy)) * 2.0f)));
  for (int i = 1; i < steps; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(steps);
    const WorldPos point{from.x + dx * t, from.y + dy * t};
    const GridPos cell = feet_to_cell(point);
    if (cell == ignore_a || cell == ignore_b || cell == start || cell == end) {
      continue;
    }
    if (map.is_blocked(cell)) {
      return true;
    }
  }
  return false;
}

}  // namespace

const char* cover_name(Cover cover) {
  switch (cover) {
    case Cover::None:
      return "none";
    case Cover::Half:
      return "half";
    case Cover::ThreeQuarters:
      return "three_quarters";
    case Cover::Total:
      return "total";
  }
  throw Error("unknown cover");
}

int cover_ac_bonus(Cover cover) {
  switch (cover) {
    case Cover::Half:
      return 2;
    case Cover::ThreeQuarters:
      return 5;
    case Cover::Total:
    case Cover::None:
      return 0;
  }
  return 0;
}

int cover_save_bonus(Cover cover) { return cover_ac_bonus(cover); }

Cover cover_from_obstacles(const GridMap& map, GridPos attacker, GridPos target) {
  if (attacker == target) {
    return Cover::None;
  }
  const WorldPos origin = cell_center_feet(attacker);
  const float left = static_cast<float>(target.x) * static_cast<float>(kFeetPerSquare);
  const float right = left + static_cast<float>(kFeetPerSquare);
  const float top = static_cast<float>(target.y) * static_cast<float>(kFeetPerSquare);
  const float bottom = top + static_cast<float>(kFeetPerSquare);
  const WorldPos corners[4] = {
      WorldPos{left + 0.05f, top + 0.05f},
      WorldPos{right - 0.05f, top + 0.05f},
      WorldPos{left + 0.05f, bottom - 0.05f},
      WorldPos{right - 0.05f, bottom - 0.05f},
  };
  int blocked = 0;
  for (const WorldPos& corner : corners) {
    if (ray_blocked(map, origin, corner, attacker, target)) {
      ++blocked;
    }
  }
  if (blocked >= 4) {
    return Cover::Total;
  }
  if (blocked == 3) {
    return Cover::ThreeQuarters;
  }
  if (blocked >= 1) {
    return Cover::Half;
  }
  if (!line_of_sight_cells(map, attacker, target)) {
    return Cover::Total;
  }
  return Cover::None;
}

}  // namespace hexcore

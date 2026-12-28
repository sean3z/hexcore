// SPDX-License-Identifier: Apache-2.0
#include "hexcore/world.hpp"

#include <algorithm>
#include <cmath>

namespace hexcore {
namespace {

bool contains_cell(const std::vector<GridPos>& cells, GridPos pos) {
  return std::find(cells.begin(), cells.end(), pos) != cells.end();
}

bool walkable_with_clearance(const GridMap& map, WorldPos pos, float radius) {
  if (!walkable_feet(map, pos)) {
    return false;
  }
  const float offsets[4][2] = {{radius, 0.0f}, {-radius, 0.0f}, {0.0f, radius}, {0.0f, -radius}};
  for (const auto& off : offsets) {
    if (!walkable_feet(map, WorldPos{pos.x + off[0], pos.y + off[1]})) {
      return false;
    }
  }
  return true;
}

bool segment_walkable(const GridMap& map, WorldPos a, WorldPos b) {
  const float dist = distance_feet(a, b);
  const int steps = std::max(1, static_cast<int>(std::ceil(dist * 2.0f)));
  for (int i = 0; i <= steps; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(steps);
    const WorldPos point{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
    if (i == 0 || i == steps) {
      if (!walkable_feet(map, point)) {
        return false;
      }
    } else if (!walkable_with_clearance(map, point, 0.85f)) {
      return false;
    }
  }
  return line_of_sight(map, a, b);
}

}  // namespace

bool walkable_feet(const GridMap& map, WorldPos pos) {
  const GridPos cell = feet_to_cell(pos);
  return map.in_bounds(cell) && !map.is_blocked(cell);
}

WorldPos clamp_to_map(const GridMap& map, WorldPos pos) {
  const float max_x = static_cast<float>(map.width * kFeetPerSquare) - 0.05f;
  const float max_y = static_cast<float>(map.height * kFeetPerSquare) - 0.05f;
  pos.x = std::clamp(pos.x, 0.05f, std::max(0.05f, max_x));
  pos.y = std::clamp(pos.y, 0.05f, std::max(0.05f, max_y));
  return pos;
}

GridPos nearest_open_cell(const GridMap& map, GridPos preferred,
                          const std::vector<GridPos>& occupied) {
  auto usable = [&](GridPos cell) {
    return map.in_bounds(cell) && !map.is_blocked(cell) && !contains_cell(occupied, cell);
  };
  if (usable(preferred)) {
    return preferred;
  }
  const int max_radius = std::max(map.width, map.height);
  for (int radius = 1; radius <= max_radius; ++radius) {
    for (int dy = -radius; dy <= radius; ++dy) {
      for (int dx = -radius; dx <= radius; ++dx) {
        if (std::max(std::abs(dx), std::abs(dy)) != radius) {
          continue;
        }
        const GridPos cell{preferred.x + dx, preferred.y + dy};
        if (usable(cell)) {
          return cell;
        }
      }
    }
  }
  return preferred;
}

ContinuousPath find_continuous_path(const GridMap& map, WorldPos start, WorldPos goal,
                                    const std::vector<GridPos>& blocked_ends) {
  ContinuousPath result;
  start = clamp_to_map(map, start);
  goal = clamp_to_map(map, goal);
  if (!walkable_feet(map, start)) {
    start = cell_center_feet(nearest_open_cell(map, feet_to_cell(start), {}));
  }
  GridPos goal_cell = feet_to_cell(goal);
  if (!map.in_bounds(goal_cell) || map.is_blocked(goal_cell) ||
      contains_cell(blocked_ends, goal_cell)) {
    goal_cell = nearest_open_cell(map, goal_cell, blocked_ends);
    goal = cell_center_feet(goal_cell);
  }
  if (!walkable_feet(map, goal)) {
    return result;
  }

  if (segment_walkable(map, start, goal)) {
    result.ok = true;
    result.waypoints.push_back(goal);
    result.length_feet = distance_feet(start, goal);
    return result;
  }

  PathQuery query;
  query.start = feet_to_cell(start);
  query.goal = goal_cell;
  query.movement_remaining = map.width * map.height * kFeetPerSquare * 4;
  query.ignore_goal_occupancy = true;
  const PathResult grid = find_path(map, query);
  if (!grid.ok) {
    return result;
  }

  WorldPos cursor = start;
  for (GridPos step : grid.steps) {
    const WorldPos waypoint =
        (step == goal_cell) ? goal : cell_center_feet(step);
    result.waypoints.push_back(waypoint);
    result.length_feet += distance_feet(cursor, waypoint);
    cursor = waypoint;
  }
  if (result.waypoints.empty() || distance_feet(result.waypoints.back(), goal) > 0.05f) {
    result.waypoints.push_back(goal);
    result.length_feet += distance_feet(cursor, goal);
  }
  result.ok = true;
  return result;
}

}  // namespace hexcore

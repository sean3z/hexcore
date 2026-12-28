// SPDX-License-Identifier: Apache-2.0
#include "hexcore/grid.hpp"

#include "hexcore/error.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

namespace hexcore {
namespace {

int key_of(GridPos pos, int width) { return pos.y * width + pos.x; }

bool contains_pos(const std::vector<GridPos>& cells, GridPos pos) {
  return std::find(cells.begin(), cells.end(), pos) != cells.end();
}

}  // namespace

int chebyshev_squares(GridPos a, GridPos b) {
  return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
}

int grid_distance_feet(GridPos a, GridPos b) {
  return chebyshev_squares(a, b) * kFeetPerSquare;
}

bool GridMap::in_bounds(GridPos pos) const {
  return pos.x >= 0 && pos.y >= 0 && pos.x < width && pos.y < height;
}

bool GridMap::is_blocked(GridPos pos) const {
  if (!in_bounds(pos)) {
    return true;
  }
  return blocked[static_cast<std::size_t>(index(pos))] != 0;
}

bool GridMap::is_difficult(GridPos pos) const {
  if (!in_bounds(pos)) {
    return false;
  }
  return difficult[static_cast<std::size_t>(index(pos))] != 0;
}

void GridMap::set_blocked(GridPos pos, bool value) {
  if (!in_bounds(pos)) {
    throw Error("blocked cell is out of bounds");
  }
  blocked[static_cast<std::size_t>(index(pos))] = value ? 1 : 0;
}

void GridMap::set_difficult(GridPos pos, bool value) {
  if (!in_bounds(pos)) {
    throw Error("difficult cell is out of bounds");
  }
  difficult[static_cast<std::size_t>(index(pos))] = value ? 1 : 0;
}

int GridMap::elevation_at(GridPos pos) const {
  if (!in_bounds(pos) || elevation.empty()) {
    return 0;
  }
  const std::size_t idx = static_cast<std::size_t>(index(pos));
  return idx < elevation.size() ? elevation[idx] : 0;
}

void GridMap::set_elevation(GridPos pos, int feet) {
  if (!in_bounds(pos)) {
    throw Error("elevation cell is out of bounds");
  }
  const std::size_t total = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  if (elevation.size() != total) {
    elevation.assign(total, 0);
  }
  elevation[static_cast<std::size_t>(index(pos))] = feet;
}

std::vector<GridPos> neighbors8(GridPos pos) {
  std::vector<GridPos> out;
  out.reserve(8);
  for (int dy = -1; dy <= 1; ++dy) {
    for (int dx = -1; dx <= 1; ++dx) {
      if (dx == 0 && dy == 0) {
        continue;
      }
      out.push_back(GridPos{pos.x + dx, pos.y + dy});
    }
  }
  return out;
}

int step_cost_feet(const GridMap& map, GridPos to, bool prone, bool ignore_difficult) {
  int cost = kFeetPerSquare;
  // Difficult terrain and crawling each add 1 extra foot per foot moved.
  if (!ignore_difficult && map.is_difficult(to)) {
    cost += kFeetPerSquare;
  }
  if (prone) {
    cost += kFeetPerSquare;
  }
  return cost;
}

PathResult find_path(const GridMap& map, const PathQuery& query) {
  PathResult result;
  if (!map.in_bounds(query.start) || !map.in_bounds(query.goal)) {
    return result;
  }
  if (query.start == query.goal) {
    result.ok = true;
    return result;
  }
  if (map.is_blocked(query.goal)) {
    return result;
  }
  if (!query.ignore_goal_occupancy &&
      (contains_pos(query.occupied, query.goal) ||
       contains_pos(query.ally_occupied, query.goal))) {
    return result;
  }

  struct Node {
    int cost;
    GridPos pos;
    bool operator>(const Node& other) const { return cost > other.cost; }
  };

  const int width = map.width;
  std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
  std::unordered_map<int, int> best;
  std::unordered_map<int, int> parent;

  const int start_key = key_of(query.start, width);
  best[start_key] = 0;
  open.push(Node{0, query.start});

  const int start_fear =
      query.fear_source ? grid_distance_feet(query.start, *query.fear_source) : 0;

  while (!open.empty()) {
    const Node current = open.top();
    open.pop();
    const int current_key = key_of(current.pos, width);
    if (current.cost != best[current_key]) {
      continue;
    }
    if (current.pos == query.goal) {
      break;
    }
    for (GridPos next : neighbors8(current.pos)) {
      if (!map.in_bounds(next) || map.is_blocked(next)) {
        continue;
      }
      if (contains_pos(query.occupied, next)) {
        continue;
      }
      // Allies may be passed through, but the mover cannot end on them.
      if (next == query.goal && contains_pos(query.ally_occupied, next)) {
        continue;
      }
      if (query.fear_source) {
        const int next_fear = grid_distance_feet(next, *query.fear_source);
        if (next_fear < start_fear) {
          continue;
        }
      }
      const int step = step_cost_feet(map, next, query.prone, query.ignore_difficult);
      const int next_cost = current.cost + step;
      if (next_cost > query.movement_remaining) {
        continue;
      }
      const int next_key = key_of(next, width);
      auto found = best.find(next_key);
      if (found != best.end() && found->second <= next_cost) {
        continue;
      }
      best[next_key] = next_cost;
      parent[next_key] = current_key;
      open.push(Node{next_cost, next});
    }
  }

  const int goal_key = key_of(query.goal, width);
  auto goal_best = best.find(goal_key);
  if (goal_best == best.end()) {
    return result;
  }

  std::vector<GridPos> reversed;
  int cursor = goal_key;
  while (cursor != start_key) {
    reversed.push_back(GridPos{cursor % width, cursor / width});
    cursor = parent[cursor];
  }
  std::reverse(reversed.begin(), reversed.end());
  result.ok = true;
  result.steps = std::move(reversed);
  result.cost_feet = goal_best->second;
  return result;
}

std::vector<std::pair<GridPos, int>> reachable_cells(const GridMap& map,
                                                     const PathQuery& query) {
  std::vector<std::pair<GridPos, int>> cells;
  if (!map.in_bounds(query.start)) {
    return cells;
  }

  struct Node {
    int cost;
    GridPos pos;
    bool operator>(const Node& other) const { return cost > other.cost; }
  };

  const int width = map.width;
  std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
  std::unordered_map<int, int> best;
  const int start_key = key_of(query.start, width);
  best[start_key] = 0;
  open.push(Node{0, query.start});

  const int start_fear =
      query.fear_source ? grid_distance_feet(query.start, *query.fear_source) : 0;

  while (!open.empty()) {
    const Node current = open.top();
    open.pop();
    const int current_key = key_of(current.pos, width);
    if (current.cost != best[current_key]) {
      continue;
    }
    for (GridPos next : neighbors8(current.pos)) {
      if (!map.in_bounds(next) || map.is_blocked(next)) {
        continue;
      }
      if (contains_pos(query.occupied, next)) {
        continue;
      }
      if (query.fear_source) {
        const int next_fear = grid_distance_feet(next, *query.fear_source);
        if (next_fear < start_fear) {
          continue;
        }
      }
      const int next_cost = current.cost + step_cost_feet(map, next, query.prone, query.ignore_difficult);
      if (next_cost > query.movement_remaining) {
        continue;
      }
      const int next_key = key_of(next, width);
      auto found = best.find(next_key);
      if (found != best.end() && found->second <= next_cost) {
        continue;
      }
      best[next_key] = next_cost;
      open.push(Node{next_cost, next});
    }
  }

  for (const auto& entry : best) {
    if (entry.first == start_key) {
      continue;
    }
    const GridPos pos{entry.first % width, entry.first / width};
    if (contains_pos(query.ally_occupied, pos)) {
      continue;
    }
    cells.push_back({pos, entry.second});
  }
  std::sort(cells.begin(), cells.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });
  return cells;
}

bool in_cone(GridPos origin, GridPos aim, GridPos cell, int length_feet) {
  if (cell == origin) {
    return false;
  }
  const int dist = grid_distance_feet(origin, cell);
  if (dist <= 0 || dist > length_feet) {
    return false;
  }
  const double ax = static_cast<double>(aim.x - origin.x);
  const double ay = static_cast<double>(aim.y - origin.y);
  const double vx = static_cast<double>(cell.x - origin.x);
  const double vy = static_cast<double>(cell.y - origin.y);
  const double alen = std::sqrt(ax * ax + ay * ay);
  const double vlen = std::sqrt(vx * vx + vy * vy);
  if (alen <= 0.0 || vlen <= 0.0) {
    return false;
  }
  const double dot = (ax * vx + ay * vy) / (alen * vlen);
  // Width equals length, so half-width is half the distance: tan(theta) = 0.5.
  constexpr double kCosHalf = 0.8944271909999159;  // cos(atan(0.5))
  return dot + 1e-9 >= kCosHalf;
}

}  // namespace hexcore

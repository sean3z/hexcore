// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <optional>
#include <utility>
#include <vector>

namespace hexcore {

inline constexpr int kFeetPerSquare = 5;

struct GridPos {
  int x = 0;
  int y = 0;

  bool operator==(const GridPos& other) const { return x == other.x && y == other.y; }
  bool operator!=(const GridPos& other) const { return !(*this == other); }
  bool operator<(const GridPos& other) const {
    return x < other.x || (x == other.x && y < other.y);
  }
};

// 2014 default grid: each square, including diagonal, is 5 feet.
int grid_distance_feet(GridPos a, GridPos b);
int chebyshev_squares(GridPos a, GridPos b);

struct GridMap {
  int width = 0;
  int height = 0;
  std::vector<char> blocked;     // 1 = impassable
  std::vector<char> difficult;   // 1 = difficult terrain
  std::vector<int> elevation;    // elevation in feet (default 0)

  int index(GridPos pos) const { return pos.y * width + pos.x; }
  bool in_bounds(GridPos pos) const;
  bool is_blocked(GridPos pos) const;
  bool is_difficult(GridPos pos) const;
  int elevation_at(GridPos pos) const;
  void set_blocked(GridPos pos, bool value);
  void set_difficult(GridPos pos, bool value);
  void set_elevation(GridPos pos, int feet);
};

struct PathQuery {
  GridPos start;
  GridPos goal;
  int movement_remaining = 0;
  int speed = 30;
  bool prone = false;
  bool ignore_difficult = false;
  bool ignore_goal_occupancy = false;
  std::vector<GridPos> occupied;          // cannot pass through or end on
  std::vector<GridPos> ally_occupied;     // can pass through, cannot end on
  std::optional<GridPos> fear_source;     // frightened: cannot willingly approach
};

struct PathResult {
  bool ok = false;
  std::vector<GridPos> steps;  // excludes start, includes goal
  int cost_feet = 0;
};

// Cost to enter `to` from an adjacent square.
int step_cost_feet(const GridMap& map, GridPos to, bool prone, bool ignore_difficult = false);

PathResult find_path(const GridMap& map, const PathQuery& query);
std::vector<std::pair<GridPos, int>> reachable_cells(const GridMap& map,
                                                     const PathQuery& query);

// 15-foot cone on a grid. Width at a point equals the cone's length there.
bool in_cone(GridPos origin, GridPos aim, GridPos cell, int length_feet);

std::vector<GridPos> neighbors8(GridPos pos);

}  // namespace hexcore

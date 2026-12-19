// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/grid.hpp"
#include "hexcore/vision.hpp"

#include <vector>

namespace hexcore {

struct ContinuousPath {
  bool ok = false;
  std::vector<WorldPos> waypoints;  // excludes start, includes goal
  float length_feet = 0.0f;
};

// Grid A* converted to cell-center waypoints, then a straight shortcut when
// the destination is visible and the segment stays on walkable cells.
ContinuousPath find_continuous_path(const GridMap& map, WorldPos start, WorldPos goal,
                                    const std::vector<GridPos>& blocked_ends = {});

bool walkable_feet(const GridMap& map, WorldPos pos);
WorldPos clamp_to_map(const GridMap& map, WorldPos pos);
GridPos nearest_open_cell(const GridMap& map, GridPos preferred,
                          const std::vector<GridPos>& occupied);

}  // namespace hexcore

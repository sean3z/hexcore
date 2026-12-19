// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/grid.hpp"

namespace hexcore {

enum class Cover { None, Half, ThreeQuarters, Total };

const char* cover_name(Cover cover);
int cover_ac_bonus(Cover cover);
int cover_save_bonus(Cover cover);

// Cover from blocked cells (obstacles) along lines of sight to the target
// square. Intervening creatures are not counted here.
Cover cover_from_obstacles(const GridMap& map, GridPos attacker, GridPos target);

}  // namespace hexcore

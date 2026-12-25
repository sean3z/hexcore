// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/grid.hpp"

#include <string>
#include <vector>

namespace hexcore {

// SRD 5.1 light levels. Dim is lightly obscured; darkness is heavily obscured.
enum class LightLevel { Darkness = 0, Dim = 1, Bright = 2 };

enum class AmbientLight { Darkness, Dim, Bright };

enum class Obscurement { None, Light, Heavy };

struct WorldPos {
  float x = 0.0f;  // feet
  float y = 0.0f;
};

struct LightSource {
  std::string id;
  std::string kind;  // torch, brazier, ...
  WorldPos position;
  int bright_feet = 20;
  int dim_feet = 20;  // additional dim radius beyond the bright radius
};

struct Senses {
  int darkvision_feet = 0;
  int blindsight_feet = 0;
  int view_distance_feet = 120;
};

inline constexpr int kDefaultViewDistanceFeet = 120;
inline constexpr float kExploreWalkSecondsPerRound = 2.0f;

WorldPos cell_center_feet(GridPos cell);
GridPos feet_to_cell(WorldPos pos);
float distance_feet(WorldPos a, WorldPos b);

LightLevel parse_light_level(const std::string& text);
const char* light_level_name(LightLevel level);
const char* ambient_light_name(AmbientLight ambient);
AmbientLight parse_ambient_light(const std::string& text);

// Highest light reaching `point`. Walls (blocked cells) stop light.
LightLevel light_at(const GridMap& map, AmbientLight ambient,
                    const std::vector<LightSource>& lights, WorldPos point);

// Darkvision treats dim as bright and darkness as dim, within range.
LightLevel perceived_light(LightLevel actual, int darkvision_feet, float distance);

bool line_of_sight(const GridMap& map, WorldPos from, WorldPos to);
bool line_of_sight_cells(const GridMap& map, GridPos from, GridPos to);

Obscurement obscurement_for(LightLevel perceived);

bool can_see_point(const GridMap& map, AmbientLight ambient,
                   const std::vector<LightSource>& lights, WorldPos viewer,
                   const Senses& senses, WorldPos target);

// Sight-based Perception: dim light imposes disadvantage (passive -5).
// Darkness without enough darkvision is an automatic failure.
int passive_perception_for_sight(int passive_perception, Obscurement obscurement);
bool sight_perception_auto_fails(Obscurement obscurement);

}  // namespace hexcore

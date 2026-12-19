// SPDX-License-Identifier: Apache-2.0
#include "hexcore/vision.hpp"

#include "hexcore/error.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

bool blocked_cell(const GridMap& map, int x, int y) {
  return map.is_blocked(GridPos{x, y});
}

}  // namespace

WorldPos cell_center_feet(GridPos cell) {
  return WorldPos{(static_cast<float>(cell.x) + 0.5f) * static_cast<float>(kFeetPerSquare),
                  (static_cast<float>(cell.y) + 0.5f) * static_cast<float>(kFeetPerSquare)};
}

GridPos feet_to_cell(WorldPos pos) {
  const int x = static_cast<int>(std::floor(pos.x / static_cast<float>(kFeetPerSquare)));
  const int y = static_cast<int>(std::floor(pos.y / static_cast<float>(kFeetPerSquare)));
  return GridPos{x, y};
}

float distance_feet(WorldPos a, WorldPos b) {
  const float dx = a.x - b.x;
  const float dy = a.y - b.y;
  return std::sqrt(dx * dx + dy * dy);
}

LightLevel parse_light_level(const std::string& text) {
  const std::string key = lower_copy(text);
  if (key == "bright" || key == "bright_light") {
    return LightLevel::Bright;
  }
  if (key == "dim" || key == "dim_light" || key == "shadow" || key == "shadows") {
    return LightLevel::Dim;
  }
  if (key == "darkness" || key == "dark" || key == "none") {
    return LightLevel::Darkness;
  }
  throw Error("unknown light level: " + text);
}

const char* light_level_name(LightLevel level) {
  switch (level) {
    case LightLevel::Bright:
      return "bright";
    case LightLevel::Dim:
      return "dim";
    case LightLevel::Darkness:
      return "darkness";
  }
  return "darkness";
}

const char* ambient_light_name(AmbientLight ambient) {
  switch (ambient) {
    case AmbientLight::Bright:
      return "bright";
    case AmbientLight::Dim:
      return "dim";
    case AmbientLight::Darkness:
      return "darkness";
  }
  return "darkness";
}

AmbientLight parse_ambient_light(const std::string& text) {
  const LightLevel level = parse_light_level(text);
  if (level == LightLevel::Bright) {
    return AmbientLight::Bright;
  }
  if (level == LightLevel::Dim) {
    return AmbientLight::Dim;
  }
  return AmbientLight::Darkness;
}

bool line_of_sight_cells(const GridMap& map, GridPos from, GridPos to) {
  if (!map.in_bounds(from) || !map.in_bounds(to)) {
    return false;
  }
  if (from == to) {
    return true;
  }

  const float x0 = static_cast<float>(from.x) + 0.5f;
  const float y0 = static_cast<float>(from.y) + 0.5f;
  const float x1 = static_cast<float>(to.x) + 0.5f;
  const float y1 = static_cast<float>(to.y) + 0.5f;
  const float dx = x1 - x0;
  const float dy = y1 - y0;
  const int steps = std::max(1, static_cast<int>(std::ceil(std::max(std::fabs(dx), std::fabs(dy)) * 8.0f)));
  for (int i = 1; i < steps; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(steps);
    const int x = static_cast<int>(std::floor(x0 + dx * t));
    const int y = static_cast<int>(std::floor(y0 + dy * t));
    if (x == from.x && y == from.y) {
      continue;
    }
    if (x == to.x && y == to.y) {
      continue;
    }
    if (blocked_cell(map, x, y)) {
      return false;
    }
  }
  return true;
}

bool line_of_sight(const GridMap& map, WorldPos from, WorldPos to) {
  return line_of_sight_cells(map, feet_to_cell(from), feet_to_cell(to));
}

LightLevel light_at(const GridMap& map, AmbientLight ambient,
                    const std::vector<LightSource>& lights, WorldPos point) {
  LightLevel best = LightLevel::Darkness;
  if (ambient == AmbientLight::Bright) {
    best = LightLevel::Bright;
  } else if (ambient == AmbientLight::Dim) {
    best = LightLevel::Dim;
  }

  const GridPos target = feet_to_cell(point);
  for (const LightSource& light : lights) {
    const float dist = distance_feet(light.position, point);
    const int bright = std::max(0, light.bright_feet);
    const int dim_outer = bright + std::max(0, light.dim_feet);
    if (dist > static_cast<float>(dim_outer) + 0.01f) {
      continue;
    }
    if (!line_of_sight_cells(map, feet_to_cell(light.position), target)) {
      continue;
    }
    const LightLevel contributed =
        dist <= static_cast<float>(bright) + 0.01f ? LightLevel::Bright : LightLevel::Dim;
    if (static_cast<int>(contributed) > static_cast<int>(best)) {
      best = contributed;
    }
  }
  return best;
}

LightLevel perceived_light(LightLevel actual, int darkvision_feet, float distance) {
  if (darkvision_feet <= 0 || distance > static_cast<float>(darkvision_feet) + 0.01f) {
    return actual;
  }
  if (actual == LightLevel::Darkness) {
    return LightLevel::Dim;
  }
  if (actual == LightLevel::Dim) {
    return LightLevel::Bright;
  }
  return LightLevel::Bright;
}

Obscurement obscurement_for(LightLevel perceived) {
  if (perceived == LightLevel::Bright) {
    return Obscurement::None;
  }
  if (perceived == LightLevel::Dim) {
    return Obscurement::Light;
  }
  return Obscurement::Heavy;
}

bool can_see_point(const GridMap& map, AmbientLight ambient,
                   const std::vector<LightSource>& lights, WorldPos viewer,
                   const Senses& senses, WorldPos target) {
  const float dist = distance_feet(viewer, target);
  if (dist > static_cast<float>(senses.view_distance_feet) + 0.01f) {
    return false;
  }
  if (!line_of_sight(map, viewer, target)) {
    return false;
  }
  const LightLevel actual = light_at(map, ambient, lights, target);
  const LightLevel perceived = perceived_light(actual, senses.darkvision_feet, dist);
  return perceived != LightLevel::Darkness;
}

int passive_perception_for_sight(int passive_perception, Obscurement obscurement) {
  if (obscurement == Obscurement::Heavy) {
    return -1;
  }
  if (obscurement == Obscurement::Light) {
    return passive_perception - 5;
  }
  return passive_perception;
}

bool sight_perception_auto_fails(Obscurement obscurement) {
  return obscurement == Obscurement::Heavy;
}

}  // namespace hexcore

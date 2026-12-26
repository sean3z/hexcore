// SPDX-License-Identifier: Apache-2.0
#include "hexcore/spell_vfx.hpp"

#include "hexcore/error.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <unordered_set>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

int squares_for_feet(int feet) {
  if (feet <= 0) {
    return 0;
  }
  return std::max(1, (feet + kFeetPerSquare - 1) / kFeetPerSquare);
}

void push_if_in_bounds(const GridMap& map, std::vector<GridPos>& cells, GridPos pos) {
  if (map.width <= 0 || map.height <= 0 || map.in_bounds(pos)) {
    cells.push_back(pos);
  }
}

std::string default_delivery(const Spell& spell) {
  const std::string area = lower_copy(spell.area);
  if (area == "cone" || area == "sphere" || area == "cube" || area == "line" ||
      area == "cylinder" || area == "square") {
    return area == "square" ? "cube" : area;
  }
  const std::string resolution = lower_copy(spell.resolution);
  const std::string range = lower_copy(spell.range);
  if (resolution == "spell_attack") {
    if (lower_copy(spell.attack_kind) == "melee" || range.find("touch") != std::string::npos) {
      return "touch";
    }
    return "projectile";
  }
  if (resolution == "heal") {
    return range.find("touch") != std::string::npos ? "touch" : "projectile";
  }
  if (range.find("self") != std::string::npos) {
    return "self";
  }
  if (range.find("touch") != std::string::npos) {
    return "touch";
  }
  if (resolution == "auto" || resolution == "save") {
    return "projectile";
  }
  if (resolution == "buff") {
    return "none";
  }
  return "none";
}

std::string default_impact(const Spell& spell) {
  if (!spell.healing.empty() || lower_copy(spell.resolution) == "heal") {
    return "heal";
  }
  if (!spell.damage_type.empty()) {
    return lower_copy(spell.damage_type);
  }
  return "none";
}

std::string default_linger(const Spell& spell) {
  const std::string id = lower_copy(spell.id);
  if (id.find("fog_cloud") != std::string::npos) {
    return "fog";
  }
  if (id.find("web") != std::string::npos) {
    return "web";
  }
  if (id.find("spirit_guardians") != std::string::npos) {
    return "spirit_guardians";
  }
  if (id.find("darkness") != std::string::npos) {
    return "darkness";
  }
  if (id.find("cloud_of_daggers") != std::string::npos) {
    return "daggers";
  }
  if (id.find("moonbeam") != std::string::npos) {
    return "moonbeam";
  }
  if (id.find("grease") != std::string::npos) {
    return "grease";
  }
  if (id.find("silence") != std::string::npos) {
    return "silence";
  }
  if (id.find("flaming_sphere") != std::string::npos) {
    return "flaming_sphere";
  }
  if (id.find("hold_person") != std::string::npos) {
    return "hold_person";
  }
  if (id.find("sleep") != std::string::npos) {
    return "sleep";
  }
  const std::string duration = lower_copy(spell.duration);
  if (duration.find("instantaneous") != std::string::npos) {
    return "";
  }
  if (!spell.area.empty() && (spell.concentration || duration.find("minute") != std::string::npos ||
                              duration.find("hour") != std::string::npos ||
                              duration.find("round") != std::string::npos)) {
    return "zone";
  }
  if (spell.concentration && duration.find("instantaneous") == std::string::npos) {
    return "zone";
  }
  return "";
}

float default_shake(const Spell& spell) {
  if (spell.level >= 3) {
    return 0.35f;
  }
  if (spell.level == 2) {
    return 0.18f;
  }
  if (spell.level == 1 && !spell.area.empty()) {
    return 0.16f;
  }
  return 0.0f;
}

}  // namespace

bool is_spell_delivery(const std::string& value) {
  static const std::unordered_set<std::string> kAllowed = {
      "projectile", "beam", "cone", "sphere", "cube", "line", "cylinder", "touch", "self", "none"};
  return kAllowed.count(lower_copy(value)) != 0;
}

bool is_spell_impact(const std::string& value) {
  static const std::unordered_set<std::string> kAllowed = {
      "fire",     "cold",     "lightning", "thunder", "acid",    "poison", "necrotic",
      "radiant",  "force",    "psychic",   "heal",    "none",    "bludgeoning",
      "piercing", "slashing"};
  return kAllowed.count(lower_copy(value)) != 0;
}

bool is_spell_linger(const std::string& value) {
  if (value.empty()) {
    return true;
  }
  if (value.rfind("res://", 0) == 0) {
    return true;
  }
  static const std::unordered_set<std::string> kAllowed = {
      "fog", "web", "spirit_guardians", "darkness", "daggers", "moonbeam", "grease",
      "silence", "flaming_sphere", "hold_person", "sleep", "zone"};
  return kAllowed.count(lower_copy(value)) != 0;
}

bool is_vfx_color(const std::string& value) {
  if (value.empty()) {
    return true;
  }
  if (value.front() != '#') {
    return false;
  }
  const std::size_t n = value.size();
  if (n != 4 && n != 7 && n != 9) {
    return false;
  }
  for (std::size_t i = 1; i < n; ++i) {
    if (!std::isxdigit(static_cast<unsigned char>(value[i]))) {
      return false;
    }
  }
  return true;
}

std::string school_cast_color(const std::string& school) {
  const std::string key = lower_copy(school);
  if (key == "abjuration") {
    return "#7ec8ff";
  }
  if (key == "conjuration") {
    return "#c9a0ff";
  }
  if (key == "divination") {
    return "#9ad7ff";
  }
  if (key == "enchantment") {
    return "#f0a0d8";
  }
  if (key == "evocation") {
    return "#ff9a3c";
  }
  if (key == "illusion") {
    return "#b8a0ff";
  }
  if (key == "necromancy") {
    return "#7dcf7a";
  }
  if (key == "transmutation") {
    return "#e0c36a";
  }
  return "#d8d0ff";
}

ResolvedSpellVfx resolve_spell_vfx(const Spell& spell) {
  ResolvedSpellVfx out;
  out.delivery = spell.vfx.delivery.empty() ? default_delivery(spell) : lower_copy(spell.vfx.delivery);
  out.cast_color =
      spell.vfx.cast_color.empty() ? school_cast_color(spell.school) : spell.vfx.cast_color;
  out.impact = spell.vfx.impact.empty() ? default_impact(spell) : lower_copy(spell.vfx.impact);
  out.linger = spell.vfx.linger.empty() ? default_linger(spell) : spell.vfx.linger;
  out.camera_shake = spell.vfx.camera_shake >= 0.0f ? spell.vfx.camera_shake : default_shake(spell);
  return out;
}

void validate_spell_vfx(const Spell& spell) {
  if (!spell.vfx.present) {
    return;
  }
  if (!spell.vfx.delivery.empty() && !is_spell_delivery(spell.vfx.delivery)) {
    throw Error("vfx.delivery must be projectile, beam, cone, sphere, cube, line, cylinder, touch, self, or none");
  }
  if (!is_vfx_color(spell.vfx.cast_color)) {
    throw Error("vfx.cast_color must be #RGB, #RRGGBB, or #RRGGBBAA");
  }
  if (!spell.vfx.impact.empty() && !is_spell_impact(spell.vfx.impact)) {
    throw Error("vfx.impact must be a damage type, heal, or none");
  }
  if (!is_spell_linger(spell.vfx.linger)) {
    throw Error("vfx.linger must be a known preset or a res:// scene path");
  }
  if (spell.vfx.camera_shake >= 0.0f &&
      (spell.vfx.camera_shake < 0.0f || spell.vfx.camera_shake > 1.0f)) {
    throw Error("vfx.camera_shake must be between 0 and 1");
  }
}

std::vector<GridPos> spell_area_cells(const GridMap& map, const std::string& area, GridPos origin,
                                      GridPos aim, int size_feet) {
  std::vector<GridPos> cells;
  const std::string kind = lower_copy(area);
  const int size = size_feet > 0 ? size_feet : 5;
  const int radius = squares_for_feet(size);
  const int width = map.width > 0 ? map.width : 64;
  const int height = map.height > 0 ? map.height : 64;
  GridMap bounds = map;
  if (bounds.width <= 0 || bounds.height <= 0) {
    bounds.width = width;
    bounds.height = height;
  }

  if (kind == "cone") {
    for (int y = 0; y < bounds.height; ++y) {
      for (int x = 0; x < bounds.width; ++x) {
        const GridPos cell{x, y};
        if (in_cone(origin, aim, cell, size)) {
          cells.push_back(cell);
        }
      }
    }
    return cells;
  }

  if (kind == "line") {
    // Walk the true aim ray. Snapping to eight directions made Lightning Bolt
    // miss the chosen square and stop short.
    int x0 = origin.x;
    int y0 = origin.y;
    int x1 = aim.x;
    int y1 = aim.y;
    if (x0 == x1 && y0 == y1) {
      x1 += 1;
    }
    const int dx = std::abs(x1 - x0);
    const int dy = std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    const int steps = squares_for_feet(size);
    for (int i = 0; i < steps; ++i) {
      const int e2 = 2 * err;
      if (e2 > -dy) {
        err -= dy;
        x0 += sx;
      }
      if (e2 < dx) {
        err += dx;
        y0 += sy;
      }
      push_if_in_bounds(bounds, cells, GridPos{x0, y0});
    }
    return cells;
  }

  if (kind == "cube" || kind == "square") {
    const int side = squares_for_feet(size);
    GridPos corner = aim;
    const std::string range_hint = kind;
    (void)range_hint;
    if (origin.x == aim.x && origin.y == aim.y) {
      corner = origin;
    }
    // Cubes are centered on the aim point. Self-origin cubes occupy the
    // caster square's facing side when aim differs from origin.
    int min_x = corner.x - side / 2;
    int min_y = corner.y - side / 2;
    if (side % 2 == 0) {
      min_x = corner.x - side / 2 + 1;
      min_y = corner.y - side / 2 + 1;
    }
    if (!(origin.x == aim.x && origin.y == aim.y) && kind == "cube" &&
        grid_distance_feet(origin, aim) <= kFeetPerSquare) {
      const int dir_x = aim.x == origin.x ? 0 : (aim.x > origin.x ? 1 : -1);
      const int dir_y = aim.y == origin.y ? 0 : (aim.y > origin.y ? 1 : -1);
      min_x = dir_x >= 0 ? origin.x : origin.x - side + 1;
      min_y = dir_y >= 0 ? origin.y : origin.y - side + 1;
      if (dir_x == 0) {
        min_x = origin.x - side / 2;
      }
      if (dir_y == 0) {
        min_y = origin.y - side / 2;
      }
    }
    for (int y = 0; y < side; ++y) {
      for (int x = 0; x < side; ++x) {
        push_if_in_bounds(bounds, cells, GridPos{min_x + x, min_y + y});
      }
    }
    return cells;
  }

  // sphere and cylinder share the same 5-foot grid footprint
  const GridPos center = (kind == "sphere" || kind == "cylinder") ? aim : origin;
  for (int y = center.y - radius; y <= center.y + radius; ++y) {
    for (int x = center.x - radius; x <= center.x + radius; ++x) {
      const GridPos cell{x, y};
      if (grid_distance_feet(center, cell) <= size) {
        push_if_in_bounds(bounds, cells, cell);
      }
    }
  }
  if (cells.empty()) {
    push_if_in_bounds(bounds, cells, center);
  }
  return cells;
}

int linger_rounds_from_duration(const std::string& duration) {
  const std::string text = lower_copy(duration);
  if (text.find("instantaneous") != std::string::npos) {
    return 0;
  }
  if (text.find("1 round") != std::string::npos) {
    return 1;
  }
  if (text.find("hour") != std::string::npos) {
    return 600;
  }
  if (text.find("10 minute") != std::string::npos) {
    return 100;
  }
  if (text.find("minute") != std::string::npos) {
    return 10;
  }
  if (text.find("concentration") != std::string::npos) {
    return 100;
  }
  return 0;
}

bool spell_is_self_origin(const Spell& spell) {
  const std::string range = lower_copy(spell.range);
  return range.find("self") != std::string::npos;
}

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/content.hpp"
#include "hexcore/grid.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace hexcore {

struct ResolvedSpellVfx {
  std::string delivery;
  std::string cast_color;
  std::string impact;
  std::string linger;
  float camera_shake = 0.0f;
};

struct SpellEvent {
  std::uint64_t sequence = 0;
  std::string kind;  // cast_start, resolve, linger_create, linger_expire
  std::string caster_id;
  std::string spell_id;
  std::string school;
  int level = 0;
  std::vector<std::string> target_ids;
  int point_x = 0;
  int point_y = 0;
  bool has_point = false;
  std::string area;
  int area_size_feet = 0;
  std::vector<GridPos> cells;
  std::string target_id;
  std::string outcome;  // hit, crit, miss, save_success, save_fail, auto, heal
  std::string damage_type;
  int amount = 0;
  std::string linger_id;
  std::string linger;
  bool concentration = false;
};

struct LingerZone {
  std::string id;
  std::string caster_id;
  std::string spell_id;
  std::string school;
  std::string preset;
  std::string area;
  int area_size_feet = 0;
  GridPos origin;
  GridPos aim;
  bool follow_caster = false;
  bool concentration = false;
  int rounds_remaining = 0;
  std::vector<GridPos> cells;
};

bool is_spell_delivery(const std::string& value);
bool is_spell_impact(const std::string& value);
bool is_spell_linger(const std::string& value);
bool is_vfx_color(const std::string& value);

std::string school_cast_color(const std::string& school);
ResolvedSpellVfx resolve_spell_vfx(const Spell& spell);
void validate_spell_vfx(const Spell& spell);

std::vector<GridPos> spell_area_cells(const GridMap& map, const std::string& area, GridPos origin,
                                      GridPos aim, int size_feet);
int linger_rounds_from_duration(const std::string& duration);
bool spell_is_self_origin(const Spell& spell);

}  // namespace hexcore

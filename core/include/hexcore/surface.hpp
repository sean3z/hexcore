// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/grid.hpp"

#include <cstdint>

#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

struct SurfaceInteraction {
  std::string incoming;
  std::string result;  // surface id or "clear"
  bool propagate = false;
  std::string burst_damage;
  std::string burst_damage_type;
  std::string burst_save_ability;
  int burst_save_dc = 12;
};

struct SurfaceDef {
  int schema_version = 1;
  std::string id;
  std::string name;
  bool difficult_terrain = false;
  bool obscured = false;
  int duration_rounds = 3;
  std::string damage;
  std::string damage_type;
  std::string save_ability;
  int save_dc = 12;
  bool half_on_save = false;
  std::string condition_on_fail;
  std::string color;
  std::vector<SurfaceInteraction> interactions;
};

struct ActiveSurfaceCell {
  int x = 0;
  int y = 0;
  std::string surface_id;
  int rounds_remaining = 0;
  int save_dc = 0;
  std::string source_id;
};

struct SurfaceBurst {
  GridPos pos;
  std::string damage;
  std::string damage_type;
  std::string save_ability;
  int save_dc = 12;
  std::string source_id;
};

struct SurfaceChangeResult {
  std::vector<ActiveSurfaceCell> created;
  std::vector<ActiveSurfaceCell> changed;
  std::vector<GridPos> cleared;
  std::vector<SurfaceBurst> bursts;
};

SurfaceDef load_surface_yaml(const std::string& yaml, const std::string& schema_yaml);
SurfaceDef load_surface_file(const std::string& path, const std::string& schema_path);
std::unordered_map<std::string, SurfaceDef> load_surfaces_dir(const std::string& dir,
                                                              const std::string& schema_path);
std::unordered_map<std::string, SurfaceDef> default_surface_defs();

class SurfaceLayer {
 public:
  void set_definitions(std::unordered_map<std::string, SurfaceDef> defs);
  void clear();
  const SurfaceDef* find_def(const std::string& id) const;
  const std::unordered_map<std::string, SurfaceDef>& definitions() const { return defs_; }

  SurfaceChangeResult apply_surface(const GridMap& map, const std::string& surface_id,
                                    const std::vector<GridPos>& cells,
                                    int duration_rounds = 0, int save_dc = 0,
                                    const std::string& source_id = {});
  std::vector<GridPos> clear_cells(const std::vector<GridPos>& cells);
  std::vector<GridPos> tick_round();

  const ActiveSurfaceCell* at(GridPos pos) const;
  bool is_difficult(GridPos pos) const;
  bool is_obscured(GridPos pos) const;
  std::vector<ActiveSurfaceCell> all_cells() const;

 private:
  static std::uint64_t cell_key(GridPos pos);
  std::unordered_map<std::string, SurfaceDef> defs_;
  std::unordered_map<std::uint64_t, ActiveSurfaceCell> cells_;
};

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#include "hexcore/surface.hpp"

#include "hexcore/error.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <filesystem>
#include <queue>
#include <unordered_set>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

SurfaceInteraction read_interaction(ryml::ConstNodeRef node) {
  if (!node.is_map()) {
    yaml_io::fail(node, "interactions", "each interaction must be a map");
  }
  SurfaceInteraction inter;
  inter.incoming = yaml_io::require_string(node, "incoming");
  inter.result = yaml_io::require_string(node, "result");
  inter.propagate = yaml_io::optional_bool(node, "propagate", false);
  inter.burst_damage = yaml_io::optional_string(node, "burst_damage");
  inter.burst_damage_type = yaml_io::optional_string(node, "burst_damage_type");
  inter.burst_save_ability = yaml_io::optional_string(node, "burst_save_ability");
  inter.burst_save_dc = yaml_io::optional_int(node, "burst_save_dc", 12);
  return inter;
}

}  // namespace

SurfaceDef load_surface_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());

  const auto root = document.tree.rootref();
  SurfaceDef def;
  def.schema_version = yaml_io::require_int(root, "schema_version");
  def.id = yaml_io::require_string(root, "id");
  def.name = yaml_io::require_string(root, "name");
  def.difficult_terrain = yaml_io::optional_bool(root, "difficult_terrain", false);
  def.obscured = yaml_io::optional_bool(root, "obscured", false);
  def.duration_rounds = yaml_io::optional_int(root, "duration_rounds", 3);
  def.damage = yaml_io::optional_string(root, "damage");
  def.damage_type = yaml_io::optional_string(root, "damage_type");
  def.save_ability = yaml_io::optional_string(root, "save_ability");
  def.save_dc = yaml_io::optional_int(root, "save_dc", 12);
  def.half_on_save = yaml_io::optional_bool(root, "half_on_save", false);
  def.condition_on_fail = yaml_io::optional_string(root, "condition_on_fail");
  def.color = yaml_io::optional_string(root, "color");
  if (yaml_io::has_child(root, "interactions")) {
    const auto seq = root["interactions"];
    if (!seq.is_seq()) {
      yaml_io::fail(seq, "interactions", "interactions must be a sequence");
    }
    for (ryml::ConstNodeRef child : seq.children()) {
      def.interactions.push_back(read_interaction(child));
    }
  }
  return def;
}

SurfaceDef load_surface_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_surface_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

std::unordered_map<std::string, SurfaceDef> load_surfaces_dir(const std::string& dir,
                                                              const std::string& schema_path) {
  std::unordered_map<std::string, SurfaceDef> defs;
  if (!fs::exists(dir) || !fs::is_directory(dir)) {
    return defs;
  }
  for (const auto& entry : fs::directory_iterator(dir)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    const auto ext = entry.path().extension();
    if (ext != ".yaml" && ext != ".yml") {
      continue;
    }
    SurfaceDef def = load_surface_file(entry.path().string(), schema_path);
    defs[def.id] = std::move(def);
  }
  return defs;
}

std::unordered_map<std::string, SurfaceDef> default_surface_defs() {
  std::unordered_map<std::string, SurfaceDef> defs;

  SurfaceDef grease;
  grease.id = "grease";
  grease.name = "Grease";
  grease.difficult_terrain = true;
  grease.duration_rounds = 10;
  grease.save_ability = "dexterity";
  grease.save_dc = 12;
  grease.condition_on_fail = "prone";
  grease.color = "#5b4a2b";
  grease.interactions.push_back({"fire", "fire", true, "2d4", "fire", "dexterity", 12});
  defs[grease.id] = std::move(grease);

  SurfaceDef fire;
  fire.id = "fire";
  fire.name = "Fire";
  fire.duration_rounds = 3;
  fire.damage = "1d4";
  fire.damage_type = "fire";
  fire.color = "#e65c1e";
  fire.interactions.push_back({"water", "steam", false, "", "", "", 12});
  fire.interactions.push_back({"ice", "water", false, "", "", "", 12});
  defs[fire.id] = std::move(fire);

  SurfaceDef water;
  water.id = "water";
  water.name = "Water";
  water.duration_rounds = 10;
  water.color = "#2e7ab8";
  water.interactions.push_back({"ice", "ice", true, "", "", "", 12});
  water.interactions.push_back({"fire", "steam", false, "", "", "", 12});
  defs[water.id] = std::move(water);

  SurfaceDef ice;
  ice.id = "ice";
  ice.name = "Ice";
  ice.difficult_terrain = true;
  ice.duration_rounds = 5;
  ice.save_ability = "dexterity";
  ice.save_dc = 12;
  ice.condition_on_fail = "prone";
  ice.color = "#9fd8f5";
  ice.interactions.push_back({"fire", "water", true, "", "", "", 12});
  defs[ice.id] = std::move(ice);

  SurfaceDef poison;
  poison.id = "poison_cloud";
  poison.name = "Poison Cloud";
  poison.obscured = true;
  poison.duration_rounds = 4;
  poison.damage = "1d6";
  poison.damage_type = "poison";
  poison.save_ability = "constitution";
  poison.save_dc = 13;
  poison.half_on_save = true;
  poison.condition_on_fail = "poisoned";
  poison.color = "#4da843";
  defs[poison.id] = std::move(poison);

  SurfaceDef steam;
  steam.id = "steam";
  steam.name = "Steam Cloud";
  steam.obscured = true;
  steam.duration_rounds = 2;
  steam.color = "#c8d6df";
  defs[steam.id] = std::move(steam);

  return defs;
}

std::uint64_t SurfaceLayer::cell_key(GridPos pos) {
  return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(pos.x)) << 32) |
         static_cast<std::uint32_t>(pos.y);
}

void SurfaceLayer::set_definitions(std::unordered_map<std::string, SurfaceDef> defs) {
  defs_ = std::move(defs);
}

void SurfaceLayer::clear() { cells_.clear(); }

const SurfaceDef* SurfaceLayer::find_def(const std::string& id) const {
  auto it = defs_.find(id);
  return it == defs_.end() ? nullptr : &it->second;
}

SurfaceChangeResult SurfaceLayer::apply_surface(const GridMap& map, const std::string& surface_id,
                                                const std::vector<GridPos>& cells,
                                                int duration_rounds, int save_dc,
                                                const std::string& source_id) {
  SurfaceChangeResult out;
  const SurfaceDef* incoming_def = find_def(surface_id);
  if (incoming_def == nullptr) {
    return out;
  }

  auto make_cell = [&](GridPos pos, const std::string& sid, int dur, int dc) -> ActiveSurfaceCell {
    const SurfaceDef* d = find_def(sid);
    ActiveSurfaceCell c;
    c.x = pos.x;
    c.y = pos.y;
    c.surface_id = sid;
    c.rounds_remaining = dur > 0 ? dur : (d != nullptr ? d->duration_rounds : 3);
    c.save_dc = dc > 0 ? dc : (d != nullptr ? d->save_dc : 12);
    c.source_id = source_id;
    return c;
  };

  std::unordered_set<std::uint64_t> handled;
  for (const GridPos& pos : cells) {
    if (!map.in_bounds(pos)) {
      continue;
    }
    const std::uint64_t key = cell_key(pos);
    if (handled.count(key) > 0) {
      continue;
    }
    auto existing_it = cells_.find(key);
    if (existing_it != cells_.end()) {
      const std::string existing_id = existing_it->second.surface_id;
      const SurfaceDef* existing_def = find_def(existing_id);
      const SurfaceInteraction* matched = nullptr;
      if (existing_def != nullptr) {
        for (const SurfaceInteraction& inter : existing_def->interactions) {
          if (inter.incoming == surface_id) {
            matched = &inter;
            break;
          }
        }
      }
      if (matched != nullptr) {
        std::vector<GridPos> affected;
        if (matched->propagate) {
          std::queue<GridPos> q;
          std::unordered_set<std::uint64_t> seen;
          q.push(pos);
          seen.insert(key);
          while (!q.empty()) {
            GridPos cur = q.front();
            q.pop();
            affected.push_back(cur);
            for (const GridPos& n : neighbors8(cur)) {
              const std::uint64_t nk = cell_key(n);
              if (seen.count(nk) > 0) {
                continue;
              }
              auto nit = cells_.find(nk);
              if (nit != cells_.end() && nit->second.surface_id == existing_id) {
                seen.insert(nk);
                q.push(n);
              }
            }
          }
        } else {
          affected.push_back(pos);
        }

        for (const GridPos& target_pos : affected) {
          const std::uint64_t tk = cell_key(target_pos);
          handled.insert(tk);
          if (!matched->burst_damage.empty()) {
            out.bursts.push_back({target_pos, matched->burst_damage, matched->burst_damage_type,
                                  matched->burst_save_ability, matched->burst_save_dc, source_id});
          }
          if (matched->result == "clear" || find_def(matched->result) == nullptr) {
            cells_.erase(tk);
            out.cleared.push_back(target_pos);
          } else {
            ActiveSurfaceCell next = make_cell(target_pos, matched->result, 0, 0);
            cells_[tk] = next;
            out.changed.push_back(next);
          }
        }
        continue;
      }

      // Same surface refreshes duration; different non-interacting surface replaces it.
      handled.insert(key);
      ActiveSurfaceCell next = make_cell(pos, surface_id, duration_rounds, save_dc);
      const bool same = existing_id == surface_id;
      cells_[key] = next;
      if (!same) {
        out.changed.push_back(next);
      }
      continue;
    }

    handled.insert(key);
    ActiveSurfaceCell created = make_cell(pos, surface_id, duration_rounds, save_dc);
    cells_[key] = created;
    out.created.push_back(created);
  }
  return out;
}

std::vector<GridPos> SurfaceLayer::clear_cells(const std::vector<GridPos>& cells) {
  std::vector<GridPos> removed;
  for (const GridPos& pos : cells) {
    const std::uint64_t key = cell_key(pos);
    if (cells_.erase(key) > 0) {
      removed.push_back(pos);
    }
  }
  return removed;
}

std::vector<GridPos> SurfaceLayer::tick_round() {
  std::vector<GridPos> expired;
  for (auto it = cells_.begin(); it != cells_.end();) {
    if (it->second.rounds_remaining > 0) {
      it->second.rounds_remaining -= 1;
      if (it->second.rounds_remaining <= 0) {
        expired.push_back(GridPos{it->second.x, it->second.y});
        it = cells_.erase(it);
        continue;
      }
    }
    ++it;
  }
  return expired;
}

const ActiveSurfaceCell* SurfaceLayer::at(GridPos pos) const {
  auto it = cells_.find(cell_key(pos));
  return it == cells_.end() ? nullptr : &it->second;
}

bool SurfaceLayer::is_difficult(GridPos pos) const {
  const ActiveSurfaceCell* cell = at(pos);
  if (cell == nullptr) {
    return false;
  }
  const SurfaceDef* def = find_def(cell->surface_id);
  return def != nullptr && def->difficult_terrain;
}

bool SurfaceLayer::is_obscured(GridPos pos) const {
  const ActiveSurfaceCell* cell = at(pos);
  if (cell == nullptr) {
    return false;
  }
  const SurfaceDef* def = find_def(cell->surface_id);
  return def != nullptr && def->obscured;
}

std::vector<ActiveSurfaceCell> SurfaceLayer::all_cells() const {
  std::vector<ActiveSurfaceCell> out;
  out.reserve(cells_.size());
  for (const auto& [k, cell] : cells_) {
    (void)k;
    out.push_back(cell);
  }
  std::sort(out.begin(), out.end(), [](const ActiveSurfaceCell& a, const ActiveSurfaceCell& b) {
    return a.y < b.y || (a.y == b.y && a.x < b.x);
  });
  return out;
}

}  // namespace hexcore

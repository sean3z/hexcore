// SPDX-License-Identifier: Apache-2.0
#include "hexcore/models.hpp"

#include "hexcore/assets.hpp"
#include "hexcore/files.hpp"
#include "hexcore/error.hpp"
#include "hexcore/inventory.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <string_view>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string base_key(const std::string& id) {
  const std::string lowered = lower_copy(id);
  const auto pos = lowered.rfind('.');
  return pos == std::string::npos ? lowered : lowered.substr(pos + 1);
}

std::vector<std::string> optional_string_seq(ryml::ConstNodeRef root, const char* key) {
  std::vector<std::string> values;
  if (!yaml_io::has_child(root, key)) {
    return values;
  }
  const auto node = root[ryml::to_csubstr(key)];
  if (!node.is_seq()) {
    throw Error(std::string(key) + " must be a sequence");
  }
  for (ryml::ConstNodeRef child : node.children()) {
    if (!child.has_val()) {
      throw Error(std::string(key) + " entries must be strings");
    }
    values.push_back(yaml_io::as_string(child.val()));
  }
  return values;
}

bool is_hex(char ch) {
  return std::isxdigit(static_cast<unsigned char>(ch)) != 0;
}

void apply_base_defaults(std::string& model, float& scale, float& width, std::string& tint,
                         std::vector<std::string>& keep, bool scale_set, bool width_set,
                         const ModelBase& base) {
  model = looks_like_asset_id(base.path) ? resolve_model_asset(base.path).path : base.path;
  if (!scale_set) {
    scale = base.scale;
  }
  if (!width_set) {
    width = base.width;
  }
  if (tint.empty()) {
    tint = base.tint;
  }
  if (keep.empty()) {
    keep = base.keep;
  }
}

const ModelBase* resolve_base_ref(const ModelCatalog& catalog, const std::string& ref) {
  if (ref.empty() || looks_like_model_path(ref)) {
    return nullptr;
  }
  return resolve_available_base(catalog, ref);
}

void add_asset_root(ModelCatalog& catalog, const fs::path& root) {
  if (root.empty()) {
    return;
  }
  const std::string text = root.lexically_normal().string();
  if (std::find(catalog.asset_roots.begin(), catalog.asset_roots.end(), text) ==
      catalog.asset_roots.end()) {
    catalog.asset_roots.push_back(text);
  }
}

void collect_asset_roots(ModelCatalog& catalog, const fs::path& pack_dir) {
  (void)pack_dir;
  if (const char* assets = std::getenv("HEXCORE_ASSET_ROOT")) {
    if (assets[0] != '\0') {
      add_asset_root(catalog, assets);
      add_asset_root(catalog, fs::path(assets) / "assets");
    }
  }
  if (const char* extras = std::getenv("HEXCORE_EXTRAS_DIR")) {
    if (extras[0] != '\0') {
      add_asset_root(catalog, extras);
    }
  }
}

}  // namespace

bool looks_like_model_path(const std::string& ref) {
  if (ref.empty()) {
    return false;
  }
  if (ref.rfind("res://", 0) == 0) {
    return true;
  }
  if (ref.find('/') != std::string::npos || ref.find('\\') != std::string::npos) {
    return true;
  }
  const std::string lowered = lower_copy(ref);
  return lowered.ends_with(".glb") || lowered.ends_with(".gltf");
}

bool valid_model_tint(const std::string& tint) {
  if (tint.empty()) {
    return true;
  }
  if (tint.front() != '#') {
    return false;
  }
  const std::string hex = tint.substr(1);
  if (hex.size() != 3 && hex.size() != 6 && hex.size() != 8) {
    return false;
  }
  return std::all_of(hex.begin(), hex.end(), is_hex);
}

ModelBase load_model_base_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  auto document = yaml_io::parse_yaml(yaml_io::read_file(path));
  auto schema = yaml_io::parse_yaml(yaml_io::read_file(schema_path));
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  const auto root = document.tree.rootref();
  ModelBase base;
  base.schema_version = yaml_io::require_int(root, "schema_version");
  base.id = yaml_io::require_string(root, "id");
  base.name = yaml_io::require_string(root, "name");
  base.path = yaml_io::optional_string(root, "path", base.id);
  if (base.path.empty()) {
    base.path = base.id;
  }
  base.scale = yaml_io::optional_float(root, "scale", 1.0f);
  yaml_io::require_finite_positive(root, "scale", base.scale);
  base.width = yaml_io::optional_float(root, "width", 1.0f);
  yaml_io::require_finite_positive(root, "width", base.width);
  base.tint = yaml_io::optional_string(root, "tint");
  if (!valid_model_tint(base.tint)) {
    yaml_io::fail(root, "tint", "tint must be #RGB, #RRGGBB, or #RRGGBBAA");
  }
  base.keep = optional_string_seq(root, "keep");
  base.role = yaml_io::optional_string(root, "role", "monster");
  return base;
}

std::vector<ModelFallback> load_model_fallbacks_file(const std::string& path,
                                                     const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  auto document = yaml_io::parse_yaml(yaml_io::read_file(path));
  auto schema = yaml_io::parse_yaml(yaml_io::read_file(schema_path));
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  const auto root = document.tree.rootref();
  std::vector<ModelFallback> entries;
  const auto seq = root["entries"];
  if (!seq.is_seq()) {
    yaml_io::fail(seq, "entries", "entries must be a sequence");
  }
  for (ryml::ConstNodeRef child : seq.children()) {
    if (!child.is_map()) {
      yaml_io::fail(child, "entries", "fallback entries must be maps");
    }
    ModelFallback entry;
    entry.type = yaml_io::optional_string(child, "type");
    entry.size = yaml_io::optional_string(child, "size");
    entry.subtype = yaml_io::optional_string(child, "subtype");
    entry.base = yaml_io::require_string(child, "base");
    entries.push_back(std::move(entry));
  }
  return entries;
}

std::vector<ModelIdFallback> load_model_id_fallbacks(ryml::ConstNodeRef root) {
  std::vector<ModelIdFallback> entries;
  if (!yaml_io::has_child(root, "models")) {
    return entries;
  }
  const auto seq = root["models"];
  if (!seq.is_seq()) {
    yaml_io::fail(seq, "models", "models must be a sequence");
  }
  for (ryml::ConstNodeRef child : seq.children()) {
    if (!child.is_map()) {
      yaml_io::fail(child, "models", "model fallback entries must be maps");
    }
    ModelIdFallback entry;
    entry.id = yaml_io::require_string(child, "id");
    entry.base = yaml_io::require_string(child, "base");
    entries.push_back(std::move(entry));
  }
  return entries;
}

std::vector<ModelIdFallback> load_model_id_fallbacks_file(const std::string& path,
                                                          const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  auto document = yaml_io::parse_yaml(yaml_io::read_file(path));
  auto schema = yaml_io::parse_yaml(yaml_io::read_file(schema_path));
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return load_model_id_fallbacks(document.tree.rootref());
}

ModelCatalog load_model_catalog(const std::string& pack_dir, const std::string& schema_root) {
  ModelCatalog catalog;
  const fs::path pack(pack_dir);
  const fs::path base_dir = pack / "model_bases";
  const std::string base_schema = schema_root + "/model_base.schema.yaml";
  if (directory_exists(base_dir.generic_string()) && file_exists(base_schema)) {
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(base_dir)) {
      if (entry.is_regular_file() &&
          (entry.path().extension() == ".yaml" || entry.path().extension() == ".yml")) {
        files.push_back(entry.path());
      }
    }
    std::sort(files.begin(), files.end());
    for (const fs::path& file : files) {
      ModelBase base = load_model_base_file(file.string(), base_schema);
      catalog.bases[base_key(base.id)] = std::move(base);
    }
  }
  const fs::path fallback_path = pack / "model_fallbacks.yaml";
  const std::string fallback_schema = schema_root + "/model_fallback.schema.yaml";
  if (file_exists(fallback_path.generic_string()) && file_exists(fallback_schema)) {
    catalog.fallbacks = load_model_fallbacks_file(fallback_path.string(), fallback_schema);
    catalog.id_fallbacks = load_model_id_fallbacks_file(fallback_path.string(), fallback_schema);
  }
  collect_asset_roots(catalog, pack);
  return catalog;
}

const ModelBase* find_model_base(const ModelCatalog& catalog, const std::string& id) {
  const auto it = catalog.bases.find(base_key(id));
  if (it == catalog.bases.end()) {
    return nullptr;
  }
  return &it->second;
}

bool extras_model_id(const ModelBase& base) {
  return base.path.find("/extras/") != std::string::npos ||
         base.path.find("\\extras\\") != std::string::npos;
}

bool extras_model_id(const ModelCatalog& catalog, const ModelBase& base) {
  return extras_model_id(base) || !model_id_fallback(catalog, base.id).empty();
}

bool model_asset_exists(const ModelCatalog& catalog, const std::string& ref) {
  if (ref.empty()) {
    return true;
  }
  std::string resolved = ref;
  if (looks_like_asset_id(ref)) {
    const ResolvedAsset asset = resolve_model_asset(ref);
    if (asset.placeholder) {
      return false;
    }
    resolved = asset.path;
  }
  std::string rest = resolved;
  if (rest.rfind("res://", 0) == 0) {
    rest = rest.substr(6);
  }
  std::vector<fs::path> candidates;
  candidates.push_back(fs::path(resolved));
  candidates.push_back(fs::path(rest));
  for (const std::string& root : catalog.asset_roots) {
    candidates.push_back(fs::path(root) / rest);
    if (rest.rfind("assets/", 0) == 0) {
      candidates.push_back(fs::path(root) / rest);
    }
    candidates.push_back(fs::path(root) / "assets" / rest);
    const auto extras_at = rest.find("/extras/");
    if (extras_at != std::string::npos) {
      const std::string after = rest.substr(extras_at + 8);
      candidates.push_back(fs::path(root) / after);
      candidates.push_back(fs::path(root) / "extras" / after);
    }
  }
  if (file_exists(resolved)) {
    return true;
  }
  for (const fs::path& candidate : candidates) {
    std::error_code ec;
    if (!candidate.empty() && (fs::exists(candidate, ec) || file_exists(candidate.generic_string()))) {
      return true;
    }
  }
  return false;
}

std::string model_id_fallback(const ModelCatalog& catalog, const std::string& id) {
  const std::string key = base_key(id);
  for (const ModelIdFallback& entry : catalog.id_fallbacks) {
    if (base_key(entry.id) == key) {
      return entry.base;
    }
  }
  return {};
}

const ModelBase* resolve_available_base(const ModelCatalog& catalog, const std::string& id) {
  const ModelBase* base = find_model_base(catalog, id);
  if (base == nullptr) {
    return nullptr;
  }
  std::string current = base_key(base->id);
  for (int hop = 0; hop < 8; ++hop) {
    if (model_asset_exists(catalog, base->path) || !extras_model_id(catalog, *base)) {
      return base;
    }
    const std::string next = model_id_fallback(catalog, current);
    if (next.empty()) {
      return base;
    }
    const ModelBase* fallback = find_model_base(catalog, next);
    if (fallback == nullptr) {
      return base;
    }
    base = fallback;
    current = base_key(base->id);
  }
  return base;
}

std::string fallback_model_base(const ModelCatalog& catalog, const std::string& type,
                                const std::string& size, const std::string& subtype) {
  const std::string type_key = lower_copy(type);
  const std::string size_key = lower_copy(size);
  const std::string subtype_key = lower_copy(subtype);
  const ModelFallback* best = nullptr;
  int best_score = -1;
  for (const ModelFallback& entry : catalog.fallbacks) {
    int score = 0;
    if (!entry.type.empty() && entry.type != "*") {
      if (lower_copy(entry.type) != type_key) {
        continue;
      }
      score += 4;
    }
    if (!entry.size.empty() && entry.size != "*") {
      if (lower_copy(entry.size) != size_key) {
        continue;
      }
      score += 2;
    }
    if (!entry.subtype.empty() && entry.subtype != "*") {
      if (lower_copy(entry.subtype) != subtype_key) {
        continue;
      }
      score += 1;
    }
    if (score > best_score) {
      best = &entry;
      best_score = score;
    }
  }
  return best == nullptr ? std::string{} : best->base;
}

void resolve_creature_model(Creature& creature, const ModelCatalog& catalog) {
  std::string base_id = creature.model;
  if (base_id.empty()) {
    base_id = fallback_model_base(catalog, creature.type, creature.size, creature.subtype);
  }
  const ModelBase* base = resolve_base_ref(catalog, base_id);
  if (base == nullptr) {
    return;
  }
  apply_base_defaults(creature.model, creature.model_scale, creature.model_width, creature.model_tint,
                      creature.model_keep, creature.model_scale_set, creature.model_width_set, *base);
}

void resolve_npc_model(NpcDef& npc, const ModelCatalog& catalog) {
  if (npc.has_stats) {
    resolve_creature_model(npc.stats, catalog);
  }
  std::string base_id = npc.model;
  if (base_id.empty() && npc.has_stats) {
    npc.model = npc.stats.model;
    if (!npc.model_scale_set) {
      npc.model_scale = npc.stats.model_scale;
    }
    if (!npc.model_width_set) {
      npc.model_width = npc.stats.model_width;
    }
    if (npc.model_tint.empty()) {
      npc.model_tint = npc.stats.model_tint;
    }
    return;
  }
  const ModelBase* base = resolve_base_ref(catalog, base_id);
  if (base == nullptr) {
    return;
  }
  std::vector<std::string> keep;
  apply_base_defaults(npc.model, npc.model_scale, npc.model_width, npc.model_tint, keep,
                      npc.model_scale_set, npc.model_width_set, *base);
  if (npc.has_stats) {
    npc.stats.model = npc.model;
    npc.stats.model_scale = npc.model_scale;
    npc.stats.model_width = npc.model_width;
    if (npc.stats.model_tint.empty()) {
      npc.stats.model_tint = npc.model_tint;
    }
  }
}

void resolve_class_model(ClassDef& class_def, const ModelCatalog& catalog) {
  const ModelBase* base = resolve_base_ref(catalog, class_def.model);
  if (base == nullptr) {
    return;
  }
  class_def.model = looks_like_asset_id(base->path) ? resolve_model_asset(base->path).path : base->path;
  if (class_def.model_tint.empty()) {
    class_def.model_tint = base->tint;
  }
  if (class_def.model_keep.empty()) {
    class_def.model_keep = base->keep;
  }
}

void resolve_race_model(RaceDef& race, const ModelCatalog& catalog) {
  const ModelBase* base = resolve_base_ref(catalog, race.model);
  if (base == nullptr) {
    return;
  }
  race.model = looks_like_asset_id(base->path) ? resolve_model_asset(base->path).path : base->path;
  if (race.model_tint.empty()) {
    race.model_tint = base->tint;
  }
}

void resolve_item_model(ItemDef& item, const ModelCatalog& catalog) {
  if (item.model.empty() || looks_like_model_path(item.model)) {
    return;
  }
  const ModelBase* base = resolve_base_ref(catalog, item.model);
  if (base == nullptr) {
    return;
  }
  item.model = looks_like_asset_id(base->path) ? resolve_model_asset(base->path).path : base->path;
  item.model_scale = base->scale;
}

std::string resolved_item_model_path(const ItemDef& item, const ModelCatalog& catalog) {
  if (item.model.empty()) {
    return {};
  }
  if (looks_like_model_path(item.model)) {
    const ModelBase* named = find_model_base(catalog, item.model);
    if (named != nullptr) {
      const ModelBase* resolved = resolve_available_base(catalog, named->id);
      const std::string path = resolved == nullptr ? named->path : resolved->path;
      return looks_like_asset_id(path) ? resolve_model_asset(path).path : path;
    }
    return item.model;
  }
  const ModelBase* base = resolve_available_base(catalog, item.model);
  if (base == nullptr) {
    return {};
  }
  return looks_like_asset_id(base->path) ? resolve_model_asset(base->path).path : base->path;
}

void resolve_actor_model(Actor& actor, const ModelCatalog& catalog, const std::string& type,
                         const std::string& subtype) {
  std::string base_id = actor.model;
  if (base_id.empty()) {
    base_id = fallback_model_base(catalog, type, actor.size, subtype);
  }
  const ModelBase* base = resolve_base_ref(catalog, base_id);
  if (base == nullptr) {
    if (looks_like_model_path(actor.model) || actor.model.empty()) {
      return;
    }
    return;
  }
  const bool scale_set = actor.model_scale != 1.0f;
  const bool width_set = actor.model_width != 1.0f;
  apply_base_defaults(actor.model, actor.model_scale, actor.model_width, actor.model_tint,
                      actor.model_keep, scale_set, width_set, *base);
}

}  // namespace hexcore

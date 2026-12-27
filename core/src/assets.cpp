// SPDX-License-Identifier: Apache-2.0
#include "hexcore/assets.hpp"

#include "hexcore/content.hpp"
#include "hexcore/files.hpp"
#include "hexcore/models.hpp"
#include "hexcore/sounds.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

std::mutex cache_mutex;
std::string cached_root;
std::unordered_map<std::string, std::string> cached_overrides;
bool overrides_loaded = false;

std::string env_or_empty(const char* name) {
  const char* value = std::getenv(name);
  return value == nullptr ? std::string{} : std::string(value);
}

fs::path override_file_for(const fs::path& root) {
  if (root.empty()) {
    return {};
  }
  const fs::path direct = root / "assets.yaml";
  if (fs::exists(direct)) {
    return direct;
  }
  const fs::path nested = root / "assets" / "assets.yaml";
  if (fs::exists(nested)) {
    return nested;
  }
  return {};
}

std::unordered_map<std::string, std::string> load_overrides(const fs::path& file) {
  std::unordered_map<std::string, std::string> out;
  if (file.empty() || !fs::exists(file)) {
    return out;
  }
  auto document = yaml_io::parse_yaml(yaml_io::read_file(file.string()));
  const std::string schema_root = env_or_empty("HEXCORE_SCHEMA_ROOT");
  if (!schema_root.empty()) {
    const fs::path schema = fs::path(schema_root) / "assets.schema.yaml";
    if (fs::exists(schema)) {
      auto schema_doc = yaml_io::parse_yaml(yaml_io::read_file(schema.string()));
      yaml_io::validate_against_schema(document.tree.rootref(), schema_doc.tree.rootref());
    }
  }
  const auto root = document.tree.rootref();
  if (!root.is_map() || !yaml_io::has_child(root, "assets")) {
    return out;
  }
  const auto assets = root["assets"];
  if (!assets.is_map()) {
    return out;
  }
  for (ryml::ConstNodeRef child : assets.children()) {
    if (!child.has_key() || !child.has_val()) {
      continue;
    }
    out.emplace(yaml_io::as_string(child.key()), yaml_io::as_string(child.val()));
  }
  return out;
}

const std::unordered_map<std::string, std::string>& overrides() {
  std::lock_guard<std::mutex> lock(cache_mutex);
  const std::string root = asset_root_path();
  if (!overrides_loaded || cached_root != root) {
    cached_root = root;
    cached_overrides = load_overrides(override_file_for(root));
    overrides_loaded = true;
  }
  return cached_overrides;
}

AssetKind kind_from_override_path(const std::string& path) {
  if (path.ends_with(".glb") || path.ends_with(".gltf")) {
    return AssetKind::Model;
  }
  if (path.ends_with(".ogg") || path.ends_with(".wav")) {
    return AssetKind::Sound;
  }
  if (path.find("/spells/") != std::string::npos) {
    return AssetKind::Spell;
  }
  if (path.find("/portraits/") != std::string::npos) {
    return AssetKind::Portrait;
  }
  return AssetKind::Icon;
}

std::string peek_yaml_id(const fs::path& path) {
  std::ifstream in(path);
  std::string line;
  while (std::getline(in, line)) {
    if (line.rfind("id:", 0) == 0) {
      std::string value = line.substr(3);
      while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
        value.erase(value.begin());
      }
      if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        value = value.substr(1, value.size() - 2);
      }
      return value;
    }
  }
  return path.stem().string();
}

void add_id(std::unordered_set<std::string>& ids, const std::string& id) {
  if (looks_like_asset_id(id)) {
    ids.insert(id);
  }
}

void collect_yaml_ids(const fs::path& dir, const char* key, std::unordered_set<std::string>& ids) {
  if (!fs::is_directory(dir)) {
    return;
  }
  for (const auto& entry : fs::directory_iterator(dir)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
      continue;
    }
    std::ifstream in(entry.path());
    std::string line;
    const std::string prefix = std::string(key) + ":";
    while (std::getline(in, line)) {
      if (line.rfind(prefix, 0) != 0) {
        continue;
      }
      std::string value = line.substr(prefix.size());
      while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
        value.erase(value.begin());
      }
      add_id(ids, value);
    }
  }
}

}  // namespace

std::string asset_root_path() {
  if (const std::string root = env_or_empty("HEXCORE_ASSET_ROOT"); !root.empty()) {
    return root;
  }
  if (const std::string game = env_or_empty("HEXCORE_GAME_ROOT"); !game.empty()) {
    return game;
  }
  return {};
}

bool looks_like_asset_id(const std::string& ref) {
  if (ref.empty() || ref.rfind("res://", 0) == 0 || ref.rfind("user://", 0) == 0) {
    return false;
  }
  return ref.find('/') == std::string::npos && ref.find('\\') == std::string::npos &&
         ref.find('.') == std::string::npos;
}

AssetKind infer_asset_kind(const std::string& id) {
  if (id.rfind("portrait_", 0) == 0) {
    return AssetKind::Portrait;
  }
  if (id.rfind("sfx_", 0) == 0 || id.rfind("audio_", 0) == 0) {
    return AssetKind::Sound;
  }
  const auto& map = overrides();
  const auto found = map.find(id);
  if (found != map.end()) {
    return kind_from_override_path(found->second);
  }
  if (asset_file_exists(convention_asset_path(AssetKind::Model, id))) {
    return AssetKind::Model;
  }
  if (asset_file_exists(convention_asset_path(AssetKind::Spell, id))) {
    return AssetKind::Spell;
  }
  if (asset_file_exists(convention_asset_path(AssetKind::Sound, id))) {
    return AssetKind::Sound;
  }
  if (asset_file_exists(convention_asset_path(AssetKind::Portrait, id, "portraits"))) {
    return AssetKind::Portrait;
  }
  return AssetKind::Icon;
}

std::string convention_asset_path(AssetKind kind, const std::string& id,
                                  const std::string& icon_kind) {
  switch (kind) {
    case AssetKind::Model:
      return "res://assets/models/" + id + ".glb";
    case AssetKind::Spell:
      return "res://assets/spells/" + id + ".png";
    case AssetKind::Portrait:
      return "res://assets/icons/portraits/" + id + ".png";
    case AssetKind::Sound:
      return "res://assets/sounds/" + id + ".ogg";
    case AssetKind::Icon:
    case AssetKind::Auto:
    default: {
      const std::string folder = icon_kind.empty() ? "ui" : icon_kind;
      return "res://assets/icons/" + folder + "/" + id + ".png";
    }
  }
}

std::string placeholder_asset_path(AssetKind kind) {
  switch (kind) {
    case AssetKind::Model:
      return "res://assets/placeholders/model.glb";
    case AssetKind::Sound:
      return "res://assets/placeholders/sound.ogg";
    case AssetKind::Spell:
      return "res://assets/placeholders/spell.png";
    case AssetKind::Portrait:
    case AssetKind::Icon:
    case AssetKind::Auto:
    default:
      return "res://assets/placeholders/icon.png";
  }
}

bool asset_file_exists(const std::string& res_path) {
  if (res_path.empty()) {
    return false;
  }
  if (file_exists(res_path)) {
    return true;
  }
  const std::string root = asset_root_path();
  if (root.empty()) {
    return false;
  }
  std::string rest = res_path;
  if (rest.rfind("res://", 0) == 0) {
    rest = rest.substr(6);
  }
  if (file_exists(path_join(root, rest))) {
    return true;
  }
  if (rest.rfind("assets/", 0) == 0 && file_exists(path_join(root, rest.substr(7)))) {
    return true;
  }
  return false;
}

ResolvedAsset resolve_asset(const std::string& id, AssetKind kind, const std::string& icon_kind) {
  ResolvedAsset resolved;
  resolved.id = id;
  if (id.empty()) {
    return resolved;
  }
  if (!looks_like_asset_id(id)) {
    resolved.path = id;
    resolved.found = asset_file_exists(id);
    resolved.kind = kind;
    return resolved;
  }

  const auto& map = overrides();
  const auto found = map.find(id);
  if (found != map.end()) {
    resolved.path = found->second;
    resolved.kind = kind == AssetKind::Auto ? kind_from_override_path(found->second) : kind;
    resolved.found = asset_file_exists(resolved.path);
    if (!resolved.found) {
      resolved.placeholder = true;
      resolved.warning = "missing asset: " + id;
      resolved.path = placeholder_asset_path(resolved.kind);
    }
    return resolved;
  }

  resolved.kind = kind == AssetKind::Auto ? infer_asset_kind(id) : kind;
  resolved.path = convention_asset_path(resolved.kind, id, icon_kind);
  resolved.found = asset_file_exists(resolved.path);
  if (!resolved.found) {
    resolved.placeholder = true;
    resolved.warning = "missing asset: " + id;
    resolved.path = placeholder_asset_path(resolved.kind);
  }
  return resolved;
}

ResolvedAsset resolve_model_asset(const std::string& model_id) {
  if (model_id.empty()) {
    return {};
  }
  if (!looks_like_asset_id(model_id)) {
    ResolvedAsset resolved;
    resolved.id = model_id;
    resolved.path = model_id;
    resolved.kind = AssetKind::Model;
    resolved.found = asset_file_exists(model_id);
    return resolved;
  }
  return resolve_asset(model_id, AssetKind::Model);
}

std::string resolve_asset_ref(const std::string& pack_dir, const std::string& ref) {
  (void)pack_dir;
  if (!looks_like_asset_id(ref)) {
    return ref;
  }
  return resolve_asset(ref).path;
}

void clear_asset_cache() {
  std::lock_guard<std::mutex> lock(cache_mutex);
  cached_root.clear();
  cached_overrides.clear();
  overrides_loaded = false;
}

std::vector<std::string> find_missing_assets() {
  std::unordered_set<std::string> ids;
  const std::string data_root = env_or_empty("HEXCORE_DATA_ROOT");
  const std::string schema_root = env_or_empty("HEXCORE_SCHEMA_ROOT");
  fs::path srd = data_root.empty() ? fs::path("data/srd51") : fs::path(data_root) / "srd51";
  if (!schema_root.empty() && fs::exists(srd)) {
    try {
      const ModelCatalog catalog = load_model_catalog(srd.string(), schema_root);
      for (const auto& [id, base] : catalog.bases) {
        (void)base;
        add_id(ids, id);
      }
    } catch (const std::exception&) {
    }
    collect_yaml_ids(srd / "creatures", "portrait", ids);
    collect_yaml_ids(srd / "characters", "portrait", ids);
    collect_yaml_ids(srd / "creatures", "model", ids);
    collect_yaml_ids(srd / "classes", "model", ids);
    collect_yaml_ids(srd / "races", "model", ids);
    collect_yaml_ids(srd / "items", "model", ids);
    if (fs::is_directory(srd / "spells")) {
      for (const auto& entry : fs::directory_iterator(srd / "spells")) {
        if (entry.is_regular_file() && entry.path().extension() == ".yaml") {
          add_id(ids, peek_yaml_id(entry.path()));
        }
      }
    }
    const fs::path sounds = srd / "sounds.yaml";
    const fs::path sounds_schema = fs::path(schema_root) / "sounds.schema.yaml";
    if (fs::exists(sounds) && fs::exists(sounds_schema)) {
      try {
        const SoundMap map =
            load_sound_map_yaml(yaml_io::read_file(sounds.string()), yaml_io::read_file(sounds_schema.string()));
        for (const SoundCue& cue : map.cues) {
          for (const std::string& file : cue.files) {
            add_id(ids, file);
          }
        }
      } catch (const std::exception&) {
      }
    }
  }

  const std::string campaign = env_or_empty("HEXCORE_CAMPAIGN_ROOT");
  if (!campaign.empty()) {
    collect_yaml_ids(fs::path(campaign) / "npcs", "portrait", ids);
    collect_yaml_ids(fs::path(campaign) / "creatures", "portrait", ids);
    collect_yaml_ids(fs::path(campaign) / "creatures", "model", ids);
  }

  std::vector<std::string> missing;
  for (const std::string& id : ids) {
    const ResolvedAsset resolved = resolve_asset(id);
    if (!resolved.found) {
      missing.push_back(id);
    }
  }
  std::sort(missing.begin(), missing.end());
  return missing;
}

}  // namespace hexcore

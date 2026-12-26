// SPDX-License-Identifier: Apache-2.0
#include "hexcore/assets.hpp"

#include "hexcore/models.hpp"
#include "yaml_io.hpp"

#include <filesystem>
#include <mutex>
#include <unordered_map>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

std::mutex cache_mutex;
std::unordered_map<std::string, std::unordered_map<std::string, std::string>> cache;

fs::path find_asset_map(const fs::path& start) {
  fs::path walk = start;
  for (int i = 0; i < 6 && !walk.empty(); ++i) {
    const fs::path direct = walk / "asset_ids.yaml";
    if (fs::exists(direct)) {
      return direct;
    }
    const fs::path nested = walk / "srd51" / "asset_ids.yaml";
    if (fs::exists(nested)) {
      return nested;
    }
    if (!walk.has_parent_path() || walk == walk.parent_path()) {
      break;
    }
    walk = walk.parent_path();
  }
  return {};
}

std::unordered_map<std::string, std::string> load_map(const fs::path& file) {
  std::unordered_map<std::string, std::string> out;
  if (file.empty() || !fs::exists(file)) {
    return out;
  }
  auto document = yaml_io::parse_yaml(yaml_io::read_file(file.string()));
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

const std::unordered_map<std::string, std::string>& cached_map(const std::string& pack_dir) {
  std::lock_guard<std::mutex> lock(cache_mutex);
  auto found = cache.find(pack_dir);
  if (found != cache.end()) {
    return found->second;
  }
  const fs::path file = find_asset_map(pack_dir);
  auto inserted = cache.emplace(pack_dir, load_map(file));
  return inserted.first->second;
}

}  // namespace

bool looks_like_asset_id(const std::string& ref) {
  if (ref.empty() || ref.rfind("res://", 0) == 0 || ref.rfind("user://", 0) == 0) {
    return false;
  }
  return ref.find('/') == std::string::npos && ref.find('\\') == std::string::npos &&
         ref.find('.') == std::string::npos;
}

std::string resolve_asset_ref(const std::string& pack_dir, const std::string& ref) {
  if (!looks_like_asset_id(ref)) {
    return ref;
  }
  const auto& map = cached_map(pack_dir);
  const auto found = map.find(ref);
  if (found != map.end()) {
    return found->second;
  }
  try {
    fs::path schema = fs::path(pack_dir);
    for (int i = 0; i < 5 && !schema.empty(); ++i) {
      const fs::path candidate = schema / "schemas" / "v1";
      if (fs::exists(candidate / "model_base.schema.yaml")) {
        const ModelCatalog catalog = load_model_catalog(pack_dir, candidate.string());
        if (const ModelBase* base = find_model_base(catalog, ref)) {
          return base->path;
        }
        break;
      }
      if (!schema.has_parent_path() || schema == schema.parent_path()) {
        break;
      }
      schema = schema.parent_path();
    }
  } catch (const std::exception&) {
  }
  return ref;
}

}  // namespace hexcore

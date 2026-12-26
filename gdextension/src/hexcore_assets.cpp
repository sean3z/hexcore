// SPDX-License-Identifier: Apache-2.0
#include "hexcore_assets.h"

#include "hexcore/assets.hpp"
#include "hexcore/pack.hpp"

#include <godot_cpp/core/class_db.hpp>

#include <filesystem>

using namespace godot;

void HexcoreAssets::_bind_methods() {
  ClassDB::bind_method(D_METHOD("resolve", "asset_id"), &HexcoreAssets::resolve);
  ClassDB::bind_method(D_METHOD("resolve_model", "model_id"), &HexcoreAssets::resolve_model);
}

String HexcoreAssets::resolve(const String& asset_id) const {
  const std::string ref(asset_id.utf8().get_data());
  const hexcore::MountedPack mount = hexcore::active_mount();
  std::string pack_dir = "data/srd51";
  if (!mount.data_root.empty()) {
    pack_dir = (std::filesystem::path(mount.data_root) / "srd51").string();
  } else if (std::filesystem::exists("data/srd51/asset_ids.yaml")) {
    pack_dir = "data/srd51";
  } else if (std::filesystem::exists("../data/srd51/asset_ids.yaml")) {
    pack_dir = "../data/srd51";
  }
  return String(hexcore::resolve_asset_ref(pack_dir, ref).c_str());
}

String HexcoreAssets::resolve_model(const String& model_id) const {
  const String resolved = resolve(model_id);
  if (resolved.begins_with("res://") || resolved.begins_with("user://")) {
    return resolved;
  }
  return resolved;
}

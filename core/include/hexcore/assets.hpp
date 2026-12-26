// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>
#include <vector>

namespace hexcore {

enum class AssetKind { Auto, Model, Spell, Icon, Portrait, Sound };

struct ResolvedAsset {
  std::string id;
  std::string path;
  AssetKind kind = AssetKind::Auto;
  bool found = false;
  bool placeholder = false;
  std::string warning;
};

// Folder convention under the consumer asset root:
//   models:     res://assets/models/<id>.glb
//   spells:     res://assets/spells/<id>.png
//   portraits:  res://assets/icons/portraits/<id>.png
//   icons:      res://assets/icons/<kind>/<id>.png
//   sounds:     res://assets/sounds/<id>.ogg
// Optional overrides live in $HEXCORE_ASSET_ROOT/assets.yaml.
std::string asset_root_path();
std::string convention_asset_path(AssetKind kind, const std::string& id,
                                  const std::string& icon_kind = {});
std::string placeholder_asset_path(AssetKind kind);
AssetKind infer_asset_kind(const std::string& id);
ResolvedAsset resolve_asset(const std::string& id, AssetKind kind = AssetKind::Auto,
                            const std::string& icon_kind = {});
ResolvedAsset resolve_model_asset(const std::string& model_id);
std::vector<std::string> find_missing_assets();
void clear_asset_cache();

// Resolve a content ref. Explicit res:// and user:// paths pass through.
// Ids resolve through the convention, override map, or a placeholder.
std::string resolve_asset_ref(const std::string& pack_dir, const std::string& ref);
bool looks_like_asset_id(const std::string& ref);
bool asset_file_exists(const std::string& res_path);

}  // namespace hexcore

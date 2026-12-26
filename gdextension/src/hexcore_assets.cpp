// SPDX-License-Identifier: Apache-2.0
#include "hexcore_assets.h"

#include "hexcore/assets.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

namespace {

String warn_and_return(const hexcore::ResolvedAsset& resolved) {
  if (!resolved.warning.empty()) {
    UtilityFunctions::push_warning(String(resolved.warning.c_str()));
  }
  return String(resolved.path.c_str());
}

}  // namespace

void HexcoreAssets::_bind_methods() {
  ClassDB::bind_method(D_METHOD("resolve", "asset_id"), &HexcoreAssets::resolve);
  ClassDB::bind_method(D_METHOD("resolve_model", "model_id"), &HexcoreAssets::resolve_model);
  ClassDB::bind_method(D_METHOD("resolve_icon", "kind", "asset_id"), &HexcoreAssets::resolve_icon);
  ClassDB::bind_method(D_METHOD("find_missing"), &HexcoreAssets::find_missing);
}

String HexcoreAssets::resolve(const String& asset_id) const {
  return warn_and_return(hexcore::resolve_asset(std::string(asset_id.utf8().get_data())));
}

String HexcoreAssets::resolve_model(const String& model_id) const {
  return warn_and_return(hexcore::resolve_model_asset(std::string(model_id.utf8().get_data())));
}

String HexcoreAssets::resolve_icon(const String& kind, const String& asset_id) const {
  return warn_and_return(hexcore::resolve_asset(std::string(asset_id.utf8().get_data()),
                                                hexcore::AssetKind::Icon,
                                                std::string(kind.utf8().get_data())));
}

PackedStringArray HexcoreAssets::find_missing() const {
  PackedStringArray out;
  for (const std::string& id : hexcore::find_missing_assets()) {
    out.push_back(String(id.c_str()));
  }
  return out;
}

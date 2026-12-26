// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/assets.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

namespace fs = std::filesystem;

void write_file(const fs::path& path) {
  fs::create_directories(path.parent_path());
  std::ofstream out(path);
  out << "asset";
}

}  // namespace

void test_assets() {
  using namespace hexcore;

  const fs::path root = fs::temp_directory_path() / "hexcore-asset-test";
  fs::remove_all(root);
  write_file(root / "assets" / "models" / "goblin.glb");
  write_file(root / "assets" / "spells" / "fire_bolt.png");
  write_file(root / "assets" / "icons" / "portraits" / "portrait_goblin.png");
  write_file(root / "assets" / "icons" / "items" / "longsword.png");
  write_file(root / "assets" / "sounds" / "sfx_hit_punch_01.ogg");
  write_file(root / "assets" / "kaykit" / "adventurers" / "Rogue_Hooded.glb");

  setenv("HEXCORE_ASSET_ROOT", root.string().c_str(), 1);
  setenv("HEXCORE_SCHEMA_ROOT", (std::string(HEXCORE_SOURCE_DIR) + "/schemas/v1").c_str(), 1);
  setenv("HEXCORE_DATA_ROOT", (std::string(HEXCORE_SOURCE_DIR) + "/data").c_str(), 1);
  clear_asset_cache();

  CHECK_EQ(convention_asset_path(AssetKind::Model, "goblin"), "res://assets/models/goblin.glb");
  CHECK_EQ(convention_asset_path(AssetKind::Spell, "fire_bolt"), "res://assets/spells/fire_bolt.png");
  CHECK_EQ(convention_asset_path(AssetKind::Portrait, "portrait_goblin"),
           "res://assets/icons/portraits/portrait_goblin.png");
  CHECK_EQ(convention_asset_path(AssetKind::Icon, "longsword", "items"),
           "res://assets/icons/items/longsword.png");
  CHECK_EQ(convention_asset_path(AssetKind::Sound, "sfx_hit_punch_01"),
           "res://assets/sounds/sfx_hit_punch_01.ogg");

  const ResolvedAsset model = resolve_model_asset("goblin");
  CHECK(model.found);
  CHECK(!model.placeholder);
  CHECK_EQ(model.path, "res://assets/models/goblin.glb");

  const ResolvedAsset spell = resolve_asset("fire_bolt", AssetKind::Spell);
  CHECK(spell.found);
  CHECK_EQ(spell.path, "res://assets/spells/fire_bolt.png");

  const ResolvedAsset portrait = resolve_asset("portrait_goblin");
  CHECK(portrait.found);
  CHECK_EQ(portrait.path, "res://assets/icons/portraits/portrait_goblin.png");

  const ResolvedAsset sound = resolve_asset("sfx_hit_punch_01");
  CHECK(sound.found);
  CHECK_EQ(sound.path, "res://assets/sounds/sfx_hit_punch_01.ogg");

  const ResolvedAsset icon = resolve_asset("longsword", AssetKind::Icon, "items");
  CHECK(icon.found);
  CHECK_EQ(icon.path, "res://assets/icons/items/longsword.png");

  {
    std::ofstream overrides(root / "assets.yaml");
    overrides << "schema_version: 1\nassets:\n  goblin: res://assets/kaykit/adventurers/"
                 "Rogue_Hooded.glb\n";
  }
  clear_asset_cache();
  const ResolvedAsset overridden = resolve_model_asset("goblin");
  CHECK(overridden.found);
  CHECK_EQ(overridden.path, "res://assets/kaykit/adventurers/Rogue_Hooded.glb");

  const ResolvedAsset missing = resolve_asset("portrait_missing_skull");
  CHECK(!missing.found);
  CHECK(missing.placeholder);
  CHECK_EQ(missing.path, "res://assets/placeholders/icon.png");
  CHECK(!missing.warning.empty());

  const ResolvedAsset missing_model = resolve_model_asset("no_such_model");
  CHECK(missing_model.placeholder);
  CHECK_EQ(missing_model.path, "res://assets/placeholders/model.glb");

  const auto missing_ids = find_missing_assets();
  CHECK(!missing_ids.empty());
  bool saw_goblin = false;
  bool saw_portrait = false;
  bool saw_fire_bolt = false;
  bool saw_hit = false;
  for (const std::string& id : missing_ids) {
    if (id == "goblin") {
      saw_goblin = true;
    }
    if (id == "portrait_goblin") {
      saw_portrait = true;
    }
    if (id == "fire_bolt") {
      saw_fire_bolt = true;
    }
    if (id == "sfx_hit_punch_01") {
      saw_hit = true;
    }
  }
  CHECK(!saw_goblin);
  CHECK(!saw_portrait);
  CHECK(!saw_fire_bolt);
  CHECK(!saw_hit);

  fs::remove_all(root);
  unsetenv("HEXCORE_ASSET_ROOT");
  clear_asset_cache();
}

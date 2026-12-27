// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/lint.hpp"
#include "hexcore/hxpak.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/zip_io.hpp"

#include <cstdlib>

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::filesystem::path make_temp(const std::string& name) {
  const auto dir = std::filesystem::temp_directory_path() / ("hexcore-" + name);
  std::filesystem::remove_all(dir);
  std::filesystem::create_directories(dir);
  return dir;
}

void write_text(const std::filesystem::path& path, const std::string& text) {
  std::filesystem::create_directories(path.parent_path());
  std::ofstream out(path);
  out << text;
}

}  // namespace

void test_pack() {
  using namespace hexcore;
  const std::string root = HEXCORE_SOURCE_DIR;

  const auto packs = discover_packs(default_campaign_search_dirs(root));
  bool found_manor = false;
  for (const PackInfo& pack : packs) {
    if (pack.id == "briarwatch_manor") {
      found_manor = true;
      CHECK(pack.ok);
    }
  }
  CHECK(found_manor);

  bool found_den = false;
  for (const PackInfo& pack : packs) {
    if (pack.id == "goblin_den") {
      found_den = true;
      CHECK(pack.ok);
      CHECK_EQ(pack.theme, "parchment");
    }
    if (pack.id == "briarwatch_manor") {
      CHECK_EQ(pack.theme, "gothic");
    }
  }
  CHECK(found_den);

  const auto omitted = resolve_campaign_theme(root, root + "/tests/fixtures/briarwatch_manor", "");
  CHECK(omitted.error.empty());
  CHECK(omitted.id.empty());
  CHECK(omitted.path.empty());
  const auto parchment = resolve_campaign_theme(root, root + "/tests/fixtures/goblin_den", "parchment");
  CHECK(parchment.error.empty());
  CHECK_EQ(parchment.id, "parchment");
  CHECK(parchment.path.empty());
  const auto unknown = resolve_campaign_theme(root, root + "/tests/fixtures/goblin_den", "neon");
  CHECK(unknown.error.empty());
  CHECK_EQ(unknown.id, "neon");
  const auto traversal = resolve_campaign_theme(root, root + "/tests/fixtures/goblin_den", "../secret.tres");
  CHECK(!traversal.error.empty());

  const auto cache = make_temp("pack-mount");
  const MountedPack mounted =
      mount_campaign_pack(root, root + "/tests/fixtures/briarwatch_manor", cache.string());
  CHECK(std::filesystem::exists(mounted.data_root + "/srd51/campaigns/briarwatch_manor.yaml"));
  CHECK(std::filesystem::exists(mounted.data_root + "/srd51/creatures/briar_steward.yaml"));
  CHECK(std::filesystem::exists(mounted.models_root + "/briar_steward.glb"));
  CHECK_EQ(mounted.theme, "gothic");
  CHECK(mounted.theme_path.empty());

  const auto den_cache = make_temp("pack-den-mount");
  const MountedPack den_mounted =
      mount_campaign_pack(root, root + "/tests/fixtures/goblin_den", den_cache.string());
  CHECK_EQ(den_mounted.theme, "parchment");
  CHECK(den_mounted.theme_path.empty());

  const DiagnosticBag lint = lint_campaign_pack(root, root + "/tests/fixtures/briarwatch_manor");
  CHECK(!lint.has_errors());
  const DiagnosticBag den_lint = lint_campaign_pack(root, root + "/tests/fixtures/goblin_den");
  CHECK(!den_lint.has_errors());

  const auto zip_dir = make_temp("pack-zip-src");
  const auto zip_path = zip_dir / "briarwatch_manor.zip";
  write_zip_archive(root + "/tests/fixtures/briarwatch_manor", zip_path.string());
  const auto zip_cache = make_temp("pack-zip-mount");
  const MountedPack zipped = mount_campaign_pack(root, zip_path.string(), zip_cache.string());
  CHECK(std::filesystem::exists(zipped.data_root + "/srd51/encounters/manor_entry_hall.yaml"));
  const auto zip_packs = discover_packs({zip_dir.string()});
  CHECK(!zip_packs.empty());
  CHECK(zip_packs.front().zip);

  const auto override_dir = make_temp("pack-override");
  const auto pack_dir = override_dir / "override_pack";
  std::filesystem::create_directories(pack_dir / "campaigns");
  std::filesystem::create_directories(pack_dir / "creatures");
  write_text(pack_dir / "pack.yaml",
             "schema_version: 1\nid: override_pack\nname: Override Pack\ncampaign: campaigns/mini.yaml\n");
  write_text(pack_dir / "campaigns" / "mini.yaml",
             "schema_version: 1\nid: override.campaign\nname: Mini\nstart_room: hall\nrooms:\n  - id: hall\n    name: Hall\n    encounter: srd51/encounters/sample_skirmish.yaml\n    entries:\n      - id: start\n        x: 1\n        y: 1\ndoors: []\n");
  std::ifstream goblin_in(root + "/data/srd51/creatures/goblin.yaml");
  std::string goblin((std::istreambuf_iterator<char>(goblin_in)), std::istreambuf_iterator<char>());
  const auto hp = goblin.find("hit_points:");
  CHECK(hp != std::string::npos);
  goblin.replace(hp, std::string("hit_points: 7").size(), "hit_points: 9");
  write_text(pack_dir / "creatures" / "goblin.yaml", goblin);
  const auto override_cache = make_temp("pack-override-mount");
  const MountedPack overridden =
      mount_campaign_pack(root, pack_dir.string(), override_cache.string());
  std::ifstream merged(overridden.data_root + "/srd51/creatures/goblin.yaml");
  std::string merged_text((std::istreambuf_iterator<char>(merged)), std::istreambuf_iterator<char>());
  CHECK(merged_text.find("hit_points: 9") != std::string::npos);

  const auto broken_dir = make_temp("pack-broken");
  const auto broken = broken_dir / "broken_pack";
  std::filesystem::create_directories(broken / "campaigns");
  write_text(broken / "pack.yaml",
             "schema_version: 1\nid: broken_pack\nname: Broken\ncampaign: campaigns/missing.yaml\n");
  const DiagnosticBag broken_lint = lint_campaign_pack(root, broken.string());
  CHECK(broken_lint.has_errors());

  const auto no_manifest_dir = make_temp("pack-no-manifest");
  const auto no_manifest = no_manifest_dir / "no_manifest";
  std::filesystem::create_directories(no_manifest / "campaigns");
  write_text(no_manifest / "campaigns" / "mini.yaml",
             "schema_version: 1\nid: x\nname: X\nstart_room: hall\nrooms: []\ndoors: []\n");
  const PackInfo missing = read_pack_info(no_manifest.string());
  CHECK(!missing.ok);
  const auto missing_lint = lint_path(no_manifest.string());
  CHECK(missing_lint.has_value());
  CHECK(missing_lint->has_errors());

  const auto dup_dir = make_temp("pack-dup");
  const auto first = dup_dir / "a_pack";
  const auto second = dup_dir / "b_pack";
  for (const auto& dir : {first, second}) {
    std::filesystem::create_directories(dir);
    write_text(dir / "pack.yaml",
               "schema_version: 1\nid: same_id\nname: Same\ncampaign: campaigns/mini.yaml\n");
  }
  const auto dups = discover_packs({dup_dir.string()});
  CHECK_EQ(dups.size(), 2u);
  CHECK(!dups.front().duplicate);
  CHECK(dups.back().duplicate);

  const auto same_dir_twice = discover_packs({dup_dir.string(), dup_dir.string() + "/."});
  CHECK_EQ(same_dir_twice.size(), 2u);
  CHECK(!same_dir_twice.front().duplicate);
  CHECK(same_dir_twice.back().duplicate);

  const auto alias_dir = make_temp("pack-alias");
  const auto alias_target = alias_dir / "packs";
  std::filesystem::create_directories(alias_target / "only_pack");
  write_text(alias_target / "only_pack" / "pack.yaml",
             "schema_version: 1\nid: only_pack\nname: Only\ncampaign: campaigns/mini.yaml\n");
  const auto alias_link = alias_dir / "packs_link";
  std::error_code link_ec;
  std::filesystem::create_directory_symlink(alias_target, alias_link, link_ec);
  if (!link_ec) {
    const auto aliased = discover_packs({alias_target.string(), alias_link.string()});
    CHECK_EQ(aliased.size(), 1u);
    CHECK(!aliased.front().duplicate);
    CHECK_EQ(aliased.front().id, "only_pack");
  }

  const auto search_root = make_temp("pack-search-root");
  std::filesystem::create_directories(search_root / "data" / "srd51");
  std::filesystem::create_directories(search_root / "schemas" / "v1");
  std::filesystem::create_directories(search_root / "campaigns");
  const auto search_dirs =
      default_campaign_search_dirs(search_root.string(), search_root.string());
  int campaigns_hits = 0;
  for (const std::string& dir : search_dirs) {
    if (std::filesystem::path(dir).filename() == "campaigns" &&
        std::filesystem::path(dir).parent_path().filename() == search_root.filename()) {
      ++campaigns_hits;
    }
  }
  CHECK_EQ(campaigns_hits, 1);

  const auto ratio_dir = make_temp("pack-ratio");
  const auto ratio_src = ratio_dir / "src";
  std::filesystem::create_directories(ratio_src);
  {
    std::ofstream zeros(ratio_src / "zeros.bin", std::ios::binary);
    std::string block(2 * 1024 * 1024, '\0');
    zeros.write(block.data(), static_cast<std::streamsize>(block.size()));
  }
  const auto ratio_zip = ratio_dir / "ratio.zip";
  write_zip_archive(ratio_src.string(), ratio_zip.string());
  bool ratio_threw = false;
  try {
    extract_zip_archive(ratio_zip.string(), (ratio_dir / "out").string());
  } catch (const std::exception& ex) {
    ratio_threw = std::string(ex.what()).find("compression ratio") != std::string::npos;
  }
  CHECK(ratio_threw);

  const auto theme_dir = make_temp("pack-theme");
  const auto theme_pack = theme_dir / "theme_pack";
  std::filesystem::create_directories(theme_pack / "campaigns");
  std::filesystem::create_directories(theme_pack / "ui");
  write_text(theme_pack / "pack.yaml",
             "schema_version: 1\nid: theme_pack\nname: Theme Pack\ncampaign: campaigns/mini.yaml\ntheme: ui/custom.tres\n");
  write_text(theme_pack / "campaigns" / "mini.yaml",
             "schema_version: 1\nid: theme.campaign\nname: Mini\nstart_room: hall\nrooms:\n  - id: hall\n    name: Hall\n    encounter: srd51/encounters/sample_skirmish.yaml\n    entries:\n      - id: start\n        x: 1\n        y: 1\ndoors: []\n");
  write_text(theme_pack / "ui" / "custom.tres", "[gd_resource type=\"Theme\" format=3]\n");
  const auto theme_cache = make_temp("pack-theme-mount");
  const MountedPack custom = mount_campaign_pack(root, theme_pack.string(), theme_cache.string());
  CHECK_EQ(custom.theme, "ui/custom.tres");
  CHECK(std::filesystem::exists(custom.theme_path));
  const DiagnosticBag custom_lint = lint_campaign_pack(root, theme_pack.string());
  CHECK(!custom_lint.has_errors());

  write_text(theme_pack / "pack.yaml",
             "schema_version: 1\nid: theme_pack\nname: Theme Pack\ncampaign: campaigns/mini.yaml\ntheme: missing_theme\n");
  const DiagnosticBag bad_id = lint_campaign_pack(root, theme_pack.string());
  CHECK(!bad_id.has_errors());

  write_text(theme_pack / "pack.yaml",
             "schema_version: 1\nid: theme_pack\nname: Theme Pack\ncampaign: campaigns/mini.yaml\ntheme: ui/missing.tres\n");
  const DiagnosticBag bad_path = lint_campaign_pack(root, theme_pack.string());
  CHECK(bad_path.has_errors());
  CHECK(bad_path.format_all().find("theme file missing") != std::string::npos);

  const auto scene_dir = make_temp("map-scene-security");
  const std::string shipped = root;
  write_text(scene_dir / "ok.tscn",
             "[gd_scene format=3]\n\n[ext_resource type=\"PackedScene\" path=\"res://assets/kaykit/dungeon/wall.gltf.glb\" id=\"1\"]\n\n[node name=\"Root\" type=\"Node3D\"]\n");
  CHECK(validate_map_scene((scene_dir / "ok.tscn").string(), scene_dir.string(), shipped).empty());

  write_text(scene_dir / "script.tscn",
             "[gd_scene format=3]\n\n[ext_resource type=\"Script\" path=\"res://maps/evil.gd\" id=\"1\"]\n\n[node name=\"Root\" type=\"Node3D\"]\nscript = ExtResource(\"1\")\n");
  CHECK(!validate_map_scene((scene_dir / "script.tscn").string(), scene_dir.string(), shipped).empty());

  write_text(scene_dir / "gdscript.tscn",
             "[gd_scene format=3]\n\n[sub_resource type=\"GDScript\" id=\"GDScript_1\"]\n\n[node name=\"Root\" type=\"Node3D\"]\n");
  CHECK(!validate_map_scene((scene_dir / "gdscript.tscn").string(), scene_dir.string(), shipped).empty());

  write_text(scene_dir / "csharp.tscn",
             "[gd_scene format=3]\n\n[ext_resource type=\"CSharpScript\" path=\"res://assets/evil.cs\" id=\"1\"]\n\n[node name=\"Root\" type=\"Node3D\"]\n");
  CHECK(!validate_map_scene((scene_dir / "csharp.tscn").string(), scene_dir.string(), shipped).empty());

  write_text(scene_dir / "outside.tscn",
             "[gd_scene format=3]\n\n[ext_resource type=\"PackedScene\" path=\"/tmp/outside.tscn\" id=\"1\"]\n\n[node name=\"Root\" type=\"Node3D\"]\n");
  CHECK(!validate_map_scene((scene_dir / "outside.tscn").string(), scene_dir.string(), shipped).empty());

  {
    std::ofstream binary(scene_dir / "binary.tscn", std::ios::binary);
    binary << "RSRC" << std::string(8, '\0');
  }
  CHECK(!validate_map_scene((scene_dir / "binary.tscn").string(), scene_dir.string(), shipped).empty());
  write_text(scene_dir / "binary.scn", "not a text scene");
  CHECK(!validate_map_scene((scene_dir / "binary.scn").string(), scene_dir.string(), shipped).empty());

  set_active_campaign_pack("");
  const MountedPack plain = load_plain_content(root, root + "/data");
  CHECK(!plain.modded);
  CHECK_EQ(plain.pack_id, "plain");
  CHECK(std::filesystem::exists(plain.data_root + "/srd51/creatures/goblin.yaml"));
  CHECK(std::filesystem::exists(resolve_rules_path(plain.data_root)));
  CHECK_EQ(play_data_root(root + "/data"), plain.data_root);
  CHECK(active_campaign_pack().empty());

  DiceEngine dice(3);
  Encounter encounter(dice);
  encounter.load_from_data_root(root + "/data", "srd51/encounters/sample_skirmish.yaml");
  encounter.start();
  CHECK(encounter.started());

  const auto loose = make_temp("plain-folders");
  const auto loose_data = loose / "data";
  std::filesystem::create_directories(loose_data);
  for (const auto& entry : std::filesystem::directory_iterator(root + "/data/srd51")) {
    std::filesystem::copy(entry.path(), loose_data / entry.path().filename(),
                          std::filesystem::copy_options::recursive);
  }
  std::filesystem::copy_file(root + "/data/rules.yaml", loose_data / "rules.yaml");
  const auto loose_cache = make_temp("plain-folders-cache");
  const MountedPack staged = load_plain_content(root, loose_data.string(), loose_cache.string(),
                                                root + "/schemas/v1");
  CHECK(!staged.modded);
  CHECK(std::filesystem::exists(staged.data_root + "/srd51/creatures/goblin.yaml"));
  CHECK(std::filesystem::exists(resolve_rules_path(staged.data_root)));

  set_active_campaign_pack(root + "/tests/fixtures/briarwatch_manor");
  const MountedPack remount =
      mount_campaign_pack(root, root + "/tests/fixtures/briarwatch_manor", cache.string());
  CHECK(std::filesystem::exists(remount.data_root + "/srd51/campaigns/briarwatch_manor.yaml"));

  // Player-style layout: packs next to the game, no data/ dir, no env roots.
  const auto player = make_temp("player-packs");
  std::filesystem::create_directories(player / "packs");
  const auto srd_src = make_temp("player-srd-src");
  std::filesystem::copy(root + "/data/srd51", srd_src,
                        std::filesystem::copy_options::recursive);
  write_text(srd_src / "pack.yaml",
             "schema_version: 1\nid: srd51\nname: SRD 5.1\nversion: 0.1.0\ncampaign: campaigns/none.yaml\n");
  hexcore::build_hxpak(srd_src.string(), (player / "packs" / "srd51.hxpak").string());
  hexcore::build_hxpak(root + "/tests/fixtures/goblin_den",
                       (player / "packs" / "goblin_den.hxpak").string());
  const char* saved_schema = std::getenv("HEXCORE_SCHEMA_ROOT");
  const char* saved_data = std::getenv("HEXCORE_DATA_ROOT");
  const char* saved_game = std::getenv("HEXCORE_GAME_ROOT");
  const std::string saved_schema_text = saved_schema == nullptr ? "" : saved_schema;
  const std::string saved_data_text = saved_data == nullptr ? "" : saved_data;
  const std::string saved_game_text = saved_game == nullptr ? "" : saved_game;
  unsetenv("HEXCORE_SCHEMA_ROOT");
  unsetenv("HEXCORE_DATA_ROOT");
  unsetenv("HEXCORE_GAME_ROOT");
  unsetenv("HEXCORE_ASSET_ROOT");
  set_active_campaign_pack("");
  const auto player_cache = make_temp("player-packs-cache");
  const MountedPack player_mount = mount_campaign_pack(
      player.string(), (player / "packs" / "goblin_den.hxpak").string(), player_cache.string());
  CHECK(std::filesystem::exists(player_mount.data_root + "/srd51/creatures/goblin.yaml"));
  CHECK(std::filesystem::exists(player_mount.data_root + "/srd51/campaigns/goblin_den.yaml"));
  CHECK(std::filesystem::exists(std::filesystem::path(player_mount.data_root).parent_path() /
                                "schemas" / "v1" / "campaign.schema.yaml"));
  DiceEngine player_dice(11);
  Encounter player_encounter(player_dice);
  player_encounter.load_from_data_root(player_mount.data_root,
                                       "srd51/encounters/sample_skirmish.yaml");
  player_encounter.start();
  CHECK(player_encounter.started());
  if (!saved_schema_text.empty()) {
    setenv("HEXCORE_SCHEMA_ROOT", saved_schema_text.c_str(), 1);
  }
  if (!saved_data_text.empty()) {
    setenv("HEXCORE_DATA_ROOT", saved_data_text.c_str(), 1);
  }
  if (!saved_game_text.empty()) {
    setenv("HEXCORE_GAME_ROOT", saved_game_text.c_str(), 1);
  }
  set_active_campaign_pack(root + "/tests/fixtures/briarwatch_manor");
  mount_campaign_pack(root, root + "/tests/fixtures/briarwatch_manor", cache.string());
}

// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/inventory.hpp"
#include "hexcore/lint.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/zip_io.hpp"

#include <filesystem>
#include <fstream>
#include <string>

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

  const auto cache = make_temp("pack-mount");
  const MountedPack mounted =
      mount_campaign_pack(root, root + "/examples/briarwatch_manor", cache.string());
  CHECK(std::filesystem::exists(mounted.data_root + "/srd51/campaigns/briarwatch_manor.yaml"));
  CHECK(std::filesystem::exists(mounted.data_root + "/srd51/creatures/briar_steward.yaml"));
  CHECK(std::filesystem::exists(mounted.models_root + "/briar_steward.glb"));

  const DiagnosticBag lint = lint_campaign_pack(root, root + "/examples/briarwatch_manor");
  CHECK(!lint.has_errors());

  const auto zip_dir = make_temp("pack-zip-src");
  const auto zip_path = zip_dir / "briarwatch_manor.zip";
  write_zip_archive(root + "/examples/briarwatch_manor", zip_path.string());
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
}

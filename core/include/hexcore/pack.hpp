// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/diagnostic.hpp"

#include <string>
#include <vector>

namespace hexcore {

// Theme ids are opaque to the core. The game maps an id to a Theme resource.
inline constexpr const char* kDefaultThemeId = "";

struct PackInfo {
  std::string id;
  std::string name;
  std::string version;
  std::string path;
  std::string campaign;
  std::string pck;
  std::string theme;
  bool zip = false;
  bool hxpak = false;
  bool modded = false;
  bool ok = true;
  bool duplicate = false;
  std::string error;
  std::string warning;
};

struct MountedPack {
  std::string game_root;
  std::string data_root;
  std::string pack_root;
  std::string pack_id;
  std::string pack_name;
  std::string campaign_relative;
  std::string models_root;
  std::string pck_path;
  std::string cache_root;
  std::string theme;
  std::string theme_path;
  bool modded = false;
  std::string pack_version;
  std::string manifest_hash;
};

struct ResolvedTheme {
  std::string id;
  std::string path;
  std::string error;
};

// Consumer game root. Schema and SRD data roots are passed separately.
std::string resolve_game_root(const std::string& hint);
std::string configured_schema_root();
std::string configured_data_root();
std::string configured_game_root(const std::string& hint = {});

std::vector<std::string> default_campaign_search_dirs(const std::string& game_root,
                                                      const std::string& executable_dir = {});

std::vector<PackInfo> discover_packs(const std::vector<std::string>& search_dirs);

PackInfo read_pack_info(const std::string& pack_path);

// Extract a zip pack into dest_dir. Rejects path traversal.
void extract_zip_pack(const std::string& zip_path, const std::string& dest_dir);

// Merge base SRD 5.1 with a campaign pack. Pack entries add or replace by id.
// Writes a playable data root under cache_dir and returns the mount.
MountedPack mount_campaign_pack(const std::string& game_root, const std::string& pack_path,
                                const std::string& cache_dir = {},
                                const std::string& schema_root = {},
                                const std::string& data_root = {});

// Load plain YAML from a data root: rules.yaml plus content folders.
// No .hxpak is required. The resulting mount is not Modded.
MountedPack load_plain_content(const std::string& game_root, const std::string& data_root = {},
                               const std::string& cache_dir = {},
                               const std::string& schema_root = {});

// rules.yaml next to the play data root, then examples/rules.yaml.
std::string resolve_rules_path(const std::string& data_root);

// Remount the pack selected with set_active_campaign_pack. Does not choose a pack.
// With no active pack, loads plain YAML content.
MountedPack ensure_default_mount(const std::string& game_root_or_data_root,
                                 const std::string& cache_dir = {});

// Active pack selected by --campaign or the title picker.
void set_active_campaign_pack(const std::string& pack_path);
std::string active_campaign_pack();
MountedPack active_mount();

// data_root the loaders should use after the caller mounts a pack.
std::string play_data_root(const std::string& data_root);

DiagnosticBag lint_campaign_pack(const std::string& game_root, const std::string& pack_path);

// Resolve a pack.yaml theme id or pack-relative .tres path. The game maps ids to Theme files.
ResolvedTheme resolve_campaign_theme(const std::string& game_root, const std::string& pack_root,
                                     const std::string& requested);

// Empty when the Godot pack header, directory offset, file count, and entries are in range.
std::string validate_resource_pack(const std::string& pck_path);

// True when a Godot .pck directory lists a .gd, .gdc, or .cs file.
bool pck_contains_scripts(const std::string& pck_path);

// Empty when a pack map scene is a text .tscn whose resources stay on the allowlist
// and whose ext_resource paths stay inside the pack or shipped res:// assets.
std::string validate_map_scene(const std::string& scene_path, const std::string& pack_root,
                               const std::string& shipped_root = {});

// Empty when a pack Theme is a text .tres whose resources stay on the allowlist
// and whose ext_resource paths stay inside the pack or shipped res:// assets.
std::string validate_pack_theme(const std::string& theme_path, const std::string& pack_root,
                                const std::string& shipped_root = {});

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#include "hexcore/pack.hpp"

#include "hexcore/error.hpp"
#include "hexcore/hxpak.hpp"
#include "hexcore/lint.hpp"
#include "hexcore/sounds.hpp"
#include "hexcore/zip_io.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <unordered_map>
#include <unordered_set>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

std::string g_active_pack;
MountedPack g_active_mount;
std::string g_active_mount_key;

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string canonical_path_key(const fs::path& path) {
  std::error_code ec;
  fs::path resolved = fs::weakly_canonical(path, ec);
  if (ec) {
    resolved = fs::absolute(path, ec);
    if (ec) {
      resolved = path;
    }
    resolved = resolved.lexically_normal();
  }
  std::string text = resolved.generic_string();
#ifdef _WIN32
  text = lower_copy(text);
#endif
  return text;
}

bool is_yaml(const fs::path& path) {
  const auto ext = path.extension().string();
  return ext == ".yaml" || ext == ".yml";
}

std::string peek_id(const fs::path& path) {
  std::ifstream in(path);
  std::string line;
  while (std::getline(in, line)) {
    const auto pos = line.find("id:");
    if (pos == std::string::npos) {
      continue;
    }
    std::string value = line.substr(pos + 3);
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
      value.erase(value.begin());
    }
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
      value = value.substr(1, value.size() - 2);
    }
    return value;
  }
  return path.stem().string();
}

void copy_tree(const fs::path& from, const fs::path& to) {
  if (!fs::exists(from)) {
    return;
  }
  fs::create_directories(to);
  for (const auto& entry : fs::recursive_directory_iterator(from)) {
    const fs::path rel = fs::relative(entry.path(), from);
    const fs::path dest = to / rel;
    if (entry.is_directory()) {
      fs::create_directories(dest);
    } else if (entry.is_regular_file() || entry.is_symlink()) {
      fs::create_directories(dest.parent_path());
      fs::copy_file(entry.path(), dest, fs::copy_options::overwrite_existing);
    }
  }
}

void link_or_copy(const fs::path& from, const fs::path& to) {
  if (!fs::exists(from)) {
    return;
  }
  std::error_code ec;
  fs::remove_all(to, ec);
  fs::create_directories(to.parent_path());
  if (fs::is_directory(from)) {
    copy_tree(from, to);
  } else {
    fs::copy_file(from, to, fs::copy_options::overwrite_existing);
  }
}

fs::path find_game_root_from(fs::path start) {
  start = fs::absolute(start);
  if (fs::is_regular_file(start)) {
    start = start.parent_path();
  }
  fs::path walk = start;
  while (true) {
    if ((fs::exists(walk / "data" / "srd51") || fs::exists(walk / "packs" / "srd51.hxpak")) &&
        fs::exists(walk / "schemas" / "v1")) {
      return walk;
    }
    if (walk.filename() == "data" && fs::exists(walk / "srd51") &&
        fs::exists(walk.parent_path() / "schemas" / "v1")) {
      return walk.parent_path();
    }
    if (walk.filename() == "srd51" && walk.parent_path().filename() == "data" &&
        fs::exists(walk.parent_path().parent_path() / "schemas" / "v1")) {
      return walk.parent_path().parent_path();
    }
    if (!walk.has_parent_path() || walk == walk.parent_path()) {
      break;
    }
    walk = walk.parent_path();
  }
  const fs::path cwd = fs::current_path();
  if (cwd != start) {
    fs::path walk_cwd = cwd;
    while (true) {
      if (fs::exists(walk_cwd / "data" / "srd51") && fs::exists(walk_cwd / "schemas" / "v1")) {
        return walk_cwd;
      }
      if (!walk_cwd.has_parent_path() || walk_cwd == walk_cwd.parent_path()) {
        break;
      }
      walk_cwd = walk_cwd.parent_path();
    }
  }
  return start;
}

fs::path default_cache_dir(const fs::path& game_root) {
  if (const char* env = std::getenv("HEXCORE_PACK_CACHE")) {
    if (env[0] != '\0') {
      return fs::path(env);
    }
  }
  (void)game_root;
  return fs::temp_directory_path() / "hexcore-pack-cache";
}

std::string materialize_pack_dir(const fs::path& pack_path, const fs::path& cache_root) {
  if (fs::is_directory(pack_path)) {
    return fs::absolute(pack_path).string();
  }
  if (!fs::is_regular_file(pack_path)) {
    throw Error("campaign pack not found: " + pack_path.string());
  }
  const auto ext = lower_copy(pack_path.extension().string());
  if (ext == ".hxpak") {
    const fs::path dest = cache_root / "hxpak" / pack_path.stem();
    std::error_code remove_ec;
    fs::remove_all(dest, remove_ec);
    const HxpakStatus status = extract_hxpak(pack_path.string(), dest.string());
    set_active_content_modded(status.modded);
    HandshakePack identity;
    identity.id = status.manifest.id;
    identity.version = status.manifest.version;
    identity.manifest_hash = status.manifest.sha256;
    set_active_handshake_packs({identity});
    if (fs::exists(dest / "pack.yaml")) {
      return dest.string();
    }
    return dest.string();
  }
  if (ext != ".zip") {
    throw Error("campaign pack must be a folder, .zip, or .hxpak: " + pack_path.string());
  }
  const fs::path dest = cache_root / "zip" / pack_path.stem();
  std::error_code remove_ec;
  fs::remove_all(dest, remove_ec);
  extract_zip_archive(pack_path.string(), dest.string());
  if (fs::exists(dest / "pack.yaml")) {
    return dest.string();
  }
  // Allow a zip that wraps a single top-level folder.
  std::vector<fs::path> children;
  for (const auto& entry : fs::directory_iterator(dest)) {
    children.push_back(entry.path());
  }
  if (children.size() == 1 && fs::is_directory(children.front()) &&
      fs::exists(children.front() / "pack.yaml")) {
    return children.front().string();
  }
  return dest.string();
}

PackInfo parse_pack_manifest(const fs::path& pack_root, const std::string& original_path, bool zip) {
  PackInfo info;
  info.path = original_path;
  info.zip = zip;
  info.id = pack_root.filename().string();
  info.name = info.id;
  const fs::path manifest = pack_root / "pack.yaml";
  if (fs::exists(manifest)) {
    try {
      yaml_io::SourceScope scope(manifest.string(), {});
      auto document = yaml_io::parse_yaml_file(manifest.string());
      const auto root = document.tree.rootref();
      yaml_io::require_schema_version(root, 1);
      info.id = yaml_io::require_string(root, "id");
      info.name = yaml_io::require_string(root, "name");
      info.campaign = yaml_io::require_string(root, "campaign");
      info.version = yaml_io::optional_string(root, "version");
      info.pck = yaml_io::optional_string(root, "pck");
      info.theme = yaml_io::optional_string(root, "theme");
    } catch (const std::exception& ex) {
      info.ok = false;
      info.error = ex.what();
      return info;
    }
  } else {
    info.ok = false;
    info.error = "pack.yaml is required";
    return info;
  }
  if (info.campaign.empty()) {
    info.ok = false;
    info.error = "pack has no campaign YAML";
  } else if (!fs::exists(pack_root / info.campaign)) {
    info.ok = false;
    info.error = "campaign file missing: " + info.campaign;
  }
  if (info.pck.empty() && fs::exists(pack_root / "screens.pck")) {
    info.pck = "screens.pck";
  }
  return info;
}

const std::vector<std::string> kContentDirs = {
    "items",     "loot",      "creatures", "characters", "spells", "classes", "races",
    "backgrounds", "lights",  "dialogue",  "quests",     "npcs",   "encounters", "campaigns",
    "model_bases", "shops"};

void overlay_content_dir(const fs::path& pack_root, const fs::path& merged_pack, const std::string& dir) {
  const fs::path src = pack_root / dir;
  if (!fs::exists(src) || !fs::is_directory(src)) {
    return;
  }
  fs::create_directories(merged_pack / dir);
  std::unordered_map<std::string, fs::path> base_by_id;
  if (fs::exists(merged_pack / dir)) {
    for (const auto& entry : fs::directory_iterator(merged_pack / dir)) {
      if (entry.is_regular_file() && is_yaml(entry.path())) {
        base_by_id[lower_copy(peek_id(entry.path()))] = entry.path();
      }
    }
  }
  std::unordered_set<std::string> seen;
  for (const auto& entry : fs::directory_iterator(src)) {
    if (!entry.is_regular_file() || !is_yaml(entry.path())) {
      continue;
    }
    const std::string id = lower_copy(peek_id(entry.path()));
    if (!seen.insert(id).second) {
      throw Error(entry.path().string() + ":1:1: error: duplicate " + dir + " id in pack: " + id +
                  " [id]");
    }
    fs::path dest = merged_pack / dir / entry.path().filename();
    auto found = base_by_id.find(id);
    if (found != base_by_id.end()) {
      dest = found->second;
    }
    fs::copy_file(entry.path(), dest, fs::copy_options::overwrite_existing);
  }
}

bool theme_is_path(const std::string& value) {
  return value.find('/') != std::string::npos || value.find('\\') != std::string::npos ||
         lower_copy(value).ends_with(".tres");
}

bool unsafe_theme_path(const std::string& value) {
  if (value.empty() || value.front() == '/' || value.front() == '\\') {
    return true;
  }
  if (value.find('\\') != std::string::npos || value.find(':') != std::string::npos) {
    return true;
  }
  const fs::path path(value);
  if (path.is_absolute()) {
    return true;
  }
  for (const auto& part : path) {
    if (part == "..") {
      return true;
    }
  }
  return false;
}

std::string shipped_theme_res_path(const std::string& theme_id) {
  if (theme_id == "gothic" || theme_id == "default" || theme_id.empty()) {
    return "res://ui/hexcore_theme.tres";
  }
  if (theme_id == "parchment") {
    return "res://ui/parchment_theme.tres";
  }
  return {};
}

bool theme_resource_looks_valid(const fs::path& path) {
  std::ifstream in(path);
  if (!in) {
    return false;
  }
  std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  return text.find("type=\"Theme\"") != std::string::npos;
}

std::vector<std::string> theme_ext_paths(const fs::path& theme_file) {
  std::vector<std::string> paths;
  std::ifstream in(theme_file);
  std::string line;
  while (std::getline(in, line)) {
    const auto pos = line.find("path=\"");
    if (pos == std::string::npos) {
      continue;
    }
    const auto start = pos + 6;
    const auto end = line.find('"', start);
    if (end == std::string::npos) {
      continue;
    }
    paths.push_back(line.substr(start, end - start));
  }
  return paths;
}

fs::path stage_pack_theme(const fs::path& pack_root, const fs::path& play, const std::string& theme_path) {
  const fs::path source(theme_path);
  if (!fs::exists(source)) {
    return {};
  }
  const fs::path dest_root = play / "theme";
  fs::create_directories(dest_root);
  std::error_code rel_ec;
  fs::path relative = fs::relative(source, pack_root, rel_ec);
  if (rel_ec || relative.empty() || relative.string().rfind("..", 0) == 0) {
    relative = source.filename();
  }
  const fs::path dest = dest_root / relative;
  fs::create_directories(dest.parent_path());
  fs::copy_file(source, dest, fs::copy_options::overwrite_existing);
  const fs::path source_dir = source.parent_path();
  const fs::path dest_dir = dest.parent_path();
  for (const std::string& ext : theme_ext_paths(source)) {
    if (ext.rfind("res://", 0) == 0 || unsafe_theme_path(ext)) {
      continue;
    }
    const fs::path from = source_dir / ext;
    if (!fs::exists(from) || !fs::is_regular_file(from)) {
      continue;
    }
    const fs::path to = dest_dir / ext;
    fs::create_directories(to.parent_path());
    fs::copy_file(from, to, fs::copy_options::overwrite_existing);
  }
  return dest;
}

}  // namespace

std::string resolve_game_root(const std::string& hint) {
  if (hint.empty()) {
    return find_game_root_from(fs::current_path()).string();
  }
  return find_game_root_from(hint).string();
}

std::vector<std::string> default_campaign_search_dirs(const std::string& game_root,
                                                      const std::string& executable_dir) {
  std::vector<std::string> dirs;
  std::unordered_set<std::string> seen;
  auto add = [&](const fs::path& path) {
    if (path.empty()) {
      return;
    }
    const std::string text = path.lexically_normal().string();
    const std::string key = canonical_path_key(path);
    if (!seen.insert(key).second) {
      return;
    }
    dirs.push_back(text);
  };
  if (!executable_dir.empty()) {
    add(fs::path(executable_dir) / "campaigns");
  }
  const fs::path root = resolve_game_root(game_root);
  add(root / "campaigns");
  add(root / "packs");
  add(root / "examples");
  add(root / "sample" / "campaigns");
  return dirs;
}

PackInfo read_pack_info(const std::string& pack_path) {
  const fs::path path = fs::absolute(pack_path);
  const bool hxpak = fs::is_regular_file(path) && lower_copy(path.extension().string()) == ".hxpak";
  const bool zip = fs::is_regular_file(path) &&
                   (lower_copy(path.extension().string()) == ".zip" || hxpak);
  try {
    fs::path root = path;
    HxpakStatus hxpak_status;
    if (hxpak) {
      const fs::path cache = fs::temp_directory_path() / "hexcore-pack-preview" / path.stem();
      fs::remove_all(cache);
      hxpak_status = extract_hxpak(path.string(), cache.string());
      root = cache;
    } else if (zip) {
      const fs::path cache = fs::temp_directory_path() / "hexcore-pack-preview" / path.stem();
      fs::remove_all(cache);
      extract_zip_archive(path.string(), cache.string());
      root = cache;
      if (!fs::exists(root / "pack.yaml")) {
        for (const auto& entry : fs::directory_iterator(root)) {
          if (entry.is_directory() && fs::exists(entry.path() / "pack.yaml")) {
            root = entry.path();
            break;
          }
        }
      }
    }
    PackInfo info = parse_pack_manifest(root, pack_path, zip);
    info.hxpak = hxpak;
    info.modded = !hxpak || hxpak_status.modded;
    if (hxpak && !hxpak_status.reason.empty() && info.warning.empty()) {
      info.warning = hxpak_status.reason;
    }
    return info;
  } catch (const std::exception& ex) {
    PackInfo info;
    info.path = pack_path;
    info.zip = zip;
    info.id = path.stem().string();
    info.name = info.id;
    info.ok = false;
    info.error = ex.what();
    return info;
  }
}

std::vector<PackInfo> discover_packs(const std::vector<std::string>& search_dirs) {
  std::vector<PackInfo> packs;
  std::unordered_set<std::string> seen_dirs;
  std::unordered_set<std::string> seen_packs;
  for (const std::string& dir : search_dirs) {
    const fs::path root(dir);
    if (!fs::exists(root) || !fs::is_directory(root)) {
      continue;
    }
    if (!seen_dirs.insert(canonical_path_key(root)).second) {
      continue;
    }
    std::vector<fs::path> entries;
    for (const auto& entry : fs::directory_iterator(root)) {
      entries.push_back(entry.path());
    }
    std::sort(entries.begin(), entries.end());
    for (const fs::path& entry : entries) {
      const bool zip = fs::is_regular_file(entry) && lower_copy(entry.extension().string()) == ".zip";
      const bool hxpak = fs::is_regular_file(entry) && lower_copy(entry.extension().string()) == ".hxpak";
      const bool folder = fs::is_directory(entry) && fs::exists(entry / "pack.yaml");
      if (!zip && !folder && !hxpak) {
        continue;
      }
      if (hxpak && entry.stem() == "srd51") {
        continue;
      }
      if (!seen_packs.insert(canonical_path_key(entry)).second) {
        continue;
      }
      PackInfo info = read_pack_info(entry.string());
      if (info.ok) {
        const DiagnosticBag bag = lint_campaign_pack(resolve_game_root(dir), entry.string());
        if (bag.has_errors()) {
          info.ok = false;
          info.error = bag.format_all();
        }
      }
      packs.push_back(std::move(info));
    }
  }
  std::unordered_map<std::string, std::size_t> winner;
  for (std::size_t i = 0; i < packs.size(); ++i) {
    const std::string key = lower_copy(packs[i].id.empty() ? fs::path(packs[i].path).filename().string() : packs[i].id);
    const std::string pack_path = fs::path(packs[i].path).generic_string();
    const bool shipped = pack_path.find("/examples/") != std::string::npos;
    const auto found = winner.find(key);
    if (found == winner.end()) {
      winner.emplace(key, i);
      continue;
    }
    const std::string current_path = fs::path(packs[found->second].path).generic_string();
    const bool current_shipped = current_path.find("/examples/") != std::string::npos;
    if (shipped && !current_shipped) {
      packs[found->second].duplicate = true;
      packs[found->second].warning = "duplicate pack id: " + packs[found->second].id + " (the shipped pack is used)";
      winner[key] = i;
    } else {
      packs[i].duplicate = true;
      packs[i].warning = "duplicate pack id: " + packs[i].id + " (the shipped pack is used)";
    }
  }
  return packs;
}

void extract_zip_pack(const std::string& zip_path, const std::string& dest_dir) {
  extract_zip_archive(zip_path, dest_dir);
}

MountedPack mount_campaign_pack(const std::string& game_root, const std::string& pack_path,
                                const std::string& cache_dir) {
  MountedPack mount;
  mount.game_root = resolve_game_root(game_root);
  fs::path root = mount.game_root;
  if (!fs::exists(root / "schemas" / "v1" / "campaign.schema.yaml")) {
    fs::path walk = fs::absolute(game_root);
    while (walk.has_parent_path() && walk != walk.parent_path()) {
      if (fs::exists(walk / "schemas" / "v1" / "campaign.schema.yaml") &&
          fs::exists(walk / "data" / "srd51")) {
        root = walk;
        mount.game_root = root.string();
        break;
      }
      walk = walk.parent_path();
    }
  }
  if (!fs::exists(root / "schemas" / "v1" / "campaign.schema.yaml")) {
    const fs::path cwd = fs::current_path();
    if (fs::exists(cwd / "schemas" / "v1" / "campaign.schema.yaml")) {
      root = cwd;
      mount.game_root = root.string();
    } else if (fs::exists(cwd.parent_path() / "schemas" / "v1" / "campaign.schema.yaml")) {
      root = cwd.parent_path();
      mount.game_root = root.string();
    }
  }
  const fs::path cache = cache_dir.empty() ? default_cache_dir(root) : fs::path(cache_dir);
  fs::create_directories(cache);
  mount.cache_root = cache.string();
  mount.pack_root = materialize_pack_dir(fs::absolute(pack_path), cache);
  const PackInfo info = parse_pack_manifest(mount.pack_root, pack_path, false);
  if (!info.ok) {
    throw Error(info.error.empty() ? "invalid campaign pack" : info.error);
  }
  mount.pack_id = info.id;
  mount.pack_name = info.name;
  if (lower_copy(fs::path(pack_path).extension().string()) != ".hxpak") {
    HandshakePack loose;
    loose.id = info.id;
    loose.version = info.version;
    loose.manifest_hash = sha256_file((fs::path(mount.pack_root) / "pack.yaml").string());
    set_active_handshake_packs({loose});
  }
  mount.theme = info.theme.empty() ? kDefaultThemeId : info.theme;
  const fs::path play = cache / "mount" / info.id;
  if (root == play || root.string().rfind(play.string(), 0) == 0) {
    root = resolve_game_root(fs::current_path().string());
    mount.game_root = root.string();
  }
  std::error_code remove_ec;
  fs::remove_all(play, remove_ec);
  fs::create_directories(play / "data" / "srd51");
  fs::path srd_root = root / "data" / "srd51";
  bool base_modded = !fs::exists(root / "data" / "srd51");
  if (!fs::exists(srd_root) && fs::exists(root / "packs" / "srd51.hxpak")) {
    const fs::path srd_dest = cache / "hxpak" / "srd51";
    const HxpakStatus srd_status = extract_hxpak((root / "packs" / "srd51.hxpak").string(), srd_dest.string());
    srd_root = srd_dest;
    base_modded = srd_status.modded;
    HandshakePack srd_id;
    srd_id.id = srd_status.manifest.id.empty() ? "srd51" : srd_status.manifest.id;
    srd_id.version = srd_status.manifest.version;
    srd_id.manifest_hash = srd_status.manifest.sha256;
    auto packs = active_handshake_packs();
    packs.insert(packs.begin(), srd_id);
    set_active_handshake_packs(std::move(packs));
  }
  copy_tree(srd_root, play / "data" / "srd51");
  if (fs::exists(srd_root / "rules.yaml")) {
    fs::create_directories(play / "examples");
    fs::copy_file(srd_root / "rules.yaml", play / "examples" / "rules.yaml",
                  fs::copy_options::overwrite_existing);
  }
  std::error_code pack_ec;
  fs::remove(play / "data" / "srd51" / "pack.yaml", pack_ec);
  for (const std::string& dir : kContentDirs) {
    overlay_content_dir(mount.pack_root, play / "data" / "srd51", dir);
  }
  if (fs::exists(fs::path(mount.pack_root) / "model_fallbacks.yaml")) {
    fs::copy_file(fs::path(mount.pack_root) / "model_fallbacks.yaml",
                  play / "data" / "srd51" / "model_fallbacks.yaml",
                  fs::copy_options::overwrite_existing);
  }
  if (fs::exists(fs::path(mount.pack_root) / "sounds.yaml")) {
    const fs::path schema = root / "schemas" / "v1" / "sounds.schema.yaml";
    SoundMap merged = load_sound_map_file((play / "data" / "srd51" / "sounds.yaml").string(),
                                          schema.string());
    merged = merge_sound_maps(
        merged, load_sound_map_file((fs::path(mount.pack_root) / "sounds.yaml").string(),
                                    schema.string()));
    write_sound_map_file((play / "data" / "srd51" / "sounds.yaml").string(), merged);
  }
  fs::remove(play / "data" / "srd51" / "pack.yaml", pack_ec);
  if (fs::exists(fs::path(mount.pack_root) / "models")) {
    copy_tree(fs::path(mount.pack_root) / "models", play / "data" / "srd51" / "models");
    copy_tree(fs::path(mount.pack_root) / "models", play / "models");
  }
  if (fs::exists(fs::path(mount.pack_root) / "maps")) {
    copy_tree(fs::path(mount.pack_root) / "maps", play / "maps");
  }
  if (fs::exists(root / "maps")) {
    copy_tree(root / "maps", play / "maps");
    copy_tree(root / "maps", play / "sample" / "maps");
  }
  if (fs::exists(root / "sample" / "maps")) {
    copy_tree(root / "sample" / "maps", play / "maps");
    copy_tree(root / "sample" / "maps", play / "sample" / "maps");
  }
  link_or_copy(root / "schemas", play / "schemas");
  if (!fs::exists(play / "schemas" / "v1" / "campaign.schema.yaml")) {
    throw Error("mounted pack is missing schemas from " + (root / "schemas").string());
  }
  link_or_copy(root / "examples", play / "examples");
  if (fs::exists(root / "sample")) {
    link_or_copy(root / "sample", play / "sample");
  }
  if (fs::exists(root / "assets")) {
    link_or_copy(root / "assets", play / "assets");
  }
  mount.data_root = (play / "data").string();
  mount.campaign_relative = "srd51/" + info.campaign;
  if (info.campaign.rfind("srd51/", 0) == 0) {
    mount.campaign_relative = info.campaign;
  }
  mount.models_root = (play / "models").string();
  if (!info.pck.empty()) {
    const fs::path pck = fs::path(mount.pack_root) / info.pck;
    if (fs::exists(pck)) {
      mount.pck_path = pck.string();
    }
  }
  std::string requested_theme = info.theme;
  const fs::path campaign_file = fs::path(mount.pack_root) / info.campaign;
  if (fs::exists(campaign_file)) {
    try {
      const auto campaign_doc = yaml_io::parse_yaml(yaml_io::read_file(campaign_file.string()));
      const std::string campaign_theme = yaml_io::optional_string(campaign_doc.tree.rootref(), "theme");
      if (!campaign_theme.empty()) {
        requested_theme = campaign_theme;
      }
    } catch (...) {
    }
  }
  const ResolvedTheme resolved = resolve_campaign_theme(mount.game_root, mount.pack_root, requested_theme);
  if (resolved.error.empty()) {
    mount.theme = resolved.id;
    mount.theme_path = resolved.path;
    if (!resolved.path.empty() && resolved.path.rfind("res://", 0) != 0) {
      const fs::path staged = stage_pack_theme(fs::path(mount.pack_root), play, resolved.path);
      if (!staged.empty()) {
        mount.theme_path = staged.string();
      }
    }
  } else {
    mount.theme_path = "res://ui/hexcore_theme.tres";
  }
  const bool campaign_hxpak = lower_copy(fs::path(pack_path).extension().string()) == ".hxpak";
  mount.modded = base_modded || !campaign_hxpak || active_content_modded();
  if (campaign_hxpak) {
    const HxpakStatus again = verify_hxpak(pack_path);
    mount.modded = base_modded || again.modded;
    mount.pack_version = again.manifest.version;
    mount.manifest_hash = again.manifest.sha256;
  } else {
    mount.modded = true;
    set_active_content_modded(true);
  }
  set_active_content_modded(mount.modded);
  return mount;
}

MountedPack ensure_default_mount(const std::string& game_root_or_data_root,
                                 const std::string& cache_dir) {
  if (!g_active_pack.empty()) {
    const std::string key = resolve_game_root(game_root_or_data_root) + "|" + g_active_pack;
    if (g_active_mount_key == key && !g_active_mount.data_root.empty()) {
      return g_active_mount;
    }
    g_active_mount = mount_campaign_pack(game_root_or_data_root, g_active_pack, cache_dir);
    g_active_mount_key = key;
    return g_active_mount;
  }
  const fs::path game_root = resolve_game_root(game_root_or_data_root);
  const std::vector<fs::path> candidates = {
      game_root / "campaigns" / kDefaultPackId,
      game_root / "examples" / kDefaultPackId,
      game_root / "campaigns" / (std::string(kDefaultPackId) + ".zip"),
      game_root / "packs" / (std::string(kDefaultPackId) + ".hxpak"),
  };
  for (const fs::path& candidate : candidates) {
    if (fs::exists(candidate)) {
      const std::string key = game_root.string() + "|" + candidate.string();
      if (g_active_mount_key == key && !g_active_mount.data_root.empty()) {
        return g_active_mount;
      }
      g_active_mount = mount_campaign_pack(game_root.string(), candidate.string(), cache_dir);
      g_active_mount_key = key;
      return g_active_mount;
    }
  }
  MountedPack fallback;
  fallback.game_root = game_root.string();
  fallback.data_root = (game_root / "data").string();
  fallback.campaign_relative = "srd51/campaigns/briarwatch_manor.yaml";
  fallback.theme = kDefaultThemeId;
  fallback.theme_path = "res://ui/hexcore_theme.tres";
  return fallback;
}

ResolvedTheme resolve_campaign_theme(const std::string& game_root, const std::string& pack_root,
                                     const std::string& requested) {
  (void)game_root;
  ResolvedTheme resolved;
  const std::string value = requested;
  if (value.empty() || value == "default") {
    resolved.id = kDefaultThemeId;
    resolved.path = shipped_theme_res_path(kDefaultThemeId);
    return resolved;
  }
  if (!theme_is_path(value)) {
    const std::string shipped = shipped_theme_res_path(value);
    if (shipped.empty()) {
      resolved.error = "unknown theme id: " + value;
      return resolved;
    }
    resolved.id = value;
    resolved.path = shipped;
    return resolved;
  }
  if (unsafe_theme_path(value) || !lower_copy(value).ends_with(".tres")) {
    resolved.error = "theme path must be a pack-relative .tres file: " + value;
    return resolved;
  }
  const fs::path theme_file = fs::path(pack_root) / value;
  if (!fs::exists(theme_file) || !fs::is_regular_file(theme_file)) {
    resolved.error = "theme file missing: " + value;
    return resolved;
  }
  if (!theme_resource_looks_valid(theme_file)) {
    resolved.error = "theme file is not a Godot Theme resource: " + value;
    return resolved;
  }
  const std::string theme_error = validate_pack_theme(theme_file.string(), pack_root, game_root);
  if (!theme_error.empty()) {
    resolved.error = theme_error;
    return resolved;
  }
  resolved.id = value;
  resolved.path = fs::absolute(theme_file).string();
  return resolved;
}

void set_active_campaign_pack(const std::string& pack_path) {
  g_active_pack = pack_path;
  g_active_mount = {};
  g_active_mount_key.clear();
}

std::string active_campaign_pack() { return g_active_pack; }

MountedPack active_mount() { return g_active_mount; }

std::string play_data_root(const std::string& data_root) {
  if (!g_active_pack.empty()) {
    if (!g_active_mount.data_root.empty() && fs::exists(fs::path(g_active_mount.data_root) / "srd51")) {
      return g_active_mount.data_root;
    }
    return ensure_default_mount(data_root).data_root;
  }
  const fs::path campaign =
      fs::path(data_root) / "srd51" / "campaigns" / "briarwatch_manor.yaml";
  if (fs::exists(campaign)) {
    return data_root;
  }
  try {
    const MountedPack mount = ensure_default_mount(data_root);
    if (!mount.data_root.empty()) {
      return mount.data_root;
    }
  } catch (...) {
  }
  return data_root;
}

DiagnosticBag lint_campaign_pack(const std::string& game_root, const std::string& pack_path) {
  DiagnosticBag bag;
  try {
    const MountedPack mount = mount_campaign_pack(game_root, pack_path);
    LintOptions options;
    if (fs::exists(fs::path(mount.game_root) / "sample")) {
      options.asset_root = (fs::path(mount.game_root) / "sample").string();
    } else {
      options.asset_root = mount.game_root;
    }
    auto result = lint_path(mount.data_root, options);
    if (!result) {
      bag.error(pack_path, 1, 1, result.error());
      return bag;
    }
    bag = *result;
    const fs::path campaign = fs::path(mount.data_root) / mount.campaign_relative;
    if (!fs::exists(campaign)) {
      bag.error(pack_path, 1, 1, "campaign file missing after merge: " + mount.campaign_relative);
    }
    const PackInfo info = read_pack_info(pack_path);
    std::string requested_theme = info.theme;
    const fs::path campaign_file = fs::path(mount.pack_root) / info.campaign;
    if (fs::exists(campaign_file)) {
      try {
        const auto campaign_doc = yaml_io::parse_yaml(yaml_io::read_file(campaign_file.string()));
        const std::string campaign_theme = yaml_io::optional_string(campaign_doc.tree.rootref(), "theme");
        if (!campaign_theme.empty()) {
          requested_theme = campaign_theme;
        }
      } catch (...) {
      }
    }
    const ResolvedTheme theme = resolve_campaign_theme(mount.game_root, mount.pack_root, requested_theme);
    if (!theme.error.empty()) {
      bag.error(pack_path, 1, 1, theme.error);
    }
    const fs::path shipped =
        fs::exists(fs::path(mount.game_root) / "sample") ? fs::path(mount.game_root) / "sample"
                                                         : fs::path(mount.game_root);
    if (fs::exists(mount.pack_root)) {
      for (const auto& entry : fs::recursive_directory_iterator(mount.pack_root)) {
        if (!entry.is_regular_file()) {
          continue;
        }
        const std::string ext = entry.path().extension().string();
        if (ext == ".scn" || ext == ".SCN") {
          bag.error(entry.path().string(), 1, 1, "pack map scenes must be text .tscn files");
        } else if (ext == ".tscn" || ext == ".TSCN") {
          const std::string scene_error =
              validate_map_scene(entry.path().string(), mount.pack_root, shipped.string());
          if (!scene_error.empty()) {
            bag.error(entry.path().string(), 1, 1, scene_error);
          }
        }
      }
    }
    if (!mount.pck_path.empty() && !fs::exists(mount.pck_path)) {
      bag.error(pack_path, 1, 1, "pack pck is missing: " + mount.pck_path);
    } else if (!mount.pck_path.empty()) {
      const std::string pck_error = validate_resource_pack(mount.pck_path);
      if (!pck_error.empty()) {
        bag.error(pack_path, 1, 1, pck_error);
      }
    }
  } catch (const std::exception& ex) {
    bag.error(pack_path, 1, 1, ex.what());
  }
  return bag;
}

struct PckScan {
  std::string error;
  bool contains_scripts = false;
};

std::uint32_t read_u32_le(std::ifstream& in) {
  unsigned char bytes[4] = {};
  in.read(reinterpret_cast<char*>(bytes), 4);
  return static_cast<std::uint32_t>(bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (bytes[3] << 24));
}

std::uint64_t read_u64_le(std::ifstream& in) {
  unsigned char bytes[8] = {};
  in.read(reinterpret_cast<char*>(bytes), 8);
  std::uint64_t value = 0;
  for (int i = 0; i < 8; ++i) {
    value |= static_cast<std::uint64_t>(bytes[i]) << (8 * i);
  }
  return value;
}

PckScan scan_resource_pack(const std::string& pck_path) {
  PckScan scan;
  std::error_code ec;
  const auto file_size = fs::file_size(pck_path, ec);
  if (ec) {
    scan.error = "campaign pack pck could not be read";
    return scan;
  }
  std::ifstream in(pck_path, std::ios::binary);
  if (!in) {
    scan.error = "campaign pack pck could not be read";
    return scan;
  }
  char magic[4] = {};
  in.read(magic, 4);
  if (!in || std::string(magic, 4) != "GDPC") {
    scan.error = "campaign pack pck is not a Godot resource pack";
    return scan;
  }
  const std::uint32_t version = read_u32_le(in);
  read_u32_le(in);
  read_u32_le(in);
  read_u32_le(in);
  if (!in || version < 1 || version > 3) {
    scan.error = "campaign pack pck version is not supported";
    return scan;
  }
  std::uint32_t pack_flags = 0;
  std::uint64_t header_size = 20;
  if (version >= 2) {
    pack_flags = read_u32_le(in);
    read_u64_le(in);
    header_size = 32;
  }
  std::uint64_t dir_offset = header_size;
  if (version >= 3) {
    dir_offset = read_u64_le(in);
    header_size = 40;
  }
  if (!in) {
    scan.error = "campaign pack pck header is truncated";
    return scan;
  }
  if (dir_offset < header_size || dir_offset > file_size || dir_offset + 4 > file_size) {
    scan.error = "campaign pack pck directory offset is out of range";
    return scan;
  }
  if ((pack_flags & 1u) != 0) {
    // Encrypted directory: the file list cannot be inspected, so treat the pack as code.
    scan.contains_scripts = true;
    return scan;
  }
  in.seekg(static_cast<std::streamoff>(dir_offset), std::ios::beg);
  const std::uint32_t file_count = read_u32_le(in);
  if (!in || file_count > 100000) {
    scan.error = "campaign pack pck file count is out of range";
    return scan;
  }
  std::uint64_t cursor = dir_offset + 4;
  for (std::uint32_t i = 0; i < file_count; ++i) {
    if (cursor + 4 > file_size) {
      scan.error = "campaign pack pck entry is truncated";
      return scan;
    }
    const std::uint32_t path_len = read_u32_le(in);
    const std::uint64_t entry_tail = 8 + 8 + 16 + (version >= 2 ? 4 : 0);
    if (!in || path_len == 0 || path_len > 4096 || cursor + 4 + path_len + entry_tail > file_size) {
      scan.error = "campaign pack pck entry size is out of range";
      return scan;
    }
    std::string path(path_len, '\0');
    in.read(path.data(), static_cast<std::streamsize>(path_len));
    const std::uint64_t file_offset = read_u64_le(in);
    const std::uint64_t entry_size = read_u64_le(in);
    unsigned char md5[16] = {};
    in.read(reinterpret_cast<char*>(md5), 16);
    if (version >= 2) {
      read_u32_le(in);
    }
    if (!in || file_offset > file_size || entry_size > file_size - file_offset) {
      scan.error = "campaign pack pck entry size is out of range";
      return scan;
    }
    cursor += 4 + path_len + entry_tail;
    while (!path.empty() && path.back() == '\0') {
      path.pop_back();
    }
    const auto lower = lower_copy(path);
    if (lower.ends_with(".gd") || lower.ends_with(".gdc") || lower.ends_with(".cs") ||
        lower.ends_with(".gd.remap") || lower.ends_with(".gdc.remap")) {
      scan.contains_scripts = true;
    }
  }
  return scan;
}

std::string validate_resource_pack(const std::string& pck_path) {
  return scan_resource_pack(pck_path).error;
}

bool pck_contains_scripts(const std::string& pck_path) {
  const PckScan scan = scan_resource_pack(pck_path);
  return scan.error.empty() && scan.contains_scripts;
}

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#include "hexcore_pack.h"

#include "hexcore/assets.hpp"
#include "hexcore/hxpak.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/protocol.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <cstdlib>
#include <filesystem>

using namespace godot;

namespace {

std::string utf8(const String& text) { return std::string(text.utf8().get_data()); }

Dictionary pack_dict(const hexcore::PackInfo& info) {
  Dictionary out;
  out["id"] = String(info.id.c_str());
  out["name"] = String(info.name.c_str());
  out["version"] = String(info.version.c_str());
  out["path"] = String(info.path.c_str());
  out["campaign"] = String(info.campaign.c_str());
  out["pck"] = String(info.pck.c_str());
  out["theme"] = String(info.theme.c_str());
  out["zip"] = info.zip;
  out["hxpak"] = info.hxpak;
  out["modded"] = info.modded;
  out["ok"] = info.ok;
  out["duplicate"] = info.duplicate;
  out["error"] = String(info.error.c_str());
  out["warning"] = String(info.warning.c_str());
  return out;
}

Dictionary mount_dict(const hexcore::MountedPack& mount) {
  Dictionary out;
  out["ok"] = !mount.data_root.empty();
  out["game_root"] = String(mount.game_root.c_str());
  out["data_root"] = String(mount.data_root.c_str());
  out["pack_root"] = String(mount.pack_root.c_str());
  out["pack_id"] = String(mount.pack_id.c_str());
  out["pack_name"] = String(mount.pack_name.c_str());
  out["campaign_relative"] = String(mount.campaign_relative.c_str());
  out["models_root"] = String(mount.models_root.c_str());
  out["pck_path"] = String(mount.pck_path.c_str());
  out["cache_root"] = String(mount.cache_root.c_str());
  out["theme"] = String(mount.theme.c_str());
  out["theme_path"] = String(mount.theme_path.c_str());
  out["modded"] = mount.modded;
  out["pack_version"] = String(mount.pack_version.c_str());
  out["manifest_hash"] = String(mount.manifest_hash.c_str());
  return out;
}

}  // namespace

void HexcorePack::_bind_methods() {
  ClassDB::bind_method(D_METHOD("discover", "search_dirs"), &HexcorePack::discover);
  ClassDB::bind_method(D_METHOD("read_pack", "pack_path"), &HexcorePack::read_pack);
  ClassDB::bind_method(D_METHOD("mount", "game_root", "pack_path", "cache_dir"), &HexcorePack::mount);
  ClassDB::bind_method(D_METHOD("load_content", "game_root", "data_root", "cache_dir"),
                       &HexcorePack::load_content);
  ClassDB::bind_method(D_METHOD("lint_pack", "game_root", "pack_path"), &HexcorePack::lint_pack);
  ClassDB::bind_method(D_METHOD("set_active", "pack_path"), &HexcorePack::set_active);
  ClassDB::bind_method(D_METHOD("get_active"), &HexcorePack::get_active);
  ClassDB::bind_method(D_METHOD("get_mount"), &HexcorePack::get_mount);
  ClassDB::bind_method(D_METHOD("play_data_root", "data_root"), &HexcorePack::play_data_root);
  ClassDB::bind_method(D_METHOD("game_version"), &HexcorePack::game_version);
  ClassDB::bind_method(D_METHOD("protocol_version"), &HexcorePack::protocol_version);
  ClassDB::bind_method(D_METHOD("resolve_model", "model_path"), &HexcorePack::resolve_model);
  ClassDB::bind_method(D_METHOD("pck_contains_scripts", "pck_path"), &HexcorePack::pck_contains_scripts);
  ClassDB::bind_method(D_METHOD("validate_pck", "pck_path"), &HexcorePack::validate_pck);
  ClassDB::bind_method(D_METHOD("validate_map_scene", "scene_path", "pack_root", "shipped_root"),
                       &HexcorePack::validate_map_scene);
  ClassDB::bind_method(D_METHOD("load_sound_map", "data_root"), &HexcorePack::load_sound_map);
  ClassDB::bind_method(D_METHOD("resolve_sound", "event"), &HexcorePack::resolve_sound);
  ClassDB::bind_method(D_METHOD("pack_handshake_error", "client_packs"), &HexcorePack::pack_handshake_error);
}

HexcorePack::HexcorePack() = default;

Dictionary HexcorePack::fail(const String& error) const {
  Dictionary result;
  result["ok"] = false;
  result["error"] = error;
  return result;
}

Array HexcorePack::discover(const PackedStringArray& search_dirs) const {
  std::vector<std::string> dirs;
  for (int i = 0; i < search_dirs.size(); ++i) {
    dirs.push_back(utf8(search_dirs[i]));
  }
  Array out;
  for (const hexcore::PackInfo& info : hexcore::discover_packs(dirs)) {
    out.push_back(pack_dict(info));
  }
  return out;
}

Dictionary HexcorePack::read_pack(const String& pack_path) const {
  return pack_dict(hexcore::read_pack_info(utf8(pack_path)));
}

Dictionary HexcorePack::mount(const String& game_root, const String& pack_path,
                              const String& cache_dir) {
  try {
    hexcore::set_active_campaign_pack(utf8(pack_path));
    const hexcore::MountedPack mounted =
        hexcore::mount_campaign_pack(utf8(game_root), utf8(pack_path), utf8(cache_dir));
    hexcore::ensure_default_mount(utf8(game_root), utf8(cache_dir));
    return mount_dict(mounted);
  } catch (const std::exception& ex) {
    hexcore::set_active_campaign_pack("");
    UtilityFunctions::push_error(String("HexcorePack: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcorePack::load_content(const String& game_root, const String& data_root,
                                     const String& cache_dir) {
  try {
    hexcore::set_active_campaign_pack("");
    const hexcore::MountedPack mounted =
        hexcore::load_plain_content(utf8(game_root), utf8(data_root), utf8(cache_dir));
    return mount_dict(mounted);
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcorePack: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcorePack::lint_pack(const String& game_root, const String& pack_path) const {
  const hexcore::DiagnosticBag bag = hexcore::lint_campaign_pack(utf8(game_root), utf8(pack_path));
  Dictionary out;
  out["ok"] = !bag.has_errors();
  out["errors"] = bag.error_count();
  out["warnings"] = bag.warning_count();
  out["text"] = String(bag.format_all().c_str());
  return out;
}

void HexcorePack::set_active(const String& pack_path) {
  hexcore::set_active_campaign_pack(utf8(pack_path));
}

String HexcorePack::get_active() const { return String(hexcore::active_campaign_pack().c_str()); }

Dictionary HexcorePack::get_mount() const { return mount_dict(hexcore::active_mount()); }

String HexcorePack::play_data_root(const String& data_root) const {
  try {
    return String(hexcore::play_data_root(utf8(data_root)).c_str());
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcorePack: ") + ex.what());
    return data_root;
  }
}

String HexcorePack::game_version() const { return String(hexcore::kGameVersion); }

int HexcorePack::protocol_version() const { return hexcore::kProtocolVersion; }

String HexcorePack::resolve_model(const String& model_path) const {
  const std::string path = utf8(model_path);
  if (path.empty() || path.rfind("res://", 0) == 0 || path.rfind("user://", 0) == 0) {
    return model_path;
  }
  if (hexcore::looks_like_asset_id(path)) {
    const hexcore::ResolvedAsset resolved = hexcore::resolve_model_asset(path);
    if (!resolved.warning.empty()) {
      UtilityFunctions::push_warning(String(resolved.warning.c_str()));
    }
    return String(resolved.path.c_str());
  }
  const hexcore::MountedPack mount = hexcore::active_mount();
  const std::filesystem::path raw(path);
  if (raw.is_absolute() && std::filesystem::exists(raw)) {
    return model_path;
  }
  if (!mount.pack_root.empty()) {
    const std::filesystem::path candidate = std::filesystem::path(mount.pack_root) / path;
    if (std::filesystem::exists(candidate)) {
      return String(candidate.string().c_str());
    }
  }
  if (!mount.models_root.empty()) {
    const std::filesystem::path candidate = std::filesystem::path(mount.models_root) / raw.filename();
    if (std::filesystem::exists(candidate)) {
      return String(candidate.string().c_str());
    }
  }
  return model_path;
}

bool HexcorePack::pck_contains_scripts(const String& pck_path) const {
  return hexcore::pck_contains_scripts(utf8(pck_path));
}

String HexcorePack::validate_pck(const String& pck_path) const {
  return String(hexcore::validate_resource_pack(utf8(pck_path)).c_str());
}

String HexcorePack::validate_map_scene(const String& scene_path, const String& pack_root,
                                       const String& shipped_root) const {
  return String(hexcore::validate_map_scene(utf8(scene_path), utf8(pack_root), utf8(shipped_root))
                    .c_str());
}

bool HexcorePack::load_sound_map(const String& data_root) {
  try {
    const std::filesystem::path root(hexcore::play_data_root(utf8(data_root)));
    const std::filesystem::path sounds = root / "srd51" / "sounds.yaml";
    std::filesystem::path schema = root.parent_path() / "schemas" / "v1" / "sounds.schema.yaml";
    if (const char* schema_root = std::getenv("HEXCORE_SCHEMA_ROOT")) {
      if (schema_root[0] != '\0') {
        schema = std::filesystem::path(schema_root) / "sounds.schema.yaml";
      }
    }
    if (!std::filesystem::exists(sounds) || !std::filesystem::exists(schema)) {
      return false;
    }
    sound_map_ = hexcore::load_sound_map_file(sounds.string(), schema.string());
    return true;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcorePack: ") + ex.what());
    return false;
  }
}

String HexcorePack::pack_handshake_error(const Array& client_packs) const {
  std::vector<hexcore::HandshakePack> client;
  for (int i = 0; i < client_packs.size(); ++i) {
    const Dictionary row = client_packs[i];
    hexcore::HandshakePack pack;
    pack.id = utf8(String(row.get("id", "")));
    pack.version = utf8(String(row.get("version", "")));
    pack.manifest_hash = utf8(String(row.get("manifest_hash", "")));
    client.push_back(std::move(pack));
  }
  return String(hexcore::pack_handshake_error(hexcore::active_handshake_packs(), client).c_str());
}

Dictionary HexcorePack::resolve_sound(const Dictionary& event) const {
  Dictionary cue;
  cue["ok"] = false;
  hexcore::SoundQuery query;
  query.event = utf8(String(event.get("key", event.get("event", ""))));
  query.weapon = utf8(String(event.get("weapon", "")));
  query.damage_type = utf8(String(event.get("damage_type", "")));
  query.school = utf8(String(event.get("spell_school", event.get("school", ""))));
  const hexcore::SoundCue* found = hexcore::resolve_sound_cue(sound_map_, query);
  if (found == nullptr) {
    return cue;
  }
  cue["ok"] = true;
  cue["event"] = String(found->event.c_str());
  Array files;
  for (const std::string& file : found->files) {
    const hexcore::ResolvedAsset resolved = hexcore::resolve_asset(file, hexcore::AssetKind::Sound);
    if (!resolved.warning.empty()) {
      UtilityFunctions::push_warning(String(resolved.warning.c_str()));
    }
    files.push_back(String(resolved.path.c_str()));
  }
  cue["files"] = files;
  cue["pitch_jitter"] = found->pitch_jitter;
  cue["volume_jitter"] = found->volume_jitter;
  cue["volume"] = found->volume;
  cue["spatial"] = found->spatial;
  return cue;
}

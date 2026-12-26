// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include "hexcore/sounds.hpp"

namespace godot {

class HexcorePack : public RefCounted {
  GDCLASS(HexcorePack, RefCounted)

 protected:
  static void _bind_methods();

 public:
  HexcorePack();

  Array discover(const PackedStringArray& search_dirs) const;
  Dictionary read_pack(const String& pack_path) const;
  Dictionary mount(const String& game_root, const String& pack_path, const String& cache_dir);
  Dictionary load_content(const String& game_root, const String& data_root, const String& cache_dir);
  Dictionary lint_pack(const String& game_root, const String& pack_path) const;
  void set_active(const String& pack_path);
  String get_active() const;
  Dictionary get_mount() const;
  String play_data_root(const String& data_root) const;
  String game_version() const;
  int protocol_version() const;
  String resolve_model(const String& model_path) const;
  bool pck_contains_scripts(const String& pck_path) const;
  String validate_pck(const String& pck_path) const;
  String validate_map_scene(const String& scene_path, const String& pack_root,
                            const String& shipped_root) const;
  bool load_sound_map(const String& data_root);
  Dictionary resolve_sound(const Dictionary& event) const;
  String pack_handshake_error(const Array& client_packs) const;

 private:
  Dictionary fail(const String& error) const;
  hexcore::SoundMap sound_map_;
};

}  // namespace godot

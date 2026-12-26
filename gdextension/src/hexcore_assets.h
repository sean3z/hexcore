// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class HexcoreAssets : public RefCounted {
  GDCLASS(HexcoreAssets, RefCounted)

 protected:
  static void _bind_methods();

 public:
  String resolve(const String& asset_id) const;
  String resolve_model(const String& model_id) const;
  String resolve_icon(const String& kind, const String& asset_id) const;
  PackedStringArray find_missing() const;
};

}  // namespace godot

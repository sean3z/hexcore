// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class HexcoreAssets : public RefCounted {
  GDCLASS(HexcoreAssets, RefCounted)

 protected:
  static void _bind_methods();

 public:
  String resolve(const String& asset_id) const;
  String resolve_model(const String& model_id) const;
};

}  // namespace godot

// SPDX-License-Identifier: Apache-2.0
#include "godot_file_access.h"

#include "hexcore/error.hpp"
#include "hexcore/files.hpp"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include <string>
#include <vector>

using namespace godot;

namespace hexcore {
namespace {

class GodotFileAccess final : public FileAccessBackend {
 public:
  bool exists(const std::string& path) const override {
    if (path.empty()) {
      return false;
    }
    const String godot_path(path.c_str());
    if (FileAccess::file_exists(godot_path) || DirAccess::dir_exists_absolute(godot_path)) {
      return true;
    }
    ResourceLoader* loader = ResourceLoader::get_singleton();
    return loader != nullptr && loader->exists(godot_path);
  }

  bool is_directory(const std::string& path) const override {
    if (path.empty()) {
      return false;
    }
    return DirAccess::dir_exists_absolute(String(path.c_str()));
  }

  std::string read_text(const std::string& path) const override {
    const PackedByteArray bytes = FileAccess::get_file_as_bytes(String(path.c_str()));
    if (bytes.is_empty() && !FileAccess::file_exists(String(path.c_str()))) {
      throw Error("failed to open file: " + path);
    }
    return std::string(reinterpret_cast<const char*>(bytes.ptr()),
                       static_cast<std::size_t>(bytes.size()));
  }

  std::vector<std::uint8_t> read_bytes(const std::string& path) const override {
    const PackedByteArray bytes = FileAccess::get_file_as_bytes(String(path.c_str()));
    if (bytes.is_empty() && !FileAccess::file_exists(String(path.c_str()))) {
      throw Error("failed to open file: " + path);
    }
    std::vector<std::uint8_t> out(static_cast<std::size_t>(bytes.size()));
    for (int i = 0; i < bytes.size(); ++i) {
      out[static_cast<std::size_t>(i)] = bytes[i];
    }
    return out;
  }

  std::vector<std::string> list_directory(const std::string& path) const override {
    std::vector<std::string> out;
    Ref<DirAccess> dir = DirAccess::open(String(path.c_str()));
    if (dir.is_null()) {
      return out;
    }
    dir->list_dir_begin();
    String name = dir->get_next();
    while (!name.is_empty()) {
      if (name != "." && name != "..") {
        out.push_back(path_join(path, std::string(name.utf8().get_data())));
      }
      name = dir->get_next();
    }
    dir->list_dir_end();
    return out;
  }
};

GodotFileAccess g_godot_files;

}  // namespace

void install_godot_file_access() { set_file_access(&g_godot_files); }

}  // namespace hexcore

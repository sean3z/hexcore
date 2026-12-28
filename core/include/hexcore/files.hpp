// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hexcore {

// Runtime file access. The default backend is the plain filesystem used by
// hexcore-lint, hexcore-pack, and tests. The GDExtension installs a Godot
// backend so player builds can read res:// paths from the .pck.
class FileAccessBackend {
 public:
  virtual ~FileAccessBackend() = default;
  virtual bool exists(const std::string& path) const = 0;
  virtual bool is_directory(const std::string& path) const = 0;
  virtual std::string read_text(const std::string& path) const = 0;
  virtual std::vector<std::uint8_t> read_bytes(const std::string& path) const = 0;
  virtual std::vector<std::string> list_directory(const std::string& path) const = 0;
};

void set_file_access(FileAccessBackend* backend);

// Releases the YAML source texts kept for error locations. Called when the
// GDExtension module shuts down, while the allocator is still valid.
void clear_yaml_sources();
FileAccessBackend& file_access();

bool is_virtual_path(const std::string& path);
std::string path_join(const std::string& root, const std::string& relative);
std::string path_parent(const std::string& path);
std::string path_filename(const std::string& path);
std::string path_extension(const std::string& path);
std::string path_stem(const std::string& path);

bool file_exists(const std::string& path);
bool directory_exists(const std::string& path);
std::string read_text_file(const std::string& path);
std::vector<std::uint8_t> read_binary_file(const std::string& path);
std::vector<std::string> list_directory(const std::string& path);

// Schema root for runtime loaders. Prefers an explicit root, then a sibling
// schemas/v1 folder, then res://schemas/v1, then the schemas embedded in the
// binary.
std::string resolve_runtime_schema_root(const std::string& data_root = {},
                                        const std::string& explicit_root = {});
std::string schema_file_path(const std::string& schema_root, const std::string& name);

const char* embedded_schema_text(const std::string& name);
bool embedded_schema_exists(const std::string& name);

}  // namespace hexcore

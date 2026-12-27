// SPDX-License-Identifier: Apache-2.0
#include "hexcore/files.hpp"

#include "hexcore/error.hpp"
#include "hexcore/pack.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

class DiskFileAccess final : public FileAccessBackend {
 public:
  bool exists(const std::string& path) const override {
    std::error_code ec;
    return !path.empty() && fs::exists(path, ec);
  }

  bool is_directory(const std::string& path) const override {
    std::error_code ec;
    return !path.empty() && fs::is_directory(path, ec);
  }

  std::string read_text(const std::string& path) const override {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
      throw Error("failed to open file: " + path);
    }
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
  }

  std::vector<std::uint8_t> read_bytes(const std::string& path) const override {
    const std::string text = read_text(path);
    return std::vector<std::uint8_t>(text.begin(), text.end());
  }

  std::vector<std::string> list_directory(const std::string& path) const override {
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory(path, ec)) {
      return out;
    }
    for (const auto& entry : fs::directory_iterator(path, ec)) {
      out.push_back(entry.path().generic_string());
    }
    return out;
  }
};

DiskFileAccess g_disk;
FileAccessBackend* g_backend = &g_disk;

std::string embedded_name(const std::string& path) {
  const std::string marker = "embedded://schemas/v1/";
  if (path.rfind(marker, 0) == 0) {
    return path.substr(marker.size());
  }
  return path_filename(path);
}

}  // namespace

void set_file_access(FileAccessBackend* backend) {
  g_backend = backend == nullptr ? &g_disk : backend;
}

FileAccessBackend& file_access() { return *g_backend; }

bool is_virtual_path(const std::string& path) {
  return path.rfind("res://", 0) == 0 || path.rfind("user://", 0) == 0 ||
         path.rfind("embedded://", 0) == 0;
}

std::string path_join(const std::string& root, const std::string& relative) {
  if (root.empty()) {
    return relative;
  }
  if (relative.empty()) {
    return root;
  }
  if (relative.rfind("res://", 0) == 0 || relative.rfind("user://", 0) == 0 ||
      relative.rfind("embedded://", 0) == 0 ||
      (relative.size() > 1 && relative[1] == ':') || relative.front() == '/') {
    return relative;
  }
  if (root.back() == '/' || root.back() == '\\') {
    return root + relative;
  }
  return root + "/" + relative;
}

std::string path_parent(const std::string& path) {
  if (path.empty()) {
    return {};
  }
  std::string trimmed = path;
  while (trimmed.size() > 1 && (trimmed.back() == '/' || trimmed.back() == '\\')) {
    trimmed.pop_back();
  }
  const auto slash = trimmed.find_last_of("/\\");
  if (slash == std::string::npos) {
    return {};
  }
  if (trimmed.rfind("res://", 0) == 0 && slash <= 5) {
    return "res://";
  }
  if (trimmed.rfind("user://", 0) == 0 && slash <= 6) {
    return "user://";
  }
  return trimmed.substr(0, slash);
}

std::string path_filename(const std::string& path) {
  const auto slash = path.find_last_of("/\\");
  if (slash == std::string::npos) {
    return path;
  }
  return path.substr(slash + 1);
}

std::string path_extension(const std::string& path) {
  const std::string name = path_filename(path);
  const auto dot = name.find_last_of('.');
  if (dot == std::string::npos) {
    return {};
  }
  return name.substr(dot);
}

std::string path_stem(const std::string& path) {
  const std::string name = path_filename(path);
  const auto dot = name.find_last_of('.');
  if (dot == std::string::npos) {
    return name;
  }
  return name.substr(0, dot);
}

bool file_exists(const std::string& path) {
  if (path.rfind("embedded://", 0) == 0) {
    return embedded_schema_exists(embedded_name(path));
  }
  if (file_access().exists(path)) {
    return true;
  }
  const std::string name = path_filename(path);
  return name.ends_with(".schema.yaml") && embedded_schema_exists(name);
}

bool directory_exists(const std::string& path) {
  if (path == "embedded://schemas/v1" || path == "embedded://schemas/v1/") {
    return true;
  }
  return file_access().is_directory(path);
}

std::string read_text_file(const std::string& path) {
  if (path.rfind("embedded://", 0) == 0 ||
      (!file_access().exists(path) && embedded_schema_exists(path_filename(path)) &&
       path_filename(path).ends_with(".schema.yaml"))) {
    const char* text = embedded_schema_text(
        path.rfind("embedded://", 0) == 0 ? embedded_name(path) : path_filename(path));
    if (text != nullptr) {
      return text;
    }
  }
  return file_access().read_text(path);
}

std::vector<std::uint8_t> read_binary_file(const std::string& path) {
  return file_access().read_bytes(path);
}

std::vector<std::string> list_directory(const std::string& path) {
  return file_access().list_directory(path);
}

std::string resolve_runtime_schema_root(const std::string& data_root,
                                        const std::string& explicit_root) {
  const std::string requested =
      !explicit_root.empty() ? explicit_root : configured_schema_root();
  if (!requested.empty() &&
      (directory_exists(requested) || file_exists(path_join(requested, "campaign.schema.yaml")))) {
    return requested;
  }
  if (!data_root.empty()) {
    const std::string sibling = path_join(path_parent(data_root), "schemas/v1");
    if (directory_exists(sibling) || file_exists(path_join(sibling, "campaign.schema.yaml"))) {
      return sibling;
    }
    const std::string nested = path_join(data_root, "../schemas/v1");
    if (directory_exists(path_join(path_parent(data_root), "schemas/v1"))) {
      return sibling;
    }
    (void)nested;
  }
  if (directory_exists("res://schemas/v1") || file_exists("res://schemas/v1/campaign.schema.yaml")) {
    return "res://schemas/v1";
  }
  return "embedded://schemas/v1";
}

std::string schema_file_path(const std::string& schema_root, const std::string& name) {
  const std::string root =
      schema_root.empty() ? resolve_runtime_schema_root() : schema_root;
  const std::string candidate = path_join(root, name);
  if (file_exists(candidate)) {
    return candidate;
  }
  if (embedded_schema_exists(name)) {
    return path_join("embedded://schemas/v1", name);
  }
  return candidate;
}

}  // namespace hexcore

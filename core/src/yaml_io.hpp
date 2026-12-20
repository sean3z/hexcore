// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/error.hpp"

#include <ryml.hpp>
#include <ryml_std.hpp>

#include <c4/yml/common.hpp>
#include <c4/yml/parse.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

namespace hexcore {
namespace yaml_io {

inline constexpr std::size_t kMaxYamlBytes = 4u * 1024u * 1024u;
inline constexpr int kMaxMapDimension = 256;
inline constexpr int kMaxDc = 40;
inline constexpr int kMaxHitDieCount = 100;
inline constexpr int kMaxYamlDepth = 256;

struct SourceLocation {
  std::string file;
  int line = 1;
  int col = 1;
};

class SourceScope {
 public:
  SourceScope(std::string path, std::string text);
  ~SourceScope();
  SourceScope(const SourceScope&) = delete;
  SourceScope& operator=(const SourceScope&) = delete;

 private:
  std::string previous_path_;
  std::shared_ptr<std::string> previous_text_;
};

std::string as_string(ryml::csubstr text);
void install_yaml_callbacks();
std::string read_file(const std::string& path);
void reject_unsafe_input(std::string_view text, const std::string& path);

bool has_child(ryml::ConstNodeRef node, const char* key);
ryml::ConstNodeRef require_child(ryml::ConstNodeRef node, const char* key);
std::string require_string(ryml::ConstNodeRef node, const char* key);
std::string optional_string(ryml::ConstNodeRef node, const char* key,
                            const std::string& fallback = {});

int parse_int_text(std::string_view text, const char* key);
int require_int(ryml::ConstNodeRef node, const char* key);
int optional_int(ryml::ConstNodeRef node, const char* key, int fallback);
bool parse_bool_text(std::string_view text, const char* key);
bool optional_bool(ryml::ConstNodeRef node, const char* key, bool fallback);
float parse_float_text(std::string_view text, const char* key);
float optional_float(ryml::ConstNodeRef node, const char* key, float fallback);
int parse_signed_bonus(std::string_view text, const char* key);

struct ParsedYaml {
  std::string path;
  std::shared_ptr<std::string> storage;
  ryml::Tree tree;
};

ParsedYaml parse_yaml(std::string yaml, const std::string& path = "");
ParsedYaml parse_yaml_file(const std::string& path);
void require_schema_version(ryml::ConstNodeRef root, int expected);
void validate_against_schema(ryml::ConstNodeRef document, ryml::ConstNodeRef schema);
void reject_duplicate_keys(ryml::ConstNodeRef node, const std::string& key_path = {});

SourceLocation location_of(ryml::ConstNodeRef node);
[[noreturn]] void fail(ryml::ConstNodeRef node, const std::string& key_path,
                       const std::string& message);
[[noreturn]] void fail_at(const std::string& key_path, const std::string& message);
void require_range(ryml::ConstNodeRef node, const char* key, int value, int min, int max);
void require_finite_positive(ryml::ConstNodeRef node, const char* key, float value);

}  // namespace yaml_io
}  // namespace hexcore

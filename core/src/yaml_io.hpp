// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/error.hpp"

#include <ryml.hpp>
#include <ryml_std.hpp>

#include <c4/yml/common.hpp>
#include <c4/yml/parse.hpp>

#include <cstddef>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace hexcore {
namespace yaml_io {

inline std::string as_string(ryml::csubstr text) {
  return std::string(text.str, text.len);
}

[[noreturn]] inline void on_yaml_error_basic(ryml::csubstr msg, ryml::ErrorDataBasic const&,
                                            void*) {
  throw Error("YAML error: " + as_string(msg));
}

[[noreturn]] inline void on_yaml_error_parse(ryml::csubstr msg, ryml::ErrorDataParse const&,
                                            void*) {
  throw Error("YAML parse error: " + as_string(msg));
}

[[noreturn]] inline void on_yaml_error_visit(ryml::csubstr msg, ryml::ErrorDataVisit const&,
                                            void*) {
  throw Error("YAML visit error: " + as_string(msg));
}

inline void install_yaml_callbacks() {
  static bool installed = false;
  if (installed) {
    return;
  }
  ryml::Callbacks callbacks = ryml::get_callbacks();
  callbacks.set_error_basic(&on_yaml_error_basic);
  callbacks.set_error_parse(&on_yaml_error_parse);
  callbacks.set_error_visit(&on_yaml_error_visit);
  ryml::set_callbacks(callbacks);
  installed = true;
}

inline std::string read_file(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    throw Error("failed to open file: " + path);
  }
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

inline bool has_child(ryml::ConstNodeRef node, const char* key) {
  return node.readable() && node.is_map() && node.has_child(ryml::to_csubstr(key));
}

inline ryml::ConstNodeRef require_child(ryml::ConstNodeRef node, const char* key) {
  if (!has_child(node, key)) {
    throw Error(std::string("missing required field: ") + key);
  }
  return node[ryml::to_csubstr(key)];
}

inline std::string require_string(ryml::ConstNodeRef node, const char* key) {
  const auto child = require_child(node, key);
  if (!child.has_val()) {
    throw Error(std::string("field must be a string: ") + key);
  }
  return as_string(child.val());
}

inline std::string optional_string(ryml::ConstNodeRef node, const char* key,
                                   const std::string& fallback = {}) {
  if (!has_child(node, key)) {
    return fallback;
  }
  const auto child = node[ryml::to_csubstr(key)];
  if (!child.has_val()) {
    throw Error(std::string("field must be a string: ") + key);
  }
  return as_string(child.val());
}

inline int parse_int_text(std::string_view text, const char* key) {
  if (text.empty()) {
    throw Error(std::string("field must be an integer: ") + key);
  }
  std::size_t index = 0;
  int sign = 1;
  if (text[0] == '-') {
    sign = -1;
    index = 1;
  }
  if (index >= text.size()) {
    throw Error(std::string("field must be an integer: ") + key);
  }
  int value = 0;
  for (; index < text.size(); ++index) {
    const char ch = text[index];
    if (ch < '0' || ch > '9') {
      throw Error(std::string("field must be an integer: ") + key);
    }
    value = value * 10 + (ch - '0');
  }
  return sign * value;
}

inline int require_int(ryml::ConstNodeRef node, const char* key) {
  const auto child = require_child(node, key);
  if (!child.has_val()) {
    throw Error(std::string("field must be an integer: ") + key);
  }
  return parse_int_text(as_string(child.val()), key);
}

inline int optional_int(ryml::ConstNodeRef node, const char* key, int fallback) {
  if (!has_child(node, key)) {
    return fallback;
  }
  const auto child = node[ryml::to_csubstr(key)];
  if (!child.has_val()) {
    throw Error(std::string("field must be an integer: ") + key);
  }
  return parse_int_text(as_string(child.val()), key);
}

inline bool parse_bool_text(std::string_view text, const char* key) {
  if (text == "true" || text == "True" || text == "TRUE") {
    return true;
  }
  if (text == "false" || text == "False" || text == "FALSE") {
    return false;
  }
  throw Error(std::string("field must be a boolean: ") + key);
}

inline bool optional_bool(ryml::ConstNodeRef node, const char* key, bool fallback) {
  if (!has_child(node, key)) {
    return fallback;
  }
  const auto child = node[ryml::to_csubstr(key)];
  if (!child.has_val()) {
    throw Error(std::string("field must be a boolean: ") + key);
  }
  return parse_bool_text(as_string(child.val()), key);
}

inline float parse_float_text(std::string_view text, const char* key) {
  if (text.empty()) {
    throw Error(std::string("field must be a number: ") + key);
  }
  try {
    std::size_t consumed = 0;
    const float value = std::stof(std::string(text), &consumed);
    if (consumed != text.size()) {
      throw Error(std::string("field must be a number: ") + key);
    }
    return value;
  } catch (const Error&) {
    throw;
  } catch (...) {
    throw Error(std::string("field must be a number: ") + key);
  }
}

inline float optional_float(ryml::ConstNodeRef node, const char* key, float fallback) {
  if (!has_child(node, key)) {
    return fallback;
  }
  const auto child = node[ryml::to_csubstr(key)];
  if (!child.has_val()) {
    throw Error(std::string("field must be a number: ") + key);
  }
  return parse_float_text(as_string(child.val()), key);
}

inline int parse_signed_bonus(std::string_view text, const char* key) {
  if (!text.empty() && text.front() == '+') {
    text.remove_prefix(1);
  }
  return parse_int_text(text, key);
}

struct ParsedYaml {
  std::string storage;
  ryml::Tree tree;
};

inline ParsedYaml parse_yaml(std::string yaml) {
  install_yaml_callbacks();
  ParsedYaml parsed;
  parsed.storage = std::move(yaml);
  try {
    parsed.tree = ryml::parse_in_arena(ryml::to_csubstr(parsed.storage));
  } catch (const std::exception& ex) {
    throw Error(std::string("YAML parse error: ") + ex.what());
  }
  if (!parsed.tree.rootref().readable()) {
    throw Error("YAML document is empty");
  }
  return parsed;
}

inline void require_schema_version(ryml::ConstNodeRef root, int expected) {
  const int version = require_int(root, "schema_version");
  if (version != expected) {
    throw Error("unsupported schema_version");
  }
}

inline void validate_against_schema(ryml::ConstNodeRef document,
                                    ryml::ConstNodeRef schema) {
  require_schema_version(schema, require_int(document, "schema_version"));
  const auto required = require_child(schema, "required");
  if (!required.is_map()) {
    throw Error("schema required section must be a map");
  }
  for (ryml::ConstNodeRef field : required.children()) {
    const std::string key = as_string(field.key());
    const std::string type = field.has_val() ? as_string(field.val()) : "";
    if (!has_child(document, key.c_str())) {
      throw Error("document missing schema field: " + key);
    }
    const auto child = document[ryml::to_csubstr(key)];
    if (type == "string") {
      if (!child.has_val()) {
        throw Error("schema type mismatch for " + key + ": expected string");
      }
    } else if (type == "int") {
      if (!child.has_val()) {
        throw Error("schema type mismatch for " + key + ": expected int");
      }
      parse_int_text(as_string(child.val()), key.c_str());
    } else if (type == "bool") {
      if (!child.has_val()) {
        throw Error("schema type mismatch for " + key + ": expected bool");
      }
      parse_bool_text(as_string(child.val()), key.c_str());
    } else if (type == "map") {
      if (!child.is_map()) {
        throw Error("schema type mismatch for " + key + ": expected map");
      }
    } else if (type == "seq") {
      if (!child.is_seq()) {
        throw Error("schema type mismatch for " + key + ": expected seq");
      }
    } else {
      throw Error("unknown schema type for " + key);
    }
  }
}

}  // namespace yaml_io
}  // namespace hexcore

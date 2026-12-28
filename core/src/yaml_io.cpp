// SPDX-License-Identifier: Apache-2.0
#include "yaml_io.hpp"

#include "hexcore/files.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <cstdio>
#include <memory>
#include <sstream>
#include <unordered_set>
#include <utility>
#include <vector>

namespace hexcore {
namespace yaml_io {
namespace {

struct LiveSource {
  std::string path;
  std::shared_ptr<std::string> text;
};

// Plain statics, not thread_local: thread_local destructors run at DLL detach on
// Windows, after the state they release is gone, which crashed on exit.
std::string& g_path_ref() {
  static std::string value = "<yaml>";
  return value;
}
std::shared_ptr<std::string>& g_text_ref() {
  static std::shared_ptr<std::string> value;
  return value;
}
bool& g_sealed_ref() {
  static bool value = false;
  return value;
}
std::vector<LiveSource>& g_sources_ref() {
  static std::vector<LiveSource> value;
  return value;
}
#define g_path g_path_ref()
#define g_text g_text_ref()
#define g_sources g_sources_ref()

std::string current_path() { return g_path.empty() ? "<yaml>" : g_path; }

SourceLocation locate_offset(std::size_t offset) {
  SourceLocation loc;
  loc.file = current_path();
  loc.line = 1;
  loc.col = 1;
  if (!g_text || g_text->empty()) {
    return loc;
  }
  if (offset > g_text->size()) {
    offset = g_text->size();
  }
  for (std::size_t i = 0; i < offset; ++i) {
    if ((*g_text)[i] == '\n') {
      ++loc.line;
      loc.col = 1;
    } else {
      ++loc.col;
    }
  }
  return loc;
}

SourceLocation locate_node(ryml::ConstNodeRef node) {
  SourceLocation loc;
  loc.file = current_path();
  if (!node.readable()) {
    return loc;
  }
  auto locate_ptr = [&](const char* ptr) -> bool {
    if (ptr == nullptr) {
      return false;
    }
    for (auto it = g_sources.rbegin(); it != g_sources.rend(); ++it) {
      if (!it->text || it->text->empty()) {
        continue;
      }
      const char* begin = it->text->data();
      const char* end = begin + it->text->size();
      if (ptr >= begin && ptr < end) {
        const std::string saved_path = g_path;
        auto saved_text = g_text;
        g_path = it->path;
        g_text = it->text;
        loc = locate_offset(static_cast<std::size_t>(ptr - begin));
        g_path = saved_path;
        g_text = saved_text;
        return true;
      }
    }
    return false;
  };
  if (node.has_key() && locate_ptr(node.key().str)) {
    return loc;
  }
  if (node.has_val() && locate_ptr(node.val().str)) {
    return loc;
  }
  if ((node.is_map() || node.is_seq()) && node.num_children() > 0) {
    ryml::ConstNodeRef child = node.first_child();
    if (child.has_key() && locate_ptr(child.key().str)) {
      return loc;
    }
    if (child.has_val() && locate_ptr(child.val().str)) {
      return loc;
    }
  }
  std::string fallback_key;
  if (node.has_key()) {
    fallback_key = as_string(node.key());
  } else if ((node.is_map() || node.is_seq()) && node.num_children() > 0 &&
             node.first_child().has_key()) {
    fallback_key = as_string(node.first_child().key());
  } else if (node.has_val()) {
    fallback_key = as_string(node.val());
  }
  if (!fallback_key.empty()) {
    const std::string key = fallback_key;
    const std::string needle = node.has_val() && !node.has_key() && !node.is_map() ? key : key + ":";
    for (const LiveSource& source : g_sources) {
      if (!source.text) {
        continue;
      }
      if (source.path.find("schema") != std::string::npos) {
        continue;
      }
      if (!g_path.empty() && g_path != "<yaml>" && source.path != g_path &&
          source.path.find(g_path) == std::string::npos && g_path.find(source.path) == std::string::npos) {
        continue;
      }
      const auto pos = source.text->find(needle);
      if (pos != std::string::npos) {
        auto it = &source;
        const std::string saved_path = g_path;
        auto saved_text = g_text;
        g_path = it->path;
        g_text = it->text;
        loc = locate_offset(pos);
        g_path = saved_path;
        g_text = saved_text;
        return loc;
      }
    }
  }
  return loc;
}

[[noreturn]] void throw_located(const SourceLocation& loc, const std::string& key_path,
                                const std::string& message) {
  throw Error(loc.file, loc.line, loc.col, key_path, message);
}

std::string strip_parse_prefix(std::string message) {
  const std::string doubled = "YAML parse error: YAML parse error: ";
  if (message.rfind(doubled, 0) == 0) {
    return message.substr(std::string("YAML parse error: ").size());
  }
  return message;
}

void check_type(ryml::ConstNodeRef child, const std::string& key, const std::string& type) {
  if (type == "string") {
    if (!child.has_val()) {
      fail(child, key, "schema type mismatch: expected string");
    }
  } else if (type == "int") {
    if (!child.has_val()) {
      fail(child, key, "schema type mismatch: expected int");
    }
    try {
      parse_int_text(as_string(child.val()), key.c_str());
    } catch (const Error& ex) {
      fail(child, key, ex.detail().empty() ? ex.what() : ex.detail());
    }
  } else if (type == "bool") {
    if (!child.has_val()) {
      fail(child, key, "schema type mismatch: expected bool");
    }
    parse_bool_text(as_string(child.val()), key.c_str());
  } else if (type == "float") {
    if (!child.has_val()) {
      fail(child, key, "schema type mismatch: expected float");
    }
    try {
      parse_float_text(as_string(child.val()), key.c_str());
    } catch (const Error& ex) {
      fail(child, key, ex.detail().empty() ? ex.what() : ex.detail());
    }
  } else if (type == "map") {
    if (!child.is_map()) {
      fail(child, key, "schema type mismatch: expected map");
    }
  } else if (type == "seq") {
    if (!child.is_seq()) {
      fail(child, key, "schema type mismatch: expected seq");
    }
  } else if (!type.empty()) {
    fail(child, key, "unknown schema type for " + key);
  }
}

std::string field_type(ryml::ConstNodeRef field) {
  if (field.has_val()) {
    return as_string(field.val());
  }
  if (field.is_map() && has_child(field, "type") && field["type"].has_val()) {
    return as_string(field["type"].val());
  }
  if (field.is_map()) {
    return "map";
  }
  if (field.is_seq()) {
    return "seq";
  }
  return "";
}

void validate_node(ryml::ConstNodeRef document, ryml::ConstNodeRef schema_node,
                   const std::string& key_path, int depth);

void validate_fields(ryml::ConstNodeRef document, ryml::ConstNodeRef fields, bool required,
                     std::unordered_set<std::string>& allowed, const std::string& key_path,
                     int depth) {
  if (depth > kMaxYamlDepth && (document.is_map() || document.is_seq())) {
    fail(document, key_path, "YAML nesting exceeds " + std::to_string(kMaxYamlDepth));
  }
  if (!fields.readable()) {
    return;
  }
  if (!fields.is_map()) {
    fail(fields, key_path, required ? "schema required section must be a map"
                                    : "schema optional section must be a map");
  }
  for (ryml::ConstNodeRef field : fields.children()) {
    const std::string key = as_string(field.key());
    allowed.insert(key);
    const std::string child_path = key_path.empty() ? key : key_path + "." + key;
    if (!has_child(document, key.c_str())) {
      if (required) {
        fail(document, child_path, "document missing schema field: " + key);
      }
      continue;
    }
    const auto child = document[ryml::to_csubstr(key)];
    const std::string type = field_type(field);
    check_type(child, child_path, type);
    if (field.is_map()) {
      validate_node(child, field, child_path, depth + 1);
    }
  }
}

void validate_node(ryml::ConstNodeRef document, ryml::ConstNodeRef schema_node,
                   const std::string& key_path, int depth) {
  if (depth > kMaxYamlDepth && (document.is_map() || document.is_seq())) {
    fail(document, key_path, "YAML nesting exceeds " + std::to_string(kMaxYamlDepth));
  }
  if (!schema_node.readable() || !schema_node.is_map()) {
    return;
  }
  const bool has_required = has_child(schema_node, "required");
  const bool has_optional = has_child(schema_node, "optional");
  const bool has_items = has_child(schema_node, "items");
  if (!has_required && !has_optional && !has_items) {
    return;
  }
  if (has_items && document.is_seq()) {
    const auto items = schema_node["items"];
    int index = 0;
    for (ryml::ConstNodeRef child : document.children()) {
      const std::string child_path = key_path + "[" + std::to_string(index) + "]";
      const std::string type = field_type(items);
      check_type(child, child_path, type);
      if (items.is_map()) {
        validate_node(child, items, child_path, depth + 1);
      }
      ++index;
    }
  }
  if (!document.is_map()) {
    return;
  }
  std::unordered_set<std::string> allowed;
  if (has_required) {
    validate_fields(document, schema_node["required"], true, allowed, key_path, depth);
  }
  if (has_optional) {
    validate_fields(document, schema_node["optional"], false, allowed, key_path, depth);
  }
  if (has_required || has_optional) {
    for (ryml::ConstNodeRef child : document.children()) {
      if (!child.has_key()) {
        continue;
      }
      const std::string key = as_string(child.key());
      if (allowed.count(key) == 0) {
        const std::string child_path = key_path.empty() ? key : key_path + "." + key;
        fail(child, child_path, "unknown key: " + key);
      }
    }
  }
}

}  // namespace

SourceScope::SourceScope(std::string path, std::string text)
    : previous_path_(g_path), previous_text_(g_text) {
  g_path = std::move(path);
  g_text = std::make_shared<std::string>(std::move(text));
  if (!g_sealed_ref()) {
    g_sources.clear();
  }
}

SourceScope::~SourceScope() {
  g_path = std::move(previous_path_);
  g_text = std::move(previous_text_);
}

std::string as_string(ryml::csubstr text) {
  return std::string(text.str, text.len);
}

[[noreturn]] void on_yaml_error_basic(ryml::csubstr msg, ryml::ErrorDataBasic const&, void*) {
  throw_located(SourceLocation{current_path(), 1, 1}, {}, "YAML error: " + as_string(msg));
}

[[noreturn]] void on_yaml_error_parse(ryml::csubstr msg, ryml::ErrorDataParse const& err, void*) {
  SourceLocation loc;
  loc.file = current_path();
  loc.line = err.ymlloc.line > 0 ? static_cast<int>(err.ymlloc.line) : 1;
  loc.col = err.ymlloc.col > 0 ? static_cast<int>(err.ymlloc.col) : 1;
  if (!err.ymlloc.name.empty()) {
    loc.file = as_string(err.ymlloc.name);
  }
  throw_located(loc, {}, "YAML parse error: " + as_string(msg));
}

[[noreturn]] void on_yaml_error_visit(ryml::csubstr msg, ryml::ErrorDataVisit const& err, void*) {
  SourceLocation loc = locate_offset(0);
  (void)err;
  throw_located(loc, {}, "YAML visit error: " + as_string(msg));
}

void install_yaml_callbacks() {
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

void reject_excessive_nesting(std::string_view text, const std::string& path) {
  int depth = 0;
  bool in_double = false;
  bool in_single = false;
  const std::size_t first = text.find_first_not_of(" \t\r\n");
  // JSON saves are objects. The root '{' is the document, like a YAML block map,
  // so YAML and save JSON both allow 256 nested collections inside the document.
  const int depth_limit =
      (first != std::string_view::npos && text[first] == '{') ? kMaxYamlDepth + 1 : kMaxYamlDepth;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    if (in_double) {
      if (ch == '\\' && i + 1 < text.size()) {
        ++i;
        continue;
      }
      if (ch == '"') {
        in_double = false;
      }
      continue;
    }
    if (in_single) {
      if (ch == '\'') {
        in_single = false;
      }
      continue;
    }
    if (ch == '"') {
      in_double = true;
      continue;
    }
    if (ch == '\'') {
      in_single = true;
      continue;
    }
    if (ch == '[' || ch == '{') {
      ++depth;
      // A JSON save document starts with '{'. That root object is the document
      // itself, matching a YAML block mapping, so it does not consume the cap.
      if (depth > depth_limit) {
        g_path = path;
        g_text = std::make_shared<std::string>(text);
        const SourceLocation loc = locate_offset(i);
        throw Error(path, loc.line, loc.col, {},
                    "YAML nesting exceeds " + std::to_string(kMaxYamlDepth));
      }
    } else if ((ch == ']' || ch == '}') && depth > 0) {
      --depth;
    }
  }
}

void reject_unsafe_input(std::string_view text, const std::string& path) {
  if (text.size() > kMaxYamlBytes) {
    throw Error(path, 1, 1, {}, "YAML input exceeds size cap");
  }
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '\0') {
      const SourceLocation loc = locate_offset(i);
      throw Error(path.empty() ? loc.file : path, loc.line, loc.col, {}, "YAML input contains a NUL byte");
    }
  }
  reject_excessive_nesting(text, path);
}

std::string read_file(const std::string& path) {
  std::string text;
  try {
    text = read_text_file(path);
  } catch (const std::exception&) {
    throw Error(path, 1, 1, {}, "failed to open file: " + path);
  }
  if (text.size() > kMaxYamlBytes) {
    throw Error(path, 1, 1, {}, "YAML input exceeds size cap");
  }
  reject_unsafe_input(text, path);
  return text;
}

bool has_child(ryml::ConstNodeRef node, const char* key) {
  return node.readable() && node.is_map() && node.has_child(ryml::to_csubstr(key));
}

ryml::ConstNodeRef require_child(ryml::ConstNodeRef node, const char* key) {
  if (!has_child(node, key)) {
    fail(node, key, std::string("missing required field: ") + key);
  }
  return node[ryml::to_csubstr(key)];
}

std::string require_string(ryml::ConstNodeRef node, const char* key) {
  const auto child = require_child(node, key);
  if (!child.has_val()) {
    fail(child, key, std::string("field must be a string: ") + key);
  }
  return as_string(child.val());
}

std::string optional_string(ryml::ConstNodeRef node, const char* key, const std::string& fallback) {
  if (!has_child(node, key)) {
    return fallback;
  }
  const auto child = node[ryml::to_csubstr(key)];
  if (!child.has_val()) {
    fail(child, key, std::string("field must be a string: ") + key);
  }
  return as_string(child.val());
}

int parse_int_text(std::string_view text, const char* key) {
  if (text.empty()) {
    fail_at(key, std::string("field must be an integer: ") + key);
  }
  std::size_t index = 0;
  int sign = 1;
  if (text[0] == '-' || text[0] == '+') {
    sign = text[0] == '-' ? -1 : 1;
    index = 1;
  }
  if (index >= text.size()) {
    fail_at(key, std::string("field must be an integer: ") + key);
  }
  long long value = 0;
  for (; index < text.size(); ++index) {
    const char ch = text[index];
    if (ch < '0' || ch > '9') {
      fail_at(key, std::string("field must be an integer: ") + key);
    }
    const int digit = ch - '0';
    if (value > (std::numeric_limits<long long>::max() - digit) / 10) {
      fail_at(key, std::string("integer overflow: ") + key);
    }
    value = value * 10 + digit;
  }
  value *= sign;
  if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
    fail_at(key, std::string("integer overflow: ") + key);
  }
  return static_cast<int>(value);
}

int require_int(ryml::ConstNodeRef node, const char* key) {
  const auto child = require_child(node, key);
  if (!child.has_val()) {
    fail(child, key, std::string("field must be an integer: ") + key);
  }
  try {
    return parse_int_text(as_string(child.val()), key);
  } catch (const Error& ex) {
    fail(child, key, ex.detail().empty() ? ex.what() : ex.detail());
  }
}

int optional_int(ryml::ConstNodeRef node, const char* key, int fallback) {
  if (!has_child(node, key)) {
    return fallback;
  }
  return require_int(node, key);
}

bool parse_bool_text(std::string_view text, const char* key) {
  if (text == "true" || text == "True" || text == "TRUE") {
    return true;
  }
  if (text == "false" || text == "False" || text == "FALSE") {
    return false;
  }
  fail_at(key, std::string("field must be a boolean: ") + key);
}

bool optional_bool(ryml::ConstNodeRef node, const char* key, bool fallback) {
  if (!has_child(node, key)) {
    return fallback;
  }
  const auto child = node[ryml::to_csubstr(key)];
  if (!child.has_val()) {
    fail(child, key, std::string("field must be a boolean: ") + key);
  }
  try {
    return parse_bool_text(as_string(child.val()), key);
  } catch (const Error& ex) {
    fail(child, key, ex.detail().empty() ? ex.what() : ex.detail());
  }
}

float parse_float_text(std::string_view text, const char* key) {
  if (text.empty()) {
    fail_at(key, std::string("field must be a number: ") + key);
  }
  try {
    std::size_t consumed = 0;
    const float value = std::stof(std::string(text), &consumed);
    if (consumed != text.size()) {
      fail_at(key, std::string("field must be a number: ") + key);
    }
    if (!std::isfinite(value)) {
      fail_at(key, std::string("field must be a finite number: ") + key);
    }
    return value;
  } catch (const Error&) {
    throw;
  } catch (...) {
    fail_at(key, std::string("field must be a number: ") + key);
  }
}

float optional_float(ryml::ConstNodeRef node, const char* key, float fallback) {
  if (!has_child(node, key)) {
    return fallback;
  }
  const auto child = node[ryml::to_csubstr(key)];
  if (!child.has_val()) {
    fail(child, key, std::string("field must be a number: ") + key);
  }
  try {
    return parse_float_text(as_string(child.val()), key);
  } catch (const Error& ex) {
    fail(child, key, ex.detail().empty() ? ex.what() : ex.detail());
  }
}

int parse_signed_bonus(std::string_view text, const char* key) {
  if (!text.empty() && text.front() == '+') {
    text.remove_prefix(1);
  }
  return parse_int_text(text, key);
}

ParsedYaml parse_yaml(std::string yaml, const std::string& path) {
  install_yaml_callbacks();
  const std::string resolved = path.empty() ? current_path() : path;
  reject_unsafe_input(yaml, resolved);
  ParsedYaml parsed;
  parsed.path = resolved;
  parsed.storage = std::make_shared<std::string>(std::move(yaml));
  g_path = resolved;
  g_text = parsed.storage;
  if (!g_sealed_ref()) {
    g_sources.push_back(LiveSource{resolved, parsed.storage});
  }
  if (g_sources.size() > 32) {
    g_sources.erase(g_sources.begin());
  }
  try {
    parsed.tree = ryml::parse_in_place(ryml::to_csubstr(resolved), ryml::to_substr(*parsed.storage));
  } catch (const Error& ex) {
    throw Error(ex.file().empty() ? resolved : ex.file(), ex.line(), ex.col(), ex.key_path(),
                strip_parse_prefix(ex.detail().empty() ? ex.what() : ex.detail()));
  } catch (const std::exception& ex) {
    throw Error(resolved, 1, 1, {}, strip_parse_prefix(ex.what()));
  }
  if (!parsed.tree.rootref().readable()) {
    throw Error(resolved, 1, 1, {}, "YAML document is empty");
  }
  reject_duplicate_keys(parsed.tree.rootref());
  return parsed;
}

ParsedYaml parse_yaml_file(const std::string& path) {
  return parse_yaml(read_file(path), path);
}

void require_schema_version(ryml::ConstNodeRef root, int expected) {
  const int version = require_int(root, "schema_version");
  if (version != expected) {
    fail(root["schema_version"], "schema_version", "unsupported schema_version");
  }
}

void reject_duplicate_keys(ryml::ConstNodeRef node, const std::string& key_path) {
  struct Frame {
    ryml::ConstNodeRef node;
    std::string path;
    int depth = 0;
  };
  std::vector<Frame> stack;
  stack.push_back(Frame{node, key_path, 0});
  while (!stack.empty()) {
    Frame frame = std::move(stack.back());
    stack.pop_back();
    if (!frame.node.readable()) {
      continue;
    }
    if ((frame.node.is_map() || frame.node.is_seq()) && frame.depth > kMaxYamlDepth) {
      fail(frame.node, frame.path, "YAML nesting exceeds " + std::to_string(kMaxYamlDepth));
    }
    if (frame.node.is_map()) {
      std::unordered_set<std::string> seen;
      for (ryml::ConstNodeRef child : frame.node.children()) {
        if (!child.has_key()) {
          continue;
        }
        const std::string key = as_string(child.key());
        const std::string child_path = frame.path.empty() ? key : frame.path + "." + key;
        if (!seen.insert(key).second) {
          fail(child, child_path, "duplicate mapping key: " + key);
        }
        stack.push_back(Frame{child, child_path, frame.depth + 1});
      }
      continue;
    }
    if (frame.node.is_seq()) {
      int index = 0;
      for (ryml::ConstNodeRef child : frame.node.children()) {
        stack.push_back(
            Frame{child, frame.path + "[" + std::to_string(index) + "]", frame.depth + 1});
        ++index;
      }
    }
  }
}

void validate_against_schema(ryml::ConstNodeRef document, ryml::ConstNodeRef schema) {
  require_schema_version(schema, require_int(document, "schema_version"));
  reject_duplicate_keys(document);
  validate_node(document, schema, {}, 0);
}

SourceLocation location_of(ryml::ConstNodeRef node) { return locate_node(node); }

void fail(ryml::ConstNodeRef node, const std::string& key_path, const std::string& message) {
  const SourceLocation loc = locate_node(node);
  throw_located(loc, key_path, message);
}

void fail_at(const std::string& key_path, const std::string& message) {
  throw_located(SourceLocation{current_path(), 1, 1}, key_path, message);
}

void require_range(ryml::ConstNodeRef node, const char* key, int value, int min, int max) {
  if (value < min || value > max) {
    const auto child = has_child(node, key) ? node[ryml::to_csubstr(key)] : node;
    fail(child, key, std::string(key) + " must be between " + std::to_string(min) + " and " +
                         std::to_string(max));
  }
}

void require_finite_positive(ryml::ConstNodeRef node, const char* key, float value) {
  if (!std::isfinite(value) || value <= 0.0f) {
    const auto child = has_child(node, key) ? node[ryml::to_csubstr(key)] : node;
    fail(child, key, std::string(key) + " must be a finite positive number");
  }
}

}  // namespace yaml_io
}  // namespace hexcore

namespace hexcore {
void clear_yaml_sources() {
  yaml_io::g_sealed_ref() = true;
  yaml_io::g_sources_ref().clear();
  std::vector<yaml_io::LiveSource>().swap(yaml_io::g_sources_ref());
  yaml_io::g_text_ref().reset();
  yaml_io::g_path_ref() = "<yaml>";
}
}  // namespace hexcore

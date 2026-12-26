// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>
#include <vector>

namespace hexcore {

enum class Severity { Error, Warning, Note };

struct Diagnostic {
  std::string file;
  int line = 1;
  int col = 1;
  Severity severity = Severity::Error;
  std::string message;
  std::string key_path;

  std::string format() const;
};

class DiagnosticBag {
 public:
  void error(std::string file, int line, int col, std::string message, std::string key_path = {});
  void warning(std::string file, int line, int col, std::string message, std::string key_path = {});
  void note(std::string file, int line, int col, std::string message, std::string key_path = {});
  void add(Diagnostic diagnostic);
  void add_from_exception(const std::string& fallback_file, const std::exception& ex);

  bool has_errors() const;
  int error_count() const;
  int warning_count() const;
  const std::vector<Diagnostic>& items() const { return items_; }
  std::string format_all() const;
  void dedupe();

 private:
  std::vector<Diagnostic> items_;
};

}  // namespace hexcore

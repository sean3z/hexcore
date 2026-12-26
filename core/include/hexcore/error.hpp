// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdexcept>
#include <string>

namespace hexcore {

class Error : public std::runtime_error {
 public:
  explicit Error(const std::string& message) : std::runtime_error(message) {}

  Error(std::string file, int line, int col, std::string key_path, std::string message,
        bool warning = false)
      : std::runtime_error(format(file, line, col, key_path, message, warning)),
        file_(std::move(file)),
        key_path_(std::move(key_path)),
        detail_(std::move(message)),
        line_(line),
        col_(col),
        warning_(warning) {}

  const std::string& file() const { return file_; }
  int line() const { return line_; }
  int col() const { return col_; }
  const std::string& key_path() const { return key_path_; }
  const std::string& detail() const { return detail_; }
  bool warning() const { return warning_; }
  bool located() const { return !file_.empty() || line_ > 0 || col_ > 0 || !key_path_.empty(); }

  static std::string format(const std::string& file, int line, int col, const std::string& key_path,
                            const std::string& message, bool warning = false) {
    std::string out;
    if (!file.empty()) {
      out += file;
      out += ':';
    } else {
      out += "<yaml>:";
    }
    out += std::to_string(line > 0 ? line : 1);
    out += ':';
    out += std::to_string(col > 0 ? col : 1);
    out += warning ? ": warning: " : ": error: ";
    out += message;
    if (!key_path.empty()) {
      out += " [";
      out += key_path;
      out += ']';
    }
    return out;
  }

 private:
  std::string file_;
  std::string key_path_;
  std::string detail_;
  int line_ = 0;
  int col_ = 0;
  bool warning_ = false;
};

}  // namespace hexcore

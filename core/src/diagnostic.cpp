// SPDX-License-Identifier: Apache-2.0
#include "hexcore/diagnostic.hpp"

#include "hexcore/error.hpp"

#include <exception>
#include <sstream>
#include <unordered_set>

namespace hexcore {

std::string Diagnostic::format() const {
  if (severity == Severity::Note) {
    std::string out = Error::format(file, line, col, key_path, message, false);
    const auto pos = out.find(": error: ");
    if (pos != std::string::npos) {
      out.replace(pos, 9, ": note: ");
    }
    return out;
  }
  return Error::format(file, line, col, key_path, message, severity == Severity::Warning);
}

void DiagnosticBag::error(std::string file, int line, int col, std::string message,
                          std::string key_path) {
  items_.push_back(Diagnostic{std::move(file), line, col, Severity::Error, std::move(message),
                              std::move(key_path)});
}

void DiagnosticBag::warning(std::string file, int line, int col, std::string message,
                            std::string key_path) {
  items_.push_back(Diagnostic{std::move(file), line, col, Severity::Warning, std::move(message),
                              std::move(key_path)});
}

void DiagnosticBag::note(std::string file, int line, int col, std::string message,
                         std::string key_path) {
  items_.push_back(Diagnostic{std::move(file), line, col, Severity::Note, std::move(message),
                              std::move(key_path)});
}

void DiagnosticBag::add(Diagnostic diagnostic) { items_.push_back(std::move(diagnostic)); }

void DiagnosticBag::dedupe() {
  std::unordered_set<std::string> seen;
  std::vector<Diagnostic> unique;
  unique.reserve(items_.size());
  for (Diagnostic& item : items_) {
    const std::string key = item.format();
    if (!seen.insert(key).second) {
      continue;
    }
    unique.push_back(std::move(item));
  }
  items_ = std::move(unique);
}

void DiagnosticBag::add_from_exception(const std::string& fallback_file, const std::exception& ex) {
  if (const auto* located = dynamic_cast<const Error*>(&ex); located != nullptr && located->located()) {
    Diagnostic diagnostic;
    diagnostic.file = located->file().empty() ? fallback_file : located->file();
    diagnostic.line = located->line() > 0 ? located->line() : 1;
    diagnostic.col = located->col() > 0 ? located->col() : 1;
    diagnostic.severity = located->warning() ? Severity::Warning : Severity::Error;
    std::string message = located->detail().empty() ? located->what() : located->detail();
    const std::string marker = ": error: ";
    const auto nested = message.find(marker);
    if (nested != std::string::npos && message.find(":1:1: error: ") != std::string::npos) {
      message = message.substr(nested + marker.size());
      const auto bracket = message.rfind(" [");
      if (bracket != std::string::npos) {
        message = message.substr(0, bracket);
      }
    }
    diagnostic.message = std::move(message);
    diagnostic.key_path = located->key_path();
    items_.push_back(std::move(diagnostic));
    return;
  }
  error(fallback_file, 1, 1, ex.what());
}

bool DiagnosticBag::has_errors() const { return error_count() > 0; }

int DiagnosticBag::error_count() const {
  int count = 0;
  for (const Diagnostic& item : items_) {
    if (item.severity == Severity::Error) {
      ++count;
    }
  }
  return count;
}

int DiagnosticBag::warning_count() const {
  int count = 0;
  for (const Diagnostic& item : items_) {
    if (item.severity == Severity::Warning) {
      ++count;
    }
  }
  return count;
}

std::string DiagnosticBag::format_all() const {
  std::ostringstream out;
  std::unordered_set<std::string> seen;
  for (const Diagnostic& item : items_) {
    const std::string line = item.format();
    if (!seen.insert(line).second) {
      continue;
    }
    out << line << '\n';
  }
  return out.str();
}

}  // namespace hexcore

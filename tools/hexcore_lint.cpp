// SPDX-License-Identifier: Apache-2.0
#include "hexcore/lint.hpp"

#include <iostream>
#include <string>

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: hexcore-lint <campaign-or-content-dir>\n";
    return 2;
  }
  const auto result = hexcore::lint_path(argv[1]);
  if (!result) {
    std::cerr << result.error() << '\n';
    return 2;
  }
  const hexcore::DiagnosticBag& bag = *result;
  const std::string text = bag.format_all();
  if (!text.empty()) {
    std::cout << text;
  }
  if (bag.has_errors()) {
    std::cerr << bag.error_count() << " error(s), " << bag.warning_count() << " warning(s)\n";
    return 1;
  }
  std::cout << "hexcore-lint: " << bag.warning_count() << " warning(s), 0 errors\n";
  return 0;
}

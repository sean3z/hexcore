// SPDX-License-Identifier: Apache-2.0
#include "hexcore/campaign.hpp"
#include "hexcore/lint.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace {

void use_unique_lint_cache() {
  if (const char* existing = std::getenv("HEXCORE_PACK_CACHE")) {
    if (existing[0] != '\0') {
      return;
    }
  }
#ifdef _WIN32
  const int pid = _getpid();
#else
  const int pid = getpid();
#endif
  const std::string cache =
      (std::filesystem::temp_directory_path() / ("hexcore-lint-cache-" + std::to_string(pid))).string();
#ifdef _WIN32
  _putenv_s("HEXCORE_PACK_CACHE", cache.c_str());
#else
  setenv("HEXCORE_PACK_CACHE", cache.c_str(), 1);
#endif
}

}  // namespace

int main(int argc, char** argv) {
  use_unique_lint_cache();
  if (argc == 3 && std::string(argv[1]) == "--save") {
    try {
      (void)hexcore::load_campaign_save_file(argv[2]);
    } catch (const std::exception& ex) {
      std::cout << ex.what() << '\n';
      return 1;
    }
    std::cout << "hexcore-lint: save ok\n";
    return 0;
  }
  if (argc != 2) {
    std::cerr << "usage: hexcore-lint <campaign-pack-or-content-dir>\n";
    std::cerr << "       hexcore-lint --save <save.json>\n";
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

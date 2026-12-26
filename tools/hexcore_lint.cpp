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

void set_env(const char* key, const std::string& value) {
#ifdef _WIN32
  _putenv_s(key, value.c_str());
#else
  setenv(key, value.c_str(), 1);
#endif
}

}  // namespace

int main(int argc, char** argv) {
  use_unique_lint_cache();
  hexcore::LintOptions options;
  std::string path;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--save" && i + 1 < argc) {
      try {
        (void)hexcore::load_campaign_save_file(argv[i + 1]);
      } catch (const std::exception& ex) {
        std::cout << ex.what() << '\n';
        return 1;
      }
      std::cout << "hexcore-lint: save ok\n";
      return 0;
    }
    if ((arg == "--schema-root" || arg == "--data-root" || arg == "--asset-root") && i + 1 < argc) {
      const std::string value = argv[++i];
      if (arg == "--schema-root") {
        options.schema_root = value;
        set_env("HEXCORE_SCHEMA_ROOT", value);
      } else if (arg == "--data-root") {
        options.data_root = value;
        set_env("HEXCORE_DATA_ROOT", value);
      } else {
        options.asset_root = value;
        set_env("HEXCORE_ASSET_ROOT", value);
      }
      continue;
    }
    if (!arg.empty() && arg[0] == '-') {
      std::cerr << "unknown option: " << arg << '\n';
      return 2;
    }
    if (!path.empty()) {
      std::cerr << "usage: hexcore-lint [--schema-root dir] [--data-root dir] [--asset-root dir] <campaign-pack-or-content-dir>\n";
      return 2;
    }
    path = arg;
  }
  if (path.empty()) {
    std::cerr << "usage: hexcore-lint [--schema-root dir] [--data-root dir] [--asset-root dir] <campaign-pack-or-content-dir>\n";
    std::cerr << "       hexcore-lint --save <save.json>\n";
    return 2;
  }
  const auto result = hexcore::lint_path(path, options);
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

// SPDX-License-Identifier: Apache-2.0
#include "hexcore/hxpak.hpp"
#include "hexcore/lint.hpp"
#include "hexcore/pack.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int usage() {
  std::cerr << "usage: hexcore-pack build <dir> -o <file.hxpak>\n";
  std::cerr << "       hexcore-pack sign <file.hxpak> --key <ed25519 PEM>\n";
  std::cerr << "       hexcore-pack verify <file.hxpak>\n";
  std::cerr << "       hexcore-pack keygen --out <prefix>\n";
  std::cerr << "       hexcore-pack validate-scene <file.tscn> --pack <dir> [--shipped <dir>]\n";
  return 2;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    return usage();
  }
  const std::string command = argv[1];
  if (command == "keygen") {
    if (argc != 4 || std::string(argv[2]) != "--out") {
      return usage();
    }
    std::string public_b64;
    std::string secret_hex;
    hexcore::generate_ed25519_keypair(public_b64, secret_hex);
    const std::string prefix = argv[3];
    {
      std::ofstream pub(prefix + ".pub");
      pub << public_b64 << "\n";
    }
    {
      std::ofstream key(prefix + ".key");
      key << secret_hex << "\n";
    }
    std::cout << "wrote " << prefix << ".pub and " << prefix << ".key\n";
    return 0;
  }
  if (command == "validate-scene") {
    if (argc < 5) {
      return usage();
    }
    std::string scene = argv[2];
    std::string pack;
    std::string shipped;
    for (int i = 3; i < argc; ++i) {
      const std::string arg = argv[i];
      if (arg == "--pack" && i + 1 < argc) {
        pack = argv[++i];
      } else if (arg == "--shipped" && i + 1 < argc) {
        shipped = argv[++i];
      } else {
        return usage();
      }
    }
    if (pack.empty()) {
      return usage();
    }
    const std::string error = hexcore::validate_map_scene(scene, pack, shipped);
    if (!error.empty()) {
      std::cerr << error << '\n';
      return 1;
    }
    std::cout << "SCENE_OK\n";
    return 0;
  }
  if (argc < 3) {
    return usage();
  }
  try {
    if (command == "build") {
      std::string source;
      std::string output;
      for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-o" && i + 1 < argc) {
          output = argv[++i];
        } else if (source.empty()) {
          source = arg;
        } else {
          return usage();
        }
      }
      if (source.empty() || output.empty()) {
        return usage();
      }
      const char* skip_lint = std::getenv("HEXCORE_PACK_SKIP_LINT");
      if (skip_lint == nullptr || skip_lint[0] == '\0') {
        const auto lint = hexcore::lint_path(source);
        if (!lint) {
          std::cerr << lint.error() << '\n';
          return 1;
        }
        if (lint->has_errors()) {
          std::cerr << lint->format_all();
          return 1;
        }
      }
      hexcore::build_hxpak(source, output);
      std::cout << "built " << output << '\n';
      return 0;
    }
    if (command == "sign") {
      if (argc != 5 || std::string(argv[3]) != "--key") {
        return usage();
      }
      hexcore::sign_hxpak(argv[2], argv[4]);
      std::cout << "signed " << argv[2] << '\n';
      return 0;
    }
    if (command == "verify") {
      const hexcore::HxpakStatus status = hexcore::verify_hxpak(argv[2]);
      if (!status.ok) {
        std::cerr << status.reason << '\n';
        return 1;
      }
      std::cout << status.manifest.id << " " << status.manifest.version << " "
                << (status.modded ? "Modded" : "official") << '\n';
      if (!status.reason.empty()) {
        std::cout << status.reason << '\n';
      }
      return 0;
    }
  } catch (const std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 1;
  }
  return usage();
}

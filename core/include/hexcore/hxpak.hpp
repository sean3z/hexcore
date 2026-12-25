// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hexcore {

inline constexpr const char* kOfficialPackPublicKeyB64 = "uaXsjYIV089N3oSNPyYSyuBkuO8/YZn8/QpPlyKXUew=";

struct HxpakFile {
  std::string path;
  std::uint64_t size = 0;
  std::string sha256;
};

struct HxpakManifest {
  int schema_version = 1;
  std::string id;
  std::string version;
  std::string engine_min;
  std::vector<HxpakFile> files;
  std::string bytes;
  std::string sha256;
};

struct HxpakStatus {
  bool ok = false;
  bool modded = true;
  bool hashes_ok = false;
  bool signature_ok = false;
  bool official = false;
  std::string reason;
  HxpakManifest manifest;
};

struct HandshakePack {
  std::string id;
  std::string version;
  std::string manifest_hash;
};

std::string sha256_hex(const std::string& bytes);
std::string sha256_file(const std::string& path);

void build_hxpak(const std::string& source_dir, const std::string& out_path);
void sign_hxpak(const std::string& pack_path, const std::string& pem_path);
HxpakStatus verify_hxpak(const std::string& pack_path,
                         const std::vector<std::string>& extra_public_keys_b64 = {});

// Verify, then extract content into dest_dir. Hash or signature problems mark
// the pack Modded and still extract. A pack that cannot be read throws.
HxpakStatus extract_hxpak(const std::string& pack_path, const std::string& dest_dir,
                          const std::vector<std::string>& extra_public_keys_b64 = {});

std::vector<HandshakePack> active_handshake_packs();
void set_active_handshake_packs(std::vector<HandshakePack> packs);
bool active_content_modded();
void set_active_content_modded(bool modded);

// Empty when the client's packs match the host. Otherwise a message naming the pack.
std::string pack_handshake_error(const std::vector<HandshakePack>& host,
                                 const std::vector<HandshakePack>& client);

void generate_ed25519_keypair(std::string& public_b64, std::string& secret_seed_hex);
void sign_hxpak_with_seed(const std::string& pack_path, const std::string& secret_seed_hex);

}  // namespace hexcore

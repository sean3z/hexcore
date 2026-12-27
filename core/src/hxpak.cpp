// SPDX-License-Identifier: Apache-2.0
#include "hexcore/hxpak.hpp"

#include "hexcore/error.hpp"
#include "hexcore/files.hpp"
#include "hexcore/protocol.hpp"
#include "hexcore/zip_io.hpp"
#include "miniz.h"
extern "C" {
#include "tweetnacl.h"
}

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

std::vector<HandshakePack> g_handshake;
bool g_modded = false;

std::string read_bytes(const fs::path& path) {
  const auto bytes = read_binary_file(path.generic_string());
  return std::string(bytes.begin(), bytes.end());
}

void write_bytes(const fs::path& path, const std::string& bytes) {
  fs::create_directories(path.parent_path());
  std::ofstream out(path, std::ios::binary);
  if (!out) {
    throw Error("cannot write " + path.string());
  }
  out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::string b64_encode(const unsigned char* data, std::size_t size) {
  static constexpr char kTable[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  for (std::size_t i = 0; i < size; i += 3) {
    const unsigned int n = (static_cast<unsigned int>(data[i]) << 16) |
                           ((i + 1 < size ? data[i + 1] : 0) << 8) |
                           (i + 2 < size ? data[i + 2] : 0);
    out.push_back(kTable[(n >> 18) & 63]);
    out.push_back(kTable[(n >> 12) & 63]);
    out.push_back(i + 1 < size ? kTable[(n >> 6) & 63] : '=');
    out.push_back(i + 2 < size ? kTable[n & 63] : '=');
  }
  return out;
}

std::vector<unsigned char> b64_decode(const std::string& text) {
  auto value = [](char ch) -> int {
    if (ch >= 'A' && ch <= 'Z') return ch - 'A';
    if (ch >= 'a' && ch <= 'z') return ch - 'a' + 26;
    if (ch >= '0' && ch <= '9') return ch - '0' + 52;
    if (ch == '+') return 62;
    if (ch == '/') return 63;
    return -1;
  };
  std::vector<unsigned char> out;
  int bits = 0;
  int buffer = 0;
  for (char ch : text) {
    if (ch == '=' || ch == '\n' || ch == '\r' || ch == ' ') {
      continue;
    }
    const int v = value(ch);
    if (v < 0) {
      throw Error("invalid base64");
    }
    buffer = (buffer << 6) | v;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      out.push_back(static_cast<unsigned char>((buffer >> bits) & 0xff));
    }
  }
  return out;
}

std::string yaml_scalar(const std::string& text, const std::string& key) {
  std::istringstream in(text);
  std::string line;
  const std::string prefix = key + ":";
  while (std::getline(in, line)) {
    if (line.rfind(prefix, 0) != 0) {
      continue;
    }
    std::string value = line.substr(prefix.size());
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
      value.erase(value.begin());
    }
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
      value = value.substr(1, value.size() - 2);
    }
    return value;
  }
  return {};
}

HxpakManifest parse_manifest(const std::string& bytes) {
  HxpakManifest manifest;
  manifest.bytes = bytes;
  manifest.sha256 = sha256_hex(bytes);
  const std::string schema = yaml_scalar(bytes, "schema_version");
  manifest.schema_version = schema.empty() ? 1 : std::stoi(schema);
  manifest.id = yaml_scalar(bytes, "id");
  manifest.version = yaml_scalar(bytes, "version");
  manifest.engine_min = yaml_scalar(bytes, "engine_min");
  std::istringstream in(bytes);
  std::string line;
  HxpakFile current;
  bool in_file = false;
  auto flush = [&]() {
    if (in_file && !current.path.empty()) {
      manifest.files.push_back(current);
    }
    current = {};
    in_file = false;
  };
  while (std::getline(in, line)) {
    const auto path_pos = line.find("path:");
    if (line.find("- ") != std::string::npos && path_pos != std::string::npos) {
      flush();
      in_file = true;
      current.path = line.substr(path_pos + 5);
      while (!current.path.empty() && current.path.front() == ' ') {
        current.path.erase(current.path.begin());
      }
      continue;
    }
    if (!in_file) {
      continue;
    }
    const auto size_pos = line.find("size:");
    const auto hash_pos = line.find("sha256:");
    if (size_pos != std::string::npos) {
      current.size = static_cast<std::uint64_t>(std::stoull(line.substr(size_pos + 5)));
    } else if (hash_pos != std::string::npos) {
      current.sha256 = line.substr(hash_pos + 7);
      while (!current.sha256.empty() && current.sha256.front() == ' ') {
        current.sha256.erase(current.sha256.begin());
      }
    }
  }
  flush();
  return manifest;
}

std::string zip_entry(const std::string& zip_path, const std::string& name) {
  const auto pack_bytes = read_binary_file(zip_path);
  mz_zip_archive zip{};
  if (!mz_zip_reader_init_mem(&zip, pack_bytes.data(), pack_bytes.size(), 0)) {
    throw Error("cannot open pack: " + zip_path);
  }
  std::size_t size = 0;
  void* data = mz_zip_reader_extract_file_to_heap(&zip, name.c_str(), &size, 0);
  mz_zip_reader_end(&zip);
  if (data == nullptr) {
    return {};
  }
  std::string out(static_cast<char*>(data), size);
  mz_free(data);
  return out;
}

bool zip_has(const std::string& zip_path, const std::string& name) {
  try {
    const auto pack_bytes = read_binary_file(zip_path);
    mz_zip_archive zip{};
    if (!mz_zip_reader_init_mem(&zip, pack_bytes.data(), pack_bytes.size(), 0)) {
      return false;
    }
    const int index = mz_zip_reader_locate_file(&zip, name.c_str(), nullptr, 0);
    mz_zip_reader_end(&zip);
    return index >= 0;
  } catch (const std::exception&) {
    return false;
  }
}

std::vector<unsigned char> official_key() {
  return b64_decode(kOfficialPackPublicKeyB64);
}

bool key_matches(const std::vector<unsigned char>& key, const std::string& manifest,
                 const std::string& signature) {
  if (key.size() != 32 || signature.size() != 64) {
    return false;
  }
  std::string signed_message = signature + manifest;
  std::string opened(signed_message.size(), '\0');
  unsigned long long opened_len = 0;
  const int rc = crypto_sign_open(reinterpret_cast<unsigned char*>(opened.data()), &opened_len,
                                  reinterpret_cast<const unsigned char*>(signed_message.data()),
                                  signed_message.size(), key.data());
  return rc == 0;
}

std::vector<unsigned char> seed_from_pem(const std::string& pem) {
  std::string body;
  std::istringstream in(pem);
  std::string line;
  bool inside = false;
  while (std::getline(in, line)) {
    if (line.find("BEGIN") != std::string::npos) {
      inside = true;
      continue;
    }
    if (line.find("END") != std::string::npos) {
      break;
    }
    if (inside) {
      body += line;
    }
  }
  const auto der = b64_decode(body);
  if (der.size() < 32) {
    throw Error("PEM does not contain an ed25519 private key");
  }
  // PKCS#8 Ed25519 stores the 32-byte seed in the final OCTET STRING.
  return std::vector<unsigned char>(der.end() - 32, der.end());
}

extern "C" int crypto_sign_seed_keypair(unsigned char* pk, unsigned char* sk, const unsigned char* seed);

void derive_public(const std::vector<unsigned char>& seed, unsigned char public_key[32],
                   unsigned char secret[64]) {
  crypto_sign_seed_keypair(public_key, secret, seed.data());
}

std::string sign_manifest(const std::string& manifest, const std::vector<unsigned char>& seed) {
  unsigned char public_key[32];
  unsigned char secret[64];
  derive_public(seed, public_key, secret);
  std::string signed_message(64 + manifest.size(), '\0');
  unsigned long long signed_len = 0;
  crypto_sign(reinterpret_cast<unsigned char*>(signed_message.data()), &signed_len,
              reinterpret_cast<const unsigned char*>(manifest.data()), manifest.size(), secret);
  return signed_message.substr(0, 64);
}

std::string build_manifest_text(const fs::path& root, const std::string& id, const std::string& version,
                                std::vector<fs::path>& files) {
  std::ostringstream out;
  out << "schema_version: 1\n";
  out << "id: " << id << "\n";
  out << "version: " << version << "\n";
  out << "engine_min: " << kGameVersion << "\n";
  out << "files:\n";
  for (const fs::path& file : files) {
    const std::string rel = fs::relative(file, root).generic_string();
    const std::string bytes = read_bytes(file);
    out << "  - path: " << rel << "\n";
    out << "    size: " << bytes.size() << "\n";
    out << "    sha256: " << sha256_hex(bytes) << "\n";
  }
  return out.str();
}

std::string build_cache(const fs::path& root, const std::vector<fs::path>& files) {
  std::string out = "HXCACHE1";
  auto put_u32 = [&](std::uint32_t value) {
    out.push_back(static_cast<char>(value & 0xff));
    out.push_back(static_cast<char>((value >> 8) & 0xff));
    out.push_back(static_cast<char>((value >> 16) & 0xff));
    out.push_back(static_cast<char>((value >> 24) & 0xff));
  };
  put_u32(static_cast<std::uint32_t>(files.size()));
  for (const fs::path& file : files) {
    const std::string rel = fs::relative(file, root).generic_string();
    const std::string bytes = read_bytes(file);
    put_u32(static_cast<std::uint32_t>(rel.size()));
    out += rel;
    put_u32(static_cast<std::uint32_t>(bytes.size()));
    out += bytes;
  }
  return out;
}

}  // namespace

void build_hxpak(const std::string& source_dir, const std::string& out_path) {
  const fs::path root = fs::absolute(source_dir);
  if (!fs::is_directory(root)) {
    throw Error("pack source is not a directory: " + source_dir);
  }
  std::vector<fs::path> files;
  for (const auto& entry : fs::recursive_directory_iterator(root)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    const std::string name = entry.path().filename().string();
    if (name == "manifest.yaml" || name == "manifest.sig" || name == "content.cache") {
      continue;
    }
    files.push_back(entry.path());
  }
  std::sort(files.begin(), files.end());
  std::string id = root.filename().string();
  std::string version = "0.1.0";
  if (fs::exists(root / "pack.yaml")) {
    const std::string pack = read_bytes(root / "pack.yaml");
    const std::string pack_id = yaml_scalar(pack, "id");
    const std::string pack_version = yaml_scalar(pack, "version");
    if (!pack_id.empty()) {
      id = pack_id;
    }
    if (!pack_version.empty()) {
      version = pack_version;
    }
  }
  const fs::path staging = fs::temp_directory_path() / ("hexcore-hxpak-" + id);
  std::error_code ec;
  fs::remove_all(staging, ec);
  fs::create_directories(staging);
  for (const fs::path& file : files) {
    const fs::path dest = staging / fs::relative(file, root);
    fs::create_directories(dest.parent_path());
    fs::copy_file(file, dest, fs::copy_options::overwrite_existing);
  }
  write_bytes(staging / "content.cache", build_cache(root, files));
  files.push_back(staging / "content.cache");
  // Hash content.cache from the staging copy.
  std::vector<fs::path> hashed;
  for (const auto& entry : fs::recursive_directory_iterator(staging)) {
    if (entry.is_regular_file()) {
      hashed.push_back(entry.path());
    }
  }
  std::sort(hashed.begin(), hashed.end());
  write_bytes(staging / "manifest.yaml", build_manifest_text(staging, id, version, hashed));
  fs::create_directories(fs::path(out_path).parent_path());
  write_zip_archive(staging.string(), out_path);
  fs::remove_all(staging, ec);
}

void sign_hxpak_with_seed(const std::string& pack_path, const std::string& secret_seed_hex) {
  if (secret_seed_hex.size() != 64) {
    throw Error("ed25519 seed hex must be 64 characters");
  }
  std::vector<unsigned char> seed(32);
  for (int i = 0; i < 32; ++i) {
    seed[static_cast<std::size_t>(i)] = static_cast<unsigned char>(
        std::stoi(secret_seed_hex.substr(static_cast<std::size_t>(i * 2), 2), nullptr, 16));
  }
  const std::string manifest = zip_entry(pack_path, "manifest.yaml");
  if (manifest.empty()) {
    throw Error("pack has no manifest.yaml");
  }
  const std::string signature = sign_manifest(manifest, seed);
  const fs::path staging = fs::temp_directory_path() / "hexcore-hxpak-sign";
  std::error_code ec;
  fs::remove_all(staging, ec);
  extract_zip_archive(pack_path, staging.string());
  write_bytes(staging / "manifest.sig", signature);
  write_zip_archive(staging.string(), pack_path);
  fs::remove_all(staging, ec);
}

void sign_hxpak(const std::string& pack_path, const std::string& pem_path) {
  const auto seed = seed_from_pem(read_bytes(pem_path));
  std::ostringstream hex;
  for (unsigned char byte : seed) {
    const char* digits = "0123456789abcdef";
    hex << digits[byte >> 4] << digits[byte & 0xf];
  }
  sign_hxpak_with_seed(pack_path, hex.str());
}

HxpakStatus verify_hxpak(const std::string& pack_path,
                         const std::vector<std::string>& extra_public_keys_b64) {
  HxpakStatus status;
  const std::string manifest_bytes = zip_entry(pack_path, "manifest.yaml");
  if (manifest_bytes.empty()) {
    status.reason = "missing manifest.yaml";
    status.modded = true;
    return status;
  }
  status.manifest = parse_manifest(manifest_bytes);
  status.hashes_ok = true;
  for (const HxpakFile& file : status.manifest.files) {
    const std::string bytes = zip_entry(pack_path, file.path);
    if (bytes.size() != file.size || sha256_hex(bytes) != file.sha256) {
      status.hashes_ok = false;
      status.reason = "hash mismatch: " + file.path;
      break;
    }
  }
  const std::string signature = zip_has(pack_path, "manifest.sig") ? zip_entry(pack_path, "manifest.sig") : "";
  std::vector<std::vector<unsigned char>> keys;
  keys.push_back(official_key());
  for (const std::string& extra : extra_public_keys_b64) {
    keys.push_back(b64_decode(extra));
  }
  bool matched_official = false;
  bool matched_any = false;
  for (std::size_t i = 0; i < keys.size(); ++i) {
    if (key_matches(keys[i], manifest_bytes, signature)) {
      matched_any = true;
      if (i == 0) {
        matched_official = true;
      }
    }
  }
  status.signature_ok = matched_any;
  status.official = matched_official && status.hashes_ok;
  status.modded = !status.official;
  status.ok = true;
  if (signature.empty()) {
    status.reason = "unsigned pack";
  } else if (!matched_any) {
    status.reason = "signature is not from a trusted key";
  } else if (!status.hashes_ok) {
    status.reason = status.reason.empty() ? "hash mismatch" : status.reason;
  } else if (!matched_official) {
    status.reason = "signed by a test or extra key";
    // Extra keys used by tests count as verified for that key, but the player
    // trust set is only the official key. Callers that pass extra keys treat a
    // matching extra key plus intact hashes as verified.
    status.modded = extra_public_keys_b64.empty();
    status.signature_ok = true;
  }
  if (!extra_public_keys_b64.empty() && matched_any && status.hashes_ok) {
    status.modded = false;
    status.reason.clear();
  }
  return status;
}

HxpakStatus extract_hxpak(const std::string& pack_path, const std::string& dest_dir,
                          const std::vector<std::string>& extra_public_keys_b64) {
  HxpakStatus status = verify_hxpak(pack_path, extra_public_keys_b64);
  fs::create_directories(dest_dir);
  const std::string cache = zip_entry(pack_path, "content.cache");
  if (cache.size() >= 12 && cache.rfind("HXCACHE1", 0) == 0) {
    std::size_t offset = 8;
    auto read_u32 = [&]() -> std::uint32_t {
      if (offset + 4 > cache.size()) {
        throw Error("truncated content cache");
      }
      const auto* p = reinterpret_cast<const unsigned char*>(cache.data() + offset);
      offset += 4;
      return static_cast<std::uint32_t>(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
    };
    const std::uint32_t count = read_u32();
    for (std::uint32_t i = 0; i < count; ++i) {
      const std::uint32_t path_len = read_u32();
      if (offset + path_len > cache.size()) {
        throw Error("truncated content cache path");
      }
      const std::string rel = cache.substr(offset, path_len);
      offset += path_len;
      const std::uint32_t size = read_u32();
      if (offset + size > cache.size()) {
        throw Error("truncated content cache body");
      }
      if (rel.find("..") != std::string::npos || rel.empty() || rel.front() == '/') {
        throw Error("unsafe cache path");
      }
      write_bytes(fs::path(dest_dir) / rel, cache.substr(offset, size));
      offset += size;
    }
  } else {
    extract_zip_archive(pack_path, dest_dir);
  }
  return status;
}

std::vector<HandshakePack> active_handshake_packs() { return g_handshake; }

void set_active_handshake_packs(std::vector<HandshakePack> packs) { g_handshake = std::move(packs); }

bool active_content_modded() { return g_modded; }

void set_active_content_modded(bool modded) { g_modded = modded; }

std::string pack_handshake_error(const std::vector<HandshakePack>& host,
                                 const std::vector<HandshakePack>& client) {
  std::unordered_map<std::string, HandshakePack> remote;
  for (const HandshakePack& pack : client) {
    remote[pack.id] = pack;
  }
  for (const HandshakePack& pack : host) {
    const auto found = remote.find(pack.id);
    if (found == remote.end()) {
      return "Pack mismatch: client is missing " + pack.id;
    }
    if (found->second.version != pack.version || found->second.manifest_hash != pack.manifest_hash) {
      return "Pack mismatch: " + pack.id + " does not match the host";
    }
  }
  for (const HandshakePack& pack : client) {
    bool known = false;
    for (const HandshakePack& local : host) {
      if (local.id == pack.id) {
        known = true;
        break;
      }
    }
    if (!known) {
      return "Pack mismatch: host does not have " + pack.id;
    }
  }
  return {};
}

void generate_ed25519_keypair(std::string& public_b64, std::string& secret_seed_hex) {
  unsigned char public_key[32];
  unsigned char secret[64];
  crypto_sign_keypair(public_key, secret);
  public_b64 = b64_encode(public_key, 32);
  std::ostringstream hex;
  for (int i = 0; i < 32; ++i) {
    const char* digits = "0123456789abcdef";
    hex << digits[secret[i] >> 4] << digits[secret[i] & 0xf];
  }
  secret_seed_hex = hex.str();
}

}  // namespace hexcore

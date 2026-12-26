// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/hxpak.hpp"
#include "hexcore/zip_io.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

void test_hxpak() {
  const fs::path root = fs::path(HEXCORE_SOURCE_DIR) / "tests" / "fixtures" / "goblin_den";
  const fs::path tmp = fs::temp_directory_path() / "hexcore-hxpak-test";
  fs::remove_all(tmp);
  fs::create_directories(tmp);
  const fs::path pack = tmp / "goblin_den.hxpak";
  hexcore::build_hxpak(root.string(), pack.string());

  const hexcore::HxpakStatus unsigned_status = hexcore::verify_hxpak(pack.string());
  CHECK(unsigned_status.ok);
  CHECK(unsigned_status.modded);
  CHECK(!unsigned_status.signature_ok);

  const fs::path extracted = tmp / "extracted";
  hexcore::extract_hxpak(pack.string(), extracted.string());
  CHECK(fs::exists(extracted / "pack.yaml"));
  CHECK(fs::exists(extracted / "campaigns" / "goblin_den.yaml") ||
        fs::exists(extracted / "pack.yaml"));

  std::string public_b64;
  std::string seed_hex;
  hexcore::generate_ed25519_keypair(public_b64, seed_hex);
  hexcore::sign_hxpak_with_seed(pack.string(), seed_hex);
  const hexcore::HxpakStatus signed_status = hexcore::verify_hxpak(pack.string(), {public_b64});
  CHECK(signed_status.signature_ok);
  CHECK(signed_status.hashes_ok);
  CHECK(!signed_status.modded);

  const hexcore::HxpakStatus unknown = hexcore::verify_hxpak(pack.string());
  CHECK(unknown.modded);

  const fs::path bad_sig_dir = tmp / "bad-sig";
  fs::remove_all(bad_sig_dir);
  hexcore::extract_zip_archive(pack.string(), bad_sig_dir.string());
  {
    std::fstream sig(bad_sig_dir / "manifest.sig", std::ios::in | std::ios::out | std::ios::binary);
    char byte = 0;
    sig.read(&byte, 1);
    sig.seekp(0);
    byte = static_cast<char>(byte ^ 0x11);
    sig.write(&byte, 1);
  }
  const fs::path bad_sig = tmp / "bad-sig.hxpak";
  hexcore::write_zip_archive(bad_sig_dir.string(), bad_sig.string());
  const hexcore::HxpakStatus bad = hexcore::verify_hxpak(bad_sig.string(), {public_b64});
  CHECK(bad.ok);
  CHECK(bad.modded);
  CHECK(!bad.signature_ok);

  const fs::path tamper_dir = tmp / "tamper";
  fs::remove_all(tamper_dir);
  hexcore::extract_zip_archive(pack.string(), tamper_dir.string());
  {
    std::ofstream out(tamper_dir / "pack.yaml", std::ios::app);
    out << "\n# tampered\n";
  }
  const fs::path tampered_pack = tmp / "tampered.hxpak";
  hexcore::write_zip_archive(tamper_dir.string(), tampered_pack.string());
  const hexcore::HxpakStatus tampered = hexcore::verify_hxpak(tampered_pack.string(), {public_b64});
  CHECK(tampered.ok);
  CHECK(tampered.modded);
  CHECK(!tampered.hashes_ok);

  const std::vector<hexcore::HandshakePack> host = {{"goblin_den", "0.1.0", "abc"}};
  std::vector<hexcore::HandshakePack> client = {{"goblin_den", "0.1.0", "abc"}};
  CHECK(hexcore::pack_handshake_error(host, client).empty());
  client[0].manifest_hash = "def";
  const std::string mismatch = hexcore::pack_handshake_error(host, client);
  CHECK(mismatch.find("goblin_den") != std::string::npos);

  fs::remove_all(tmp);
}

// SPDX-License-Identifier: Apache-2.0
#include "hexcore/zip_io.hpp"

#include "hexcore/error.hpp"

#include "miniz.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

bool unsafe_zip_name(const std::string& name) {
  if (name.empty()) {
    return true;
  }
  if (name[0] == '/' || name[0] == '\\') {
    return true;
  }
  if (name.size() >= 2 && name[1] == ':') {
    return true;
  }
  fs::path path(name);
  for (const auto& part : path) {
    if (part == "..") {
      return true;
    }
  }
  return false;
}

void write_file(const fs::path& path, const void* data, std::size_t size) {
  fs::create_directories(path.parent_path());
  std::ofstream out(path, std::ios::binary);
  if (!out) {
    throw Error("failed to write extracted file: " + path.string());
  }
  if (size > 0) {
    out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
  }
}

}  // namespace

void extract_zip_archive(const std::string& zip_path, const std::string& dest_dir) {
  mz_zip_archive zip{};
  if (!mz_zip_reader_init_file(&zip, zip_path.c_str(), 0)) {
    throw Error("failed to open zip pack: " + zip_path);
  }
  try {
    fs::create_directories(dest_dir);
    const mz_uint count = mz_zip_reader_get_num_files(&zip);
    for (mz_uint i = 0; i < count; ++i) {
      mz_zip_archive_file_stat stat{};
      if (!mz_zip_reader_file_stat(&zip, i, &stat)) {
        throw Error("failed to read zip entry in " + zip_path);
      }
      const std::string name = stat.m_filename;
      if (unsafe_zip_name(name)) {
        throw Error("zip pack contains an unsafe path: " + name);
      }
      const fs::path out_path = fs::path(dest_dir) / name;
      if (mz_zip_reader_is_file_a_directory(&zip, i)) {
        fs::create_directories(out_path);
        continue;
      }
      std::size_t size = 0;
      void* data = mz_zip_reader_extract_to_heap(&zip, i, &size, 0);
      if (data == nullptr) {
        throw Error("failed to extract zip entry: " + name);
      }
      try {
        write_file(out_path, data, size);
      } catch (...) {
        mz_free(data);
        throw;
      }
      mz_free(data);
    }
  } catch (...) {
    mz_zip_reader_end(&zip);
    throw;
  }
  mz_zip_reader_end(&zip);
}

void write_zip_archive(const std::string& source_dir, const std::string& zip_path) {
  mz_zip_archive zip{};
  if (!mz_zip_writer_init_file(&zip, zip_path.c_str(), 0)) {
    throw Error("failed to create zip: " + zip_path);
  }
  try {
    const fs::path root = fs::absolute(source_dir);
    for (const auto& entry : fs::recursive_directory_iterator(root)) {
      if (!entry.is_regular_file()) {
        continue;
      }
      const std::string rel = fs::relative(entry.path(), root).generic_string();
      if (!mz_zip_writer_add_file(&zip, rel.c_str(), entry.path().string().c_str(), nullptr, 0,
                                  MZ_BEST_COMPRESSION)) {
        throw Error("failed to add file to zip: " + rel);
      }
    }
    if (!mz_zip_writer_finalize_archive(&zip)) {
      throw Error("failed to finalize zip: " + zip_path);
    }
  } catch (...) {
    mz_zip_writer_end(&zip);
    throw;
  }
  mz_zip_writer_end(&zip);
}

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>

namespace hexcore {

void extract_zip_archive(const std::string& zip_path, const std::string& dest_dir);
void write_zip_archive(const std::string& source_dir, const std::string& zip_path);

}  // namespace hexcore

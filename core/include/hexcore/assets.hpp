// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>

namespace hexcore {

// Temporary id-to-path lookup. Rules data stores ids; asset_ids.yaml and
// model_bases map those ids to the current sample resource paths.
std::string resolve_asset_ref(const std::string& pack_dir, const std::string& ref);
bool looks_like_asset_id(const std::string& ref);

}  // namespace hexcore

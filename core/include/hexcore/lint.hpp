// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/diagnostic.hpp"

#include <expected>
#include <string>

namespace hexcore {

struct LintOptions {
  std::string asset_root;
  std::string schema_root;
  std::string data_root;
  bool check_assets = true;
};

// Load a campaign file or a content/pack directory as a whole and collect every
// problem. Uses the same C++ loaders the game uses.
std::expected<DiagnosticBag, std::string> lint_path(const std::string& path,
                                                    const LintOptions& options = {});

// Validate the pack the game is about to start. Throws hexcore::Error when any
// diagnostic is an error. Warnings are returned in the bag.
DiagnosticBag validate_campaign_pack(const std::string& data_root,
                                     const std::string& campaign_or_encounter_relative,
                                     const LintOptions& options = {});

std::string resolve_lint_root(const std::string& path);

}  // namespace hexcore

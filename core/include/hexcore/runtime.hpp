// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"

#include <cstdint>
#include <memory>
#include <string>

namespace hexcore {

// Process-wide live session used by the Hexcore engine singleton.
// Standalone encounter and creator objects keep their own state.
class LiveRuntime {
 public:
  DiceEngine& dice();
  CreationCatalog& catalog();
  Encounter* encounter();
  CampaignSession* campaign();
  bool catalog_loaded() const { return catalog_loaded_; }

  void reseed(std::uint64_t seed);
  void load_catalog(const std::string& data_root, const std::string& schema_root,
                    const std::string& rules_path);
  void reset_play();

 private:
  DiceEngine dice_{1};
  CreationCatalog catalog_;
  std::unique_ptr<Encounter> encounter_;
  std::unique_ptr<CampaignSession> campaign_;
  bool catalog_loaded_ = false;
};

LiveRuntime& live_runtime();

}  // namespace hexcore

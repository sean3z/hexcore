// SPDX-License-Identifier: Apache-2.0
#include "hexcore/runtime.hpp"

namespace hexcore {

DiceEngine& LiveRuntime::dice() { return dice_; }

CreationCatalog& LiveRuntime::catalog() { return catalog_; }

Encounter* LiveRuntime::encounter() { return encounter_.get(); }

CampaignSession* LiveRuntime::campaign() { return campaign_.get(); }

void LiveRuntime::reseed(std::uint64_t seed) { dice_.reseed(seed); }

void LiveRuntime::load_catalog(const std::string& data_root, const std::string& schema_root,
                               const std::string& rules_path) {
  catalog_ = load_creation_catalog(data_root, schema_root, rules_path);
  catalog_loaded_ = true;
}

void LiveRuntime::reset_play() {
  campaign_.reset();
  encounter_.reset();
  encounter_ = std::make_unique<Encounter>(dice_);
  campaign_ = std::make_unique<CampaignSession>(dice_, *encounter_);
}

LiveRuntime& live_runtime() {
  static LiveRuntime runtime;
  return runtime;
}

}  // namespace hexcore

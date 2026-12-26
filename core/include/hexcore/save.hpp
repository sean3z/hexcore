// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"

#include <string>

namespace hexcore {

// Host-side encounter snapshot used when a co-op session is not running a
// multi-room campaign. Campaign saves use CampaignSave instead.
CampaignSave capture_encounter_save(const Encounter& encounter,
                                    const std::string& current_room);
void apply_encounter_save(Encounter& encounter, const CampaignSave& save);

}  // namespace hexcore

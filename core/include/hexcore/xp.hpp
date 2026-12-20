// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"

#include <string>
#include <vector>

namespace hexcore {

// SRD 5.1 challenge rating to experience points.
int xp_for_challenge(const std::string& challenge);
int creature_xp_value(int listed_xp, const std::string& challenge);
int split_xp(int total_xp, int party_size);
int defeated_enemy_xp(const std::vector<Actor>& actors);
int party_xp_share(const std::vector<Actor>& actors);

}  // namespace hexcore

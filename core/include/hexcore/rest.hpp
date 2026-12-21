// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/content.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

struct RestHitDiceChoice {
  std::string actor_id;
  int remaining = 0;
  bool submitted = false;
  int chosen = 0;
};

struct RestState {
  bool active = false;
  std::string phase;  // ready, hit_dice
  std::string kind;   // short, long
  std::string proposer_id;
  std::string proposer_player;
  std::unordered_map<std::string, bool> ready;
  std::unordered_map<std::string, int> hit_dice;
  std::string last_event;  // proposed, started, completed, cancelled
  int event_seq = 0;
};

bool rest_allows(const std::string& permission, const std::string& kind);
std::string normalize_rest_permission(const std::string& value);

}  // namespace hexcore

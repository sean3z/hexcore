// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>

namespace hexcore {

// Optional rules from the 2014 core books. Homebrew is out of scope.
struct RulesConfig {
  int schema_version = 0;
  int max_party_size = 6;
  bool feats = false;
  bool multiclassing = false;
  bool flanking = false;
  bool variant_encumbrance = false;
  bool lingering_injuries = false;
  bool massive_damage = false;
  bool inspiration = true;
  bool trap_crit_fail_springs = false;
  int high_ground_bonus = 2;
  int combat_join_radius_feet = 30;
  int notice_radius_feet = 35;
  int max_players = 6;
  bool shared_party_vision = false;
  int reaction_timeout_ms = 15000;
  std::string disconnect_policy = "ai";  // "ai" or "pause"
};

RulesConfig load_rules_file(const std::string& path, const std::string& schema_path);
RulesConfig load_rules_yaml(const std::string& yaml, const std::string& schema_yaml);

}  // namespace hexcore

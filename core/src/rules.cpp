// SPDX-License-Identifier: Apache-2.0
#include "hexcore/rules.hpp"

#include "hexcore/ability.hpp"
#include "hexcore/error.hpp"
#include "yaml_io.hpp"

namespace hexcore {

RulesConfig load_rules_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());

  const auto root = document.tree.rootref();
  RulesConfig rules;
  rules.schema_version = yaml_io::require_int(root, "schema_version");
  rules.max_party_size = yaml_io::optional_int(root, "max_party_size", kMaxPartySize);
  if (rules.max_party_size < 1 || rules.max_party_size > kMaxPartySize) {
    throw Error("max_party_size must be between 1 and 6");
  }

  if (yaml_io::has_child(root, "optional")) {
    const auto optional = root["optional"];
    if (!optional.is_map()) {
      throw Error("optional must be a map");
    }
    rules.feats = yaml_io::optional_bool(optional, "feats", false);
    rules.multiclassing = yaml_io::optional_bool(optional, "multiclassing", false);
    rules.flanking = yaml_io::optional_bool(optional, "flanking", false);
    rules.variant_encumbrance =
        yaml_io::optional_bool(optional, "variant_encumbrance", false);
    rules.lingering_injuries =
        yaml_io::optional_bool(optional, "lingering_injuries", false);
    rules.massive_damage = yaml_io::optional_bool(optional, "massive_damage", false);
    rules.inspiration = yaml_io::optional_bool(optional, "inspiration", true);
    rules.trap_crit_fail_springs =
        yaml_io::optional_bool(optional, "trap_crit_fail_springs", false);
    rules.high_ground_bonus =
        yaml_io::optional_int(optional, "high_ground_bonus", 2);
    if (rules.high_ground_bonus < 0 || rules.high_ground_bonus > 10) {
      throw Error("high_ground_bonus must be between 0 and 10");
    }
  }
  rules.combat_join_radius_feet =
      yaml_io::optional_int(root, "combat_join_radius_feet", 30);
  if (rules.combat_join_radius_feet < 0) {
    throw Error("combat_join_radius_feet must be non-negative");
  }
  rules.notice_radius_feet =
      yaml_io::optional_int(root, "notice_radius_feet", 35);
  if (rules.notice_radius_feet < 0) {
    throw Error("notice_radius_feet must be non-negative");
  }
  rules.max_players = yaml_io::optional_int(root, "max_players", kMaxPartySize);
  if (rules.max_players < 1 || rules.max_players > kMaxPartySize) {
    throw Error("max_players must be between 1 and 6");
  }
  rules.shared_party_vision =
      yaml_io::optional_bool(root, "shared_party_vision", false);
  rules.reaction_timeout_ms =
      yaml_io::optional_int(root, "reaction_timeout_ms", 15000);
  if (rules.reaction_timeout_ms < 0) {
    throw Error("reaction_timeout_ms must be non-negative");
  }
  rules.disconnect_policy =
      yaml_io::optional_string(root, "disconnect_policy", "ai");
  if (rules.disconnect_policy != "ai" && rules.disconnect_policy != "pause") {
    throw Error("disconnect_policy must be \"ai\" or \"pause\"");
  }
  return rules;
}

RulesConfig load_rules_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_rules_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

}  // namespace hexcore

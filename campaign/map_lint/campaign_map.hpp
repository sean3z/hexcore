// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/diagnostic.hpp"

#include <string>
#include <vector>

namespace hexcore {

struct CampaignMapProp {
  std::string id;
  std::string model;
  std::string role;
  float x = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
};

struct CampaignMapArea {
  std::string id;
  std::string name;
  std::string kind;
  float x = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
  std::vector<CampaignMapProp> props;
};

struct CampaignMapLayout {
  std::string id;
  std::string name;
  std::string character_model;
  std::vector<std::string> area_files;
  std::vector<CampaignMapArea> areas;
};

CampaignMapLayout load_campaign_map_dir(const std::string& dir, const std::string& schema_root);
DiagnosticBag lint_campaign_map_dir(const std::string& dir, const std::string& schema_root);

}  // namespace hexcore

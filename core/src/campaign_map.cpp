// SPDX-License-Identifier: Apache-2.0
#include "hexcore/campaign_map.hpp"

#include "hexcore/error.hpp"
#include "yaml_io.hpp"

#include <cmath>
#include <filesystem>
#include <unordered_set>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

const std::unordered_set<std::string> kRoles = {
    "house_1", "house_2", "inn",     "chapel", "mill",  "market", "well",
    "tower",   "wall",    "gate",    "fence",  "prop",  "bridge", "party",
};

const std::unordered_set<std::string> kKinds = {"village", "mill", "watch", "keep"};

void require_finite(ryml::ConstNodeRef node, const char* key, float value) {
  if (!std::isfinite(value)) {
    yaml_io::fail(node, key, std::string(key) + " must be a finite number");
  }
}

CampaignMapProp load_prop(ryml::ConstNodeRef node, const std::string& path) {
  if (!node.is_map()) {
    yaml_io::fail(node, path, "prop must be a map");
  }
  CampaignMapProp prop;
  prop.id = yaml_io::require_string(node, "id");
  prop.model = yaml_io::require_string(node, "model");
  prop.role = yaml_io::require_string(node, "role");
  prop.x = yaml_io::optional_float(node, "x", 0.0f);
  prop.z = yaml_io::optional_float(node, "z", 0.0f);
  prop.yaw = yaml_io::optional_float(node, "yaw", 0.0f);
  require_finite(node, "x", prop.x);
  require_finite(node, "z", prop.z);
  require_finite(node, "yaw", prop.yaw);
  if (!kRoles.contains(prop.role)) {
    yaml_io::fail(node, path + ".role", "unknown campaign map role: " + prop.role);
  }
  if (prop.model.empty()) {
    yaml_io::fail(node, path + ".model", "model must not be empty");
  }
  return prop;
}

CampaignMapArea load_area_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  auto document = yaml_io::parse_yaml(yaml_io::read_file(path));
  auto schema = yaml_io::parse_yaml(yaml_io::read_file(schema_path));
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  const auto root = document.tree.rootref();
  CampaignMapArea area;
  area.id = yaml_io::require_string(root, "id");
  area.name = yaml_io::require_string(root, "name");
  area.kind = yaml_io::require_string(root, "kind");
  area.x = yaml_io::optional_float(root, "x", 0.0f);
  area.z = yaml_io::optional_float(root, "z", 0.0f);
  area.yaw = yaml_io::optional_float(root, "yaw", 0.0f);
  require_finite(root, "x", area.x);
  require_finite(root, "z", area.z);
  if (!kKinds.contains(area.kind)) {
    yaml_io::fail(root, "kind", "kind must be village, mill, watch, or keep");
  }
  const auto props = yaml_io::require_child(root, "props");
  if (!props.is_seq() || props.num_children() == 0) {
    yaml_io::fail(props, "props", "props must be a non-empty sequence");
  }
  std::unordered_set<std::string> ids;
  int index = 0;
  for (ryml::ConstNodeRef child : props.children()) {
    CampaignMapProp prop = load_prop(child, "props[" + std::to_string(index) + "]");
    if (!ids.insert(prop.id).second) {
      yaml_io::fail(child, "props.id", "duplicate prop id: " + prop.id);
    }
    area.props.push_back(std::move(prop));
    ++index;
  }
  return area;
}

}  // namespace

CampaignMapLayout load_campaign_map_dir(const std::string& dir, const std::string& schema_root) {
  const fs::path root(dir);
  const fs::path map_path = root / "map.yaml";
  if (!fs::exists(map_path)) {
    throw Error(map_path.string(), 1, 1, {}, "campaign map.yaml is missing");
  }
  yaml_io::SourceScope scope(map_path.string(), {});
  auto document = yaml_io::parse_yaml(yaml_io::read_file(map_path.string()));
  auto schema = yaml_io::parse_yaml(yaml_io::read_file(schema_root + "/campaign_map.schema.yaml"));
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  const auto node = document.tree.rootref();
  CampaignMapLayout layout;
  layout.id = yaml_io::require_string(node, "id");
  layout.name = yaml_io::require_string(node, "name");
  layout.character_model = yaml_io::require_string(node, "character_model");
  const auto areas = yaml_io::require_child(node, "areas");
  if (!areas.is_seq() || areas.num_children() == 0) {
    yaml_io::fail(areas, "areas", "areas must be a non-empty sequence");
  }
  std::unordered_set<std::string> area_ids;
  for (ryml::ConstNodeRef child : areas.children()) {
    if (!child.has_val()) {
      yaml_io::fail(child, "areas", "area entries must be file names");
    }
    const std::string file = yaml_io::as_string(child.val());
    layout.area_files.push_back(file);
    CampaignMapArea area =
        load_area_file((root / file).string(), schema_root + "/campaign_map_area.schema.yaml");
    if (!area_ids.insert(area.id).second) {
      yaml_io::fail(child, "areas", "duplicate area id: " + area.id);
    }
    layout.areas.push_back(std::move(area));
  }
  const auto roads = yaml_io::require_child(node, "roads");
  if (!roads.is_seq() || roads.num_children() == 0) {
    yaml_io::fail(roads, "roads", "roads must be a non-empty sequence");
  }
  return layout;
}

DiagnosticBag lint_campaign_map_dir(const std::string& dir, const std::string& schema_root) {
  DiagnosticBag bag;
  try {
    load_campaign_map_dir(dir, schema_root);
  } catch (const Error& ex) {
    bag.error(ex.file().empty() ? dir : ex.file(), ex.line(), ex.col(), ex.what(), ex.key_path());
  } catch (const std::exception& ex) {
    bag.error(dir, 1, 1, ex.what());
  }
  return bag;
}

}  // namespace hexcore

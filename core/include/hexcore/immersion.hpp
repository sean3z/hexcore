// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <ryml.hpp>

#include <string>

namespace hexcore {

struct ImmersionCamera {
  bool enabled = true;
  bool pan = true;
  float duration = 1.4f;
  bool skippable = true;
  bool enabled_set = false;
  bool pan_set = false;
  bool duration_set = false;
  bool skippable_set = false;
};

struct ImmersionLighting {
  std::string ambient_color;
  float ambient_energy = 0.18f;
  bool ambient_energy_set = false;
  bool fog_enabled = true;
  bool fog_enabled_set = false;
  std::string fog_color;
  float fog_density = 0.028f;
  bool fog_density_set = false;
  bool volumetric = false;
  bool volumetric_set = false;
  float volumetric_density = 0.0f;
  bool volumetric_density_set = false;
};

struct ImmersionDef {
  std::string ambient;
  std::string music;
  std::string read_aloud;
  ImmersionCamera camera;
  ImmersionLighting lighting;
};

ImmersionDef default_immersion();
ImmersionDef parse_immersion(ryml::ConstNodeRef node);
ImmersionDef merge_immersion(const ImmersionDef& base, const ImmersionDef& overlay);
void validate_immersion(ryml::ConstNodeRef node, const ImmersionDef& immersion);

}  // namespace hexcore

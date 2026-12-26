// SPDX-License-Identifier: Apache-2.0
#include "hexcore/immersion.hpp"

#include "hexcore/error.hpp"
#include "hexcore/models.hpp"
#include "yaml_io.hpp"

#include <cmath>

namespace hexcore {
namespace {

void require_audio_path(ryml::ConstNodeRef node, const char* key, const std::string& path) {
  if (path.empty()) {
    return;
  }
  const auto ends_with = [&](const char* ext) {
    const std::string suffix(ext);
    return path.size() >= suffix.size() &&
           path.compare(path.size() - suffix.size(), suffix.size(), suffix) == 0;
  };
  if (!ends_with(".ogg") && !ends_with(".wav") &&
      (path.find('/') != std::string::npos || path.find('.') != std::string::npos)) {
    yaml_io::fail(node, key, std::string(key) + " must be an .ogg or .wav path or an asset id");
  }
}

void require_color(ryml::ConstNodeRef node, const char* key, const std::string& color) {
  if (!valid_model_tint(color)) {
    yaml_io::fail(node, key, std::string(key) + " must be #RGB, #RRGGBB, or #RRGGBBAA");
  }
}

void require_unit_range(ryml::ConstNodeRef node, const char* key, float value, float min,
                        float max) {
  if (!std::isfinite(value) || value < min || value > max) {
    yaml_io::fail(node, key, std::string(key) + " is out of range");
  }
}

}  // namespace

ImmersionDef default_immersion() { return ImmersionDef{}; }

ImmersionDef parse_immersion(ryml::ConstNodeRef node) {
  ImmersionDef immersion = default_immersion();
  if (!node.readable() || !node.is_map()) {
    throw Error("immersion must be a map");
  }
  immersion.ambient = yaml_io::optional_string(node, "ambient");
  immersion.music = yaml_io::optional_string(node, "music");
  immersion.read_aloud = yaml_io::optional_string(node, "read_aloud");
  require_audio_path(node, "ambient", immersion.ambient);
  require_audio_path(node, "music", immersion.music);

  if (yaml_io::has_child(node, "camera")) {
    const auto camera = node["camera"];
    if (!camera.is_map()) {
      yaml_io::fail(camera, "camera", "camera must be a map");
    }
    if (yaml_io::has_child(camera, "enabled")) {
      immersion.camera.enabled = yaml_io::optional_bool(camera, "enabled", true);
      immersion.camera.enabled_set = true;
    }
    if (yaml_io::has_child(camera, "pan")) {
      immersion.camera.pan = yaml_io::optional_bool(camera, "pan", true);
      immersion.camera.pan_set = true;
    }
    if (yaml_io::has_child(camera, "duration")) {
      immersion.camera.duration = yaml_io::optional_float(camera, "duration", 1.4f);
      immersion.camera.duration_set = true;
    }
    if (yaml_io::has_child(camera, "skippable")) {
      immersion.camera.skippable = yaml_io::optional_bool(camera, "skippable", true);
      immersion.camera.skippable_set = true;
    }
  }

  if (yaml_io::has_child(node, "lighting")) {
    const auto lighting = node["lighting"];
    if (!lighting.is_map()) {
      yaml_io::fail(lighting, "lighting", "lighting must be a map");
    }
    immersion.lighting.ambient_color = yaml_io::optional_string(lighting, "ambient_color");
    if (yaml_io::has_child(lighting, "ambient_energy")) {
      immersion.lighting.ambient_energy = yaml_io::optional_float(lighting, "ambient_energy", 0.18f);
      immersion.lighting.ambient_energy_set = true;
    }
    if (yaml_io::has_child(lighting, "fog_enabled")) {
      immersion.lighting.fog_enabled = yaml_io::optional_bool(lighting, "fog_enabled", true);
      immersion.lighting.fog_enabled_set = true;
    }
    immersion.lighting.fog_color = yaml_io::optional_string(lighting, "fog_color");
    if (yaml_io::has_child(lighting, "fog_density")) {
      immersion.lighting.fog_density = yaml_io::optional_float(lighting, "fog_density", 0.028f);
      immersion.lighting.fog_density_set = true;
    }
    if (yaml_io::has_child(lighting, "volumetric")) {
      immersion.lighting.volumetric = yaml_io::optional_bool(lighting, "volumetric", false);
      immersion.lighting.volumetric_set = true;
    }
    if (yaml_io::has_child(lighting, "volumetric_density")) {
      immersion.lighting.volumetric_density =
          yaml_io::optional_float(lighting, "volumetric_density", 0.0f);
      immersion.lighting.volumetric_density_set = true;
    }
  }

  validate_immersion(node, immersion);
  return immersion;
}

void validate_immersion(ryml::ConstNodeRef node, const ImmersionDef& immersion) {
  require_audio_path(node, "ambient", immersion.ambient);
  require_audio_path(node, "music", immersion.music);
  if (immersion.camera.duration_set) {
    require_unit_range(node, "camera.duration", immersion.camera.duration, 0.0f, 12.0f);
  }
  if (!immersion.lighting.ambient_color.empty()) {
    require_color(node, "lighting.ambient_color", immersion.lighting.ambient_color);
  }
  if (immersion.lighting.ambient_energy_set) {
    require_unit_range(node, "lighting.ambient_energy", immersion.lighting.ambient_energy, 0.0f,
                       4.0f);
  }
  if (!immersion.lighting.fog_color.empty()) {
    require_color(node, "lighting.fog_color", immersion.lighting.fog_color);
  }
  if (immersion.lighting.fog_density_set) {
    require_unit_range(node, "lighting.fog_density", immersion.lighting.fog_density, 0.0f, 0.2f);
  }
  if (immersion.lighting.volumetric_density_set) {
    require_unit_range(node, "lighting.volumetric_density", immersion.lighting.volumetric_density,
                       0.0f, 0.2f);
  }
}

ImmersionDef merge_immersion(const ImmersionDef& base, const ImmersionDef& overlay) {
  ImmersionDef merged = base;
  if (!overlay.ambient.empty()) {
    merged.ambient = overlay.ambient;
  }
  if (!overlay.music.empty()) {
    merged.music = overlay.music;
  }
  if (!overlay.read_aloud.empty()) {
    merged.read_aloud = overlay.read_aloud;
  }
  if (overlay.camera.enabled_set) {
    merged.camera.enabled = overlay.camera.enabled;
    merged.camera.enabled_set = true;
  }
  if (overlay.camera.pan_set) {
    merged.camera.pan = overlay.camera.pan;
    merged.camera.pan_set = true;
  }
  if (overlay.camera.duration_set) {
    merged.camera.duration = overlay.camera.duration;
    merged.camera.duration_set = true;
  }
  if (overlay.camera.skippable_set) {
    merged.camera.skippable = overlay.camera.skippable;
    merged.camera.skippable_set = true;
  }
  if (!overlay.lighting.ambient_color.empty()) {
    merged.lighting.ambient_color = overlay.lighting.ambient_color;
  }
  if (overlay.lighting.ambient_energy_set) {
    merged.lighting.ambient_energy = overlay.lighting.ambient_energy;
    merged.lighting.ambient_energy_set = true;
  }
  if (overlay.lighting.fog_enabled_set) {
    merged.lighting.fog_enabled = overlay.lighting.fog_enabled;
    merged.lighting.fog_enabled_set = true;
  }
  if (!overlay.lighting.fog_color.empty()) {
    merged.lighting.fog_color = overlay.lighting.fog_color;
  }
  if (overlay.lighting.fog_density_set) {
    merged.lighting.fog_density = overlay.lighting.fog_density;
    merged.lighting.fog_density_set = true;
  }
  if (overlay.lighting.volumetric_set) {
    merged.lighting.volumetric = overlay.lighting.volumetric;
    merged.lighting.volumetric_set = true;
  }
  if (overlay.lighting.volumetric_density_set) {
    merged.lighting.volumetric_density = overlay.lighting.volumetric_density;
    merged.lighting.volumetric_density_set = true;
  }
  return merged;
}

}  // namespace hexcore

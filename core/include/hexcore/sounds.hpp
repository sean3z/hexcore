// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hexcore {

struct SoundCue {
  std::string event;
  std::string weapon;
  std::string damage_type;
  std::string school;
  std::vector<std::string> files;
  float pitch_jitter = 0.06f;
  float volume_jitter = 0.08f;
  float volume = 1.0f;
  bool spatial = true;
};

struct SoundMap {
  int schema_version = 1;
  std::string id;
  std::vector<SoundCue> cues;
};

struct SoundQuery {
  std::string event;
  std::string weapon;
  std::string damage_type;
  std::string school;
};

struct GameplayEvent {
  std::uint64_t sequence = 0;
  std::string key;
  std::string source_id;
  std::string target_id;
  std::string weapon;
  std::string damage_type;
  std::string spell_school;
  float x_feet = 0.0f;
  float y_feet = 0.0f;
};

SoundMap load_sound_map_file(const std::string& path, const std::string& schema_path);
SoundMap load_sound_map_yaml(const std::string& yaml, const std::string& schema_yaml);
SoundMap merge_sound_maps(const SoundMap& base, const SoundMap& overlay);
void write_sound_map_file(const std::string& path, const SoundMap& map);

// Most specific matching cue wins: event plus weapon, damage type, and school.
// Overlay cues replace a base cue with the same event and filters.
const SoundCue* resolve_sound_cue(const SoundMap& map, const SoundQuery& query);

SoundQuery query_from_event(const GameplayEvent& event);

}  // namespace hexcore

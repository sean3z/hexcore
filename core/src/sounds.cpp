// SPDX-License-Identifier: Apache-2.0
#include "hexcore/sounds.hpp"

#include "hexcore/assets.hpp"
#include "hexcore/error.hpp"
#include "yaml_io.hpp"

#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

bool same_filter(const std::string& left, const std::string& right) {
  return lower_copy(left) == lower_copy(right);
}

bool cue_key_equal(const SoundCue& left, const SoundCue& right) {
  return same_filter(left.event, right.event) && same_filter(left.weapon, right.weapon) &&
         same_filter(left.damage_type, right.damage_type) && same_filter(left.school, right.school);
}

void require_audio_file(ryml::ConstNodeRef node, const std::string& path) {
  const auto ends_with = [&](const char* ext) {
    const std::string suffix(ext);
    return path.size() >= suffix.size() &&
           path.compare(path.size() - suffix.size(), suffix.size(), suffix) == 0;
  };
  if (!ends_with(".ogg") && !ends_with(".wav") &&
      (path.find('/') != std::string::npos || path.find('.') != std::string::npos)) {
    yaml_io::fail(node, "files", "sound file must be an .ogg or .wav path or an asset id");
  }
}

std::vector<std::string> read_files(ryml::ConstNodeRef cue_node) {
  const auto files = yaml_io::require_child(cue_node, "files");
  if (!files.is_seq() || files.num_children() == 0) {
    yaml_io::fail(files, "files", "files must be a non-empty sequence");
  }
  std::vector<std::string> out;
  for (ryml::ConstNodeRef child : files.children()) {
    if (!child.has_val()) {
      yaml_io::fail(child, "files", "sound file must be a string");
    }
    const std::string path = yaml_io::as_string(child.val());
    require_audio_file(child, path);
    out.push_back(path);
  }
  return out;
}

SoundCue parse_cue(ryml::ConstNodeRef node) {
  if (!node.is_map()) {
    yaml_io::fail(node, "cues", "sound cue must be a map");
  }
  SoundCue cue;
  cue.event = yaml_io::require_string(node, "event");
  cue.weapon = yaml_io::optional_string(node, "weapon");
  cue.damage_type = yaml_io::optional_string(node, "damage_type");
  cue.school = yaml_io::optional_string(node, "school");
  cue.files = read_files(node);
  cue.pitch_jitter = yaml_io::optional_float(node, "pitch_jitter", cue.pitch_jitter);
  cue.volume_jitter = yaml_io::optional_float(node, "volume_jitter", cue.volume_jitter);
  cue.volume = yaml_io::optional_float(node, "volume", cue.volume);
  cue.spatial = yaml_io::optional_bool(node, "spatial", cue.spatial);
  if (!std::isfinite(cue.pitch_jitter) || cue.pitch_jitter < 0.0f || cue.pitch_jitter > 0.5f) {
    yaml_io::fail(node, "pitch_jitter", "pitch_jitter must be between 0 and 0.5");
  }
  if (!std::isfinite(cue.volume_jitter) || cue.volume_jitter < 0.0f || cue.volume_jitter > 0.5f) {
    yaml_io::fail(node, "volume_jitter", "volume_jitter must be between 0 and 0.5");
  }
  if (!std::isfinite(cue.volume) || cue.volume < 0.0f || cue.volume > 2.0f) {
    yaml_io::fail(node, "volume", "volume must be between 0 and 2");
  }
  return cue;
}

int cue_score(const SoundCue& cue, const SoundQuery& query) {
  if (!same_filter(cue.event, query.event)) {
    return -1;
  }
  int score = 1;
  if (!cue.weapon.empty()) {
    if (!same_filter(cue.weapon, query.weapon)) {
      return -1;
    }
    score += 4;
  }
  if (!cue.damage_type.empty()) {
    if (!same_filter(cue.damage_type, query.damage_type)) {
      return -1;
    }
    score += 2;
  }
  if (!cue.school.empty()) {
    if (!same_filter(cue.school, query.school)) {
      return -1;
    }
    score += 2;
  }
  return score;
}

std::string yaml_escape(const std::string& text) {
  if (text.find_first_of(":{}[],&*?|>!%@`#\"'") == std::string::npos &&
      text.find(' ') == std::string::npos) {
    return text;
  }
  std::string out = "\"";
  for (char ch : text) {
    if (ch == '"' || ch == '\\') {
      out.push_back('\\');
    }
    out.push_back(ch);
  }
  out.push_back('"');
  return out;
}

}  // namespace

SoundMap load_sound_map_yaml(const std::string& yaml, const std::string& schema_yaml) {
  yaml_io::install_yaml_callbacks();
  const yaml_io::ParsedYaml parsed = yaml_io::parse_yaml(yaml, "sounds.yaml");
  const yaml_io::ParsedYaml schema = yaml_io::parse_yaml(schema_yaml, "sounds.schema.yaml");
  yaml_io::validate_against_schema(parsed.tree.rootref(), schema.tree.rootref());
  const auto root = parsed.tree.rootref();
  SoundMap map;
  map.schema_version = yaml_io::require_int(root, "schema_version");
  map.id = yaml_io::require_string(root, "id");
  const auto cues = yaml_io::require_child(root, "cues");
  if (!cues.is_seq()) {
    yaml_io::fail(cues, "cues", "cues must be a sequence");
  }
  for (ryml::ConstNodeRef child : cues.children()) {
    map.cues.push_back(parse_cue(child));
  }
  return map;
}

SoundMap load_sound_map_file(const std::string& path, const std::string& schema_path) {
  SoundMap map = load_sound_map_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
  const std::string pack_dir = std::filesystem::path(path).parent_path().string();
  for (SoundCue& cue : map.cues) {
    for (std::string& file : cue.files) {
      file = resolve_asset_ref(pack_dir, file);
    }
  }
  return map;
}

SoundMap merge_sound_maps(const SoundMap& base, const SoundMap& overlay) {
  SoundMap merged = base;
  if (!overlay.id.empty()) {
    merged.id = overlay.id;
  }
  for (const SoundCue& cue : overlay.cues) {
    bool replaced = false;
    for (SoundCue& existing : merged.cues) {
      if (cue_key_equal(existing, cue)) {
        existing = cue;
        replaced = true;
        break;
      }
    }
    if (!replaced) {
      merged.cues.push_back(cue);
    }
  }
  return merged;
}

void write_sound_map_file(const std::string& path, const SoundMap& map) {
  std::ofstream out(path);
  if (!out) {
    throw Error(path, 1, 1, {}, "failed to write sound map: " + path);
  }
  out << "schema_version: " << map.schema_version << "\n";
  out << "id: " << yaml_escape(map.id) << "\n";
  out << "cues:\n";
  for (const SoundCue& cue : map.cues) {
    out << "  - event: " << yaml_escape(cue.event) << "\n";
    if (!cue.weapon.empty()) {
      out << "    weapon: " << yaml_escape(cue.weapon) << "\n";
    }
    if (!cue.damage_type.empty()) {
      out << "    damage_type: " << yaml_escape(cue.damage_type) << "\n";
    }
    if (!cue.school.empty()) {
      out << "    school: " << yaml_escape(cue.school) << "\n";
    }
    out << "    files:\n";
    for (const std::string& file : cue.files) {
      out << "      - " << yaml_escape(file) << "\n";
    }
    out << "    pitch_jitter: " << cue.pitch_jitter << "\n";
    out << "    volume_jitter: " << cue.volume_jitter << "\n";
    out << "    volume: " << cue.volume << "\n";
    out << "    spatial: " << (cue.spatial ? "true" : "false") << "\n";
  }
}

const SoundCue* resolve_sound_cue(const SoundMap& map, const SoundQuery& query) {
  const SoundCue* best = nullptr;
  int best_score = -1;
  for (const SoundCue& cue : map.cues) {
    const int score = cue_score(cue, query);
    if (score > best_score) {
      best_score = score;
      best = &cue;
    }
  }
  return best;
}

SoundQuery query_from_event(const GameplayEvent& event) {
  SoundQuery query;
  query.event = event.key;
  query.weapon = event.weapon;
  query.damage_type = event.damage_type;
  query.school = event.spell_school;
  return query;
}

}  // namespace hexcore

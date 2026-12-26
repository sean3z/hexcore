// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/sounds.hpp"

#include <fstream>
#include <iterator>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string read_all(const std::string& path) {
  std::ifstream in(path);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

}  // namespace

void test_sounds() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const std::string schema = read_all(root + "/schemas/v1/sounds.schema.yaml");
  const SoundMap shipped =
      load_sound_map_file(root + "/data/srd51/sounds.yaml", root + "/schemas/v1/sounds.schema.yaml");
  CHECK(!shipped.cues.empty());

  SoundQuery attack;
  attack.event = "attack";
  const SoundCue* generic = resolve_sound_cue(shipped, attack);
  CHECK(generic != nullptr);
  if (generic != nullptr) {
    CHECK_EQ(generic->weapon, "");
    CHECK(!generic->files.empty());
  }

  SoundQuery sword;
  sword.event = "attack";
  sword.weapon = "Longsword";
  const SoundCue* sword_cue = resolve_sound_cue(shipped, sword);
  CHECK(sword_cue != nullptr);
  if (sword_cue != nullptr) {
    CHECK_EQ(sword_cue->weapon, "Longsword");
  }

  SoundQuery slash;
  slash.event = "hit";
  slash.damage_type = "slashing";
  const SoundCue* slash_cue = resolve_sound_cue(shipped, slash);
  CHECK(slash_cue != nullptr);
  if (slash_cue != nullptr) {
    CHECK_EQ(slash_cue->damage_type, "slashing");
  }

  SoundQuery evo;
  evo.event = "spell_cast";
  evo.school = "evocation";
  const SoundCue* evo_cue = resolve_sound_cue(shipped, evo);
  CHECK(evo_cue != nullptr);
  if (evo_cue != nullptr) {
    CHECK_EQ(evo_cue->school, "evocation");
  }

  SoundQuery door_query;
  door_query.event = "door_open";
  CHECK(resolve_sound_cue(shipped, door_query) != nullptr);
  SoundQuery ui_query;
  ui_query.event = "ui";
  const SoundCue* ui = resolve_sound_cue(shipped, ui_query);
  CHECK(ui != nullptr);
  if (ui != nullptr) {
    CHECK(!ui->spatial);
  }

  const std::string overlay_yaml =
      "schema_version: 1\n"
      "id: pack.sounds\n"
      "cues:\n"
      "  - event: attack\n"
      "    weapon: Longsword\n"
      "    files:\n"
      "      - res://assets/audio/sfx/attack_chop.ogg\n"
      "  - event: custom_horn\n"
      "    files:\n"
      "      - res://assets/audio/sfx/ui_open.ogg\n"
      "    spatial: false\n";
  const SoundMap overlay = load_sound_map_yaml(overlay_yaml, schema);
  const SoundMap merged = merge_sound_maps(shipped, overlay);
  const SoundCue* overridden = resolve_sound_cue(merged, sword);
  CHECK(overridden != nullptr);
  if (overridden != nullptr) {
    CHECK_EQ(overridden->files.front(), "res://assets/audio/sfx/attack_chop.ogg");
  }
  const SoundCue* still_generic = resolve_sound_cue(merged, attack);
  CHECK(still_generic != nullptr);
  if (still_generic != nullptr && generic != nullptr) {
    CHECK_EQ(still_generic->files.front(), generic->files.front());
  }
  SoundQuery horn_query;
  horn_query.event = "custom_horn";
  CHECK(resolve_sound_cue(merged, horn_query) != nullptr);

  CHECK_THROWS(load_sound_map_yaml(
      "schema_version: 1\nid: bad\ncues:\n  - event: attack\n    files:\n      - "
      "res://assets/audio/sfx/missing.mp3\n",
      schema));
}

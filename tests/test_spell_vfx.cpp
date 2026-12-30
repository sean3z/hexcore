// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/grid.hpp"
#include "hexcore/spell_vfx.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string data_root() { return std::string(HEXCORE_SOURCE_DIR) + "/data"; }
std::string schema_root() { return std::string(HEXCORE_SOURCE_DIR) + "/schemas/v1"; }

std::string read_all(const std::string& path) {
  std::ifstream in(path);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

hexcore::Intent make_intent(hexcore::IntentType type, const std::string& actor) {
  hexcore::Intent intent;
  intent.type = type;
  intent.actor_id = actor;
  return intent;
}

void force_turn(hexcore::Encounter& encounter, const std::string& actor_id) {
  int guard = 0;
  while (encounter.current_actor() != nullptr && encounter.current_actor()->id != actor_id &&
         guard < 32) {
    hexcore::Intent end = make_intent(hexcore::IntentType::EndTurn, encounter.current_actor()->id);
    encounter.submit(end);
    ++guard;
  }
}

bool has_cell(const std::vector<hexcore::GridPos>& cells, int x, int y) {
  for (const hexcore::GridPos& cell : cells) {
    if (cell.x == x && cell.y == y) {
      return true;
    }
  }
  return false;
}

}  // namespace

void test_spell_vfx() {
  using namespace hexcore;

  GridMap map;
  map.width = 16;
  map.height = 12;
  map.blocked.assign(16 * 12, 0);
  map.difficult.assign(16 * 12, 0);

  const auto cone = spell_area_cells(map, "cone", GridPos{2, 6}, GridPos{5, 6}, 15);
  CHECK(!cone.empty());
  CHECK(has_cell(cone, 3, 6));
  CHECK(!has_cell(cone, 2, 6));

  const auto sphere = spell_area_cells(map, "sphere", GridPos{8, 6}, GridPos{8, 6}, 20);
  CHECK(has_cell(sphere, 8, 6));
  CHECK(has_cell(sphere, 12, 6));
  CHECK(!has_cell(sphere, 13, 6));

  const auto line = spell_area_cells(map, "line", GridPos{2, 5}, GridPos{8, 5}, 100);
  CHECK(has_cell(line, 3, 5));
  CHECK(!has_cell(line, 2, 5));
  const auto shallow = spell_area_cells(map, "line", GridPos{2, 2}, GridPos{10, 4}, 100);
  CHECK(has_cell(shallow, 10, 4));

  const auto cube = spell_area_cells(map, "cube", GridPos{4, 4}, GridPos{4, 4}, 20);
  CHECK(cube.size() >= 9);

  const Spell fire_bolt = load_spell_file(data_root() + "/srd51/spells/fire_bolt.yaml",
                                          schema_root() + "/spell.schema.yaml");
  const ResolvedSpellVfx bolt_vfx = resolve_spell_vfx(fire_bolt);
  CHECK_EQ(bolt_vfx.delivery, "projectile");
  CHECK_EQ(bolt_vfx.impact, "fire");
  CHECK(bolt_vfx.camera_shake > 0.0f);

  const Spell bless = load_spell_file(data_root() + "/srd51/spells/bless.yaml",
                                      schema_root() + "/spell.schema.yaml");
  const ResolvedSpellVfx bless_vfx = resolve_spell_vfx(bless);
  CHECK(!bless_vfx.delivery.empty());
  CHECK(!bless_vfx.cast_color.empty());

  const Spell fog = load_spell_file(data_root() + "/srd51/spells/fog_cloud.yaml",
                                    schema_root() + "/spell.schema.yaml");
  CHECK_EQ(resolve_spell_vfx(fog).linger, "fog");

  const Spell web = load_spell_file(data_root() + "/srd51/spells/web.yaml",
                                    schema_root() + "/spell.schema.yaml");
  CHECK_EQ(resolve_spell_vfx(web).linger, "web");

  const std::string schema = read_all(schema_root() + "/spell.schema.yaml");
  const std::string override_yaml =
      "schema_version: 1\n"
      "id: srd51.fire_bolt\n"
      "name: Fire Bolt\n"
      "level: 0\n"
      "school: evocation\n"
      "casting_time: 1 action\n"
      "range: 120 feet\n"
      "components: V, S\n"
      "duration: Instantaneous\n"
      "description: test\n"
      "damage: 1d10\n"
      "damage_type: fire\n"
      "resolution: spell_attack\n"
      "vfx:\n"
      "  delivery: beam\n"
      "  impact: cold\n"
      "  camera_shake: 0.2\n";
  const Spell overridden = load_spell_yaml(override_yaml, schema);
  const ResolvedSpellVfx over = resolve_spell_vfx(overridden);
  CHECK_EQ(over.delivery, "beam");
  CHECK_EQ(over.impact, "cold");
  CHECK(over.camera_shake > 0.19f && over.camera_shake < 0.21f);

  CHECK_THROWS(load_spell_yaml(override_yaml + "  linger: nope\n", schema));

  DiceEngine dice(7);
  Encounter encounter(dice);
  encounter.load_from_data_root(data_root());
  encounter.start();
  force_turn(encounter, "wizard");
  encounter.find_actor("wizard")->position = GridPos{10, 6};
  encounter.find_actor("goblin-1")->position = GridPos{12, 6};
  Intent bolt = make_intent(IntentType::CastSpell, "wizard");
  bolt.action_id = "srd51.fire_bolt";
  bolt.target_id = "goblin-1";
  CHECK(encounter.submit(bolt).ok);
  bool saw_start = false;
  bool saw_resolve = false;
  for (const SpellEvent& event : encounter.spell_events()) {
    if (event.kind == "cast_start" && event.spell_id == "srd51.fire_bolt") {
      saw_start = true;
      CHECK_EQ(event.caster_id, "wizard");
      CHECK_EQ(event.school, "evocation");
      CHECK(!event.target_ids.empty());
    }
    if (event.kind == "resolve" && event.spell_id == "srd51.fire_bolt") {
      saw_resolve = true;
      CHECK(event.outcome == "hit" || event.outcome == "crit" || event.outcome == "miss");
    }
  }
  CHECK(saw_start);
  CHECK(saw_resolve);

  encounter.find_actor("wizard")->action_available = true;
  encounter.find_actor("goblin-1")->position = GridPos{11, 6};
  encounter.find_actor("goblin-2")->position = GridPos{12, 6};
  Intent hands = make_intent(IntentType::CastSpell, "wizard");
  hands.action_id = "srd51.burning_hands";
  hands.aim = GridPos{13, 6};
  CHECK(encounter.submit(hands).ok);
  bool saw_cone = false;
  for (const SpellEvent& event : encounter.spell_events()) {
    if (event.kind == "cast_start" && event.spell_id == "srd51.burning_hands") {
      saw_cone = !event.cells.empty();
    }
  }
  CHECK(saw_cone);

  force_turn(encounter, "wizard");
  encounter.find_actor("wizard")->action_available = true;
  encounter.find_actor("wizard")->slots_remaining[1] =
      std::max(1, encounter.find_actor("wizard")->slots_remaining[1]);
  Intent fog_cast = make_intent(IntentType::CastSpell, "wizard");
  fog_cast.action_id = "srd51.fog_cloud";
  fog_cast.target_id = "cleric";
  fog_cast.aim = encounter.find_actor("cleric")->position;
  CHECK(encounter.submit(fog_cast).ok);
  CHECK(!encounter.linger_zones().empty());
  bool saw_linger = false;
  for (const SpellEvent& event : encounter.spell_events()) {
    if (event.kind == "linger_create" && event.spell_id == "srd51.fog_cloud") {
      saw_linger = true;
      CHECK(!event.cells.empty());
    }
  }
  CHECK(saw_linger);
  encounter.break_concentration_for_test("wizard");
  CHECK(encounter.linger_zones().empty());
  bool saw_expire = false;
  for (const SpellEvent& event : encounter.spell_events()) {
    if (event.kind == "linger_expire") {
      saw_expire = true;
    }
  }
  CHECK(saw_expire);
}

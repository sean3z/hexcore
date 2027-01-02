// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/pack.hpp"

#include <cstdlib>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_models();
void test_shop();
void test_rest();
void test_rest_clock();
void test_door_return_to_origin();
void test_rest_interrupt_spawns_near_party();
void test_sounds();
void test_doors();
void test_spell_vfx();
void test_hxpak();
void test_rules_batch();
void test_runtime();
void test_assets();
void test_areas();
void test_procgen();
void test_surfaces();

int main() {
  const std::string root = HEXCORE_SOURCE_DIR;
  setenv("HEXCORE_SCHEMA_ROOT", (root + "/schemas/v1").c_str(), 0);
  setenv("HEXCORE_DATA_ROOT", (root + "/data").c_str(), 0);
  setenv("HEXCORE_GAME_ROOT", root.c_str(), 0);
  hexcore::set_active_campaign_pack(root + "/tests/fixtures/briarwatch_manor");
  hexcore::mount_campaign_pack(root, root + "/tests/fixtures/briarwatch_manor");
  test_dice();
  test_ability();
  test_checks();
  test_initiative();
  test_modifiers();
  test_content();
  test_models();
  test_combat();
  test_throw_action();
  test_magic_missile_total_cover();
  test_enemy_ai_paths_around_wall();
  test_vision();
  test_single_player_follower_joins();
  test_rules_depth();
  test_protocol();
  test_session();
  test_creation();
  test_encounter();
  test_campaign();
  test_inventory();
  test_dialogue();
  test_hazards();
  test_class_features();
  test_pack();
  test_immersion();
  test_sounds();
  test_spell_vfx();
  test_shop();
  test_rest();
  test_rest_clock();
  test_door_return_to_origin();
  test_rest_interrupt_spawns_near_party();
  test_doors();
  test_hxpak();
  test_rules_batch();
  test_runtime();
  test_assets();
  test_areas();
  test_procgen();
  test_surfaces();

  std::cout << g_checks << " checks, " << g_failures << " failures\n";
  return g_failures == 0 ? 0 : 1;
}

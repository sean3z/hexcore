// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/vision.hpp"
#include "hexcore/world.hpp"

#include <algorithm>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string data_root() { return std::string(HEXCORE_SOURCE_DIR) + "/data"; }

hexcore::Intent intent(hexcore::IntentType type, const std::string& actor) {
  hexcore::Intent value;
  value.type = type;
  value.actor_id = actor;
  return value;
}

bool order_contains(const hexcore::Encounter& encounter, const std::string& id) {
  const auto& order = encounter.turn_order();
  return std::find(order.begin(), order.end(), id) != order.end();
}

}  // namespace

void test_vision() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const LightDef torch = load_light_file(root + "/data/srd51/lights/torch.yaml",
                                         root + "/schemas/v1/light.schema.yaml");
  CHECK_EQ(torch.bright_feet, 20);
  CHECK_EQ(torch.dim_feet, 20);
  const LightDef brazier = load_light_file(root + "/data/srd51/lights/brazier.yaml",
                                           root + "/schemas/v1/light.schema.yaml");
  CHECK_EQ(brazier.bright_feet, 30);
  CHECK_EQ(brazier.dim_feet, 30);

  const Character cleric = load_character_file(
      root + "/data/srd51/characters/cleric.yaml",
      root + "/schemas/v1/character.schema.yaml");
  CHECK_EQ(cleric.race, "dwarf");
  CHECK_EQ(cleric.darkvision_feet, 60);
  CHECK_EQ(cleric.passive_perception, 15);

  const Creature goblin = load_creature_file(
      root + "/data/srd51/creatures/goblin.yaml",
      root + "/schemas/v1/creature.schema.yaml");
  CHECK_EQ(goblin.darkvision_feet, 60);
  CHECK_EQ(goblin.stealth_bonus, 6);

  GridMap map;
  map.width = 16;
  map.height = 8;
  map.blocked.assign(16 * 8, 0);
  map.difficult.assign(16 * 8, 0);
  map.set_blocked(GridPos{6, 3}, true);

  LightSource torch_light;
  torch_light.id = "torch";
  torch_light.kind = "torch";
  torch_light.position = cell_center_feet(GridPos{2, 3});
  torch_light.bright_feet = 20;
  torch_light.dim_feet = 20;
  const std::vector<LightSource> lights{torch_light};

  CHECK(light_at(map, AmbientLight::Darkness, lights, cell_center_feet(GridPos{2, 3})) ==
        LightLevel::Bright);
  CHECK(light_at(map, AmbientLight::Darkness, lights, cell_center_feet(GridPos{5, 3})) ==
        LightLevel::Bright);
  CHECK(light_at(map, AmbientLight::Darkness, lights, cell_center_feet(GridPos{8, 6})) ==
        LightLevel::Dim);
  CHECK(light_at(map, AmbientLight::Darkness, lights, cell_center_feet(GridPos{8, 3})) ==
        LightLevel::Darkness);  // wall blocks the torch
  CHECK(light_at(map, AmbientLight::Bright, {}, cell_center_feet(GridPos{10, 3})) ==
        LightLevel::Bright);

  CHECK(line_of_sight_cells(map, GridPos{2, 3}, GridPos{5, 3}));
  CHECK(!line_of_sight_cells(map, GridPos{2, 3}, GridPos{8, 3}));

  CHECK(perceived_light(LightLevel::Dim, 60, 20.0f) == LightLevel::Bright);
  CHECK(perceived_light(LightLevel::Darkness, 60, 20.0f) == LightLevel::Dim);
  CHECK(perceived_light(LightLevel::Darkness, 60, 80.0f) == LightLevel::Darkness);
  CHECK(perceived_light(LightLevel::Darkness, 0, 10.0f) == LightLevel::Darkness);

  CHECK_EQ(passive_perception_for_sight(15, Obscurement::None), 15);
  CHECK_EQ(passive_perception_for_sight(15, Obscurement::Light), 10);
  CHECK(sight_perception_auto_fails(Obscurement::Heavy));
  CHECK(!sight_perception_auto_fails(Obscurement::Light));

  Senses human;
  human.view_distance_feet = 120;
  Senses dwarf;
  dwarf.darkvision_feet = 60;
  dwarf.view_distance_feet = 120;
  const WorldPos dark_cell = cell_center_feet(GridPos{12, 3});
  CHECK(!can_see_point(map, AmbientLight::Darkness, lights, cell_center_feet(GridPos{11, 3}),
                       human, dark_cell));
  CHECK(can_see_point(map, AmbientLight::Darkness, lights, cell_center_feet(GridPos{11, 3}),
                      dwarf, dark_cell));

  DiceEngine dice(42);
  Encounter encounter(dice);
  encounter.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  encounter.start_exploration();
  encounter.setup_single_player("player-1", "fighter");
  CHECK(encounter.mode() == PlayMode::Exploration);
  CHECK_EQ(encounter.join_radius_feet(), 30);
  CHECK(encounter.find_actor("cleric")->darkvision_feet == 60);
  CHECK(encounter.find_actor("fighter")->darkvision_feet == 0);
  CHECK(encounter.find_actor("goblin-1")->darkvision_feet == 60);

  // Party starts in torchlight; the east ambush is dark for humans.
  CHECK(encounter.light_at_actor(*encounter.find_actor("fighter")) != LightLevel::Darkness);
  encounter.set_world_for_test("fighter", cell_center_feet(GridPos{22, 0}));
  encounter.set_world_for_test("cleric", cell_center_feet(GridPos{22, 1}));
  encounter.set_world_for_test("goblin-1", cell_center_feet(GridPos{23, 0}));
  CHECK(!encounter.can_see(*encounter.find_actor("fighter"),
                           *encounter.find_actor("goblin-1")));
  CHECK(encounter.can_see(*encounter.find_actor("cleric"),
                          *encounter.find_actor("goblin-1")));
  CHECK(encounter.obscurement_of(*encounter.find_actor("fighter"),
                                 *encounter.find_actor("goblin-1")) == Obscurement::Heavy);
  CHECK(encounter.attack_mode_for_test("fighter", "goblin-1", "Longsword") ==
        RollMode::Disadvantage);
  // Goblin has darkvision, fighter cannot see the goblin: goblin attacks with advantage
  // from being unseen, but the fighter also cannot see... fighter is in darkness too.
  // Place fighter back in torchlight so the goblin is the unseen attacker.
  encounter.set_world_for_test("fighter", cell_center_feet(GridPos{3, 6}));
  encounter.set_world_for_test("goblin-1", cell_center_feet(GridPos{3, 6}));
  encounter.find_actor("goblin-1")->world = WorldPos{3.5f * 5.0f + 40.0f, 6.5f * 5.0f};
  encounter.find_actor("goblin-1")->position = feet_to_cell(encounter.find_actor("goblin-1")->world);

  DiceEngine dice_mode(7);
  Encounter combat(dice_mode);
  combat.load_from_data_root(data_root());
  combat.start();
  CHECK(combat.mode() == PlayMode::Combat);
  CHECK_EQ(combat.turn_order().size(), 7u);
  combat.find_actor("fighter")->position = GridPos{2, 4};
  combat.find_actor("goblin-1")->position = GridPos{3, 4};
  sync_world_from_grid(*combat.find_actor("fighter"));
  sync_world_from_grid(*combat.find_actor("goblin-1"));
  CHECK(combat.can_see(*combat.find_actor("fighter"), *combat.find_actor("goblin-1")));
  CHECK(combat.attack_mode_for_test("fighter", "goblin-1", "Longsword") !=
        RollMode::Disadvantage);

  DiceEngine dice_dark(11);
  Encounter dark(dice_dark);
  dark.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  dark.start();
  dark.find_actor("fighter")->position = GridPos{22, 0};
  dark.find_actor("goblin-1")->position = GridPos{23, 0};
  sync_world_from_grid(*dark.find_actor("fighter"));
  sync_world_from_grid(*dark.find_actor("goblin-1"));
  CHECK(!dark.can_see(*dark.find_actor("fighter"), *dark.find_actor("goblin-1")));
  CHECK(dark.can_see(*dark.find_actor("goblin-1"), *dark.find_actor("fighter")));
  CHECK(dark.attack_mode_for_test("fighter", "goblin-1", "Longsword") ==
        RollMode::Disadvantage);
  const RollMode goblin_mode =
      dark.attack_mode_for_test("goblin-1", "fighter", "Scimitar");
  CHECK(goblin_mode == RollMode::Advantage);

  DiceEngine dice_notice(3);
  Encounter notice(dice_notice);
  notice.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  notice.start_exploration();
  notice.setup_single_player("player-1", "fighter");
  notice.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  notice.set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  notice.set_world_for_test("cleric", cell_center_feet(GridPos{1, 1}));
  notice.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  notice.set_world_for_test("goblin-2", cell_center_feet(GridPos{22, 12}));
  notice.set_world_for_test("wolf", cell_center_feet(GridPos{22, 1}));
  notice.set_world_for_test("skeleton", cell_center_feet(GridPos{23, 12}));
  CHECK(notice.evaluate_notice());
  CHECK(notice.mode() == PlayMode::Combat);
  CHECK(order_contains(notice, "fighter"));
  CHECK(order_contains(notice, "goblin-1"));
  // Single-player followers catch up and join when the leader starts combat.
  CHECK(order_contains(notice, "wizard"));
  CHECK(notice.find_actor("wizard")->in_combat);
  CHECK(notice.find_actor("fighter")->in_combat);

  DiceEngine dice_hide(19);
  Encounter hidden(dice_hide);
  hidden.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  hidden.start_exploration();
  hidden.setup_single_player("player-1", "fighter");
  hidden.find_actor("fighter")->hidden = true;
  hidden.find_actor("fighter")->stealth_bonus = 40;
  hidden.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  hidden.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  NoticeResult sneak = hidden.notice_check(*hidden.find_actor("goblin-1"),
                                           *hidden.find_actor("fighter"));
  CHECK(sneak.rolled);
  CHECK(!sneak.noticed);

  hidden.find_actor("fighter")->stealth_bonus = -20;
  NoticeResult spotted = hidden.notice_check(*hidden.find_actor("goblin-1"),
                                             *hidden.find_actor("fighter"));
  CHECK(spotted.noticed);

  DiceEngine dice_mp(5);
  Encounter mp(dice_mp);
  mp.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  mp.start_exploration();
  Intent claim_a = intent(IntentType::ClaimControl, "fighter");
  claim_a.player_id = "player-a";
  Intent claim_b = intent(IntentType::ClaimControl, "wizard");
  claim_b.player_id = "player-b";
  CHECK(mp.submit(claim_a).ok);
  CHECK(mp.submit(claim_b).ok);
  CHECK(mp.find_actor("fighter")->control.player_id == "player-a");
  CHECK(mp.find_actor("wizard")->control.player_id == "player-b");
  CHECK(mp.find_actor("fighter")->follow_target_id.empty());
  CHECK(mp.find_actor("wizard")->follow_target_id.empty());
  CHECK(!mp.find_actor("cleric")->follow_target_id.empty());

  Intent stolen = intent(IntentType::ExploreMove, "wizard");
  stolen.player_id = "player-a";
  stolen.world_destination = true;
  stolen.dest_x_feet = 20.0f;
  stolen.dest_y_feet = 20.0f;
  CHECK(!mp.submit(stolen).ok);

  Intent move_a = intent(IntentType::ExploreMove, "fighter");
  move_a.player_id = "player-a";
  move_a.world_destination = true;
  move_a.dest_x_feet = 30.0f;
  move_a.dest_y_feet = 32.5f;
  Intent move_b = intent(IntentType::ExploreMove, "wizard");
  move_b.player_id = "player-b";
  move_b.world_destination = true;
  move_b.dest_x_feet = 12.5f;
  move_b.dest_y_feet = 12.5f;
  CHECK(mp.submit(move_a).ok);
  CHECK(mp.submit(move_b).ok);
  mp.advance_exploration(4.0f);
  CHECK(mp.find_actor("fighter")->world.x > 20.0f);
  CHECK(mp.find_actor("wizard")->world.y < 20.0f);
  CHECK(std::fabs(mp.find_actor("fighter")->world.x - mp.find_actor("wizard")->world.x) >
        5.0f);

  DiceEngine dice_sp(5);
  Encounter sp(dice_sp);
  sp.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  sp.start_exploration();
  sp.setup_single_player("player-1", "fighter");
  CHECK_EQ(sp.find_actor("wizard")->follow_target_id, "fighter");
  Intent lead = intent(IntentType::ExploreMove, "fighter");
  lead.player_id = "player-1";
  lead.world_destination = true;
  lead.dest_x_feet = 28.0f;
  lead.dest_y_feet = 12.5f;
  CHECK(sp.submit(lead).ok);
  sp.advance_exploration(3.0f);
  CHECK(sp.mode() == PlayMode::Exploration);
  CHECK(sp.find_actor("fighter")->world.x > 16.0f);
  CHECK(sp.find_actor("wizard")->world.x > 8.0f);

  DiceEngine dice_zone(21);
  Encounter zone(dice_zone);
  zone.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  zone.start_exploration();
  Intent claim_f = intent(IntentType::ClaimControl, "fighter");
  claim_f.player_id = "player-a";
  Intent claim_w = intent(IntentType::ClaimControl, "wizard");
  claim_w.player_id = "player-b";
  CHECK(zone.submit(claim_f).ok);
  CHECK(zone.submit(claim_w).ok);
  zone.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  zone.set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  zone.set_world_for_test("cleric", cell_center_feet(GridPos{1, 1}));
  zone.find_actor("cleric")->control = ai_owner();
  zone.find_actor("cleric")->follow_target_id.clear();
  zone.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  zone.set_world_for_test("goblin-2", cell_center_feet(GridPos{22, 12}));
  zone.set_world_for_test("wolf", cell_center_feet(GridPos{22, 11}));
  zone.set_world_for_test("skeleton", cell_center_feet(GridPos{23, 12}));
  CHECK(zone.evaluate_notice());
  CHECK(zone.mode() == PlayMode::Combat);
  CHECK(zone.find_actor("fighter")->in_combat);
  CHECK(!zone.find_actor("wizard")->in_combat);
  CHECK(!order_contains(zone, "wizard"));
  const WorldPos wizard_before = zone.find_actor("wizard")->world;
  Intent roam = intent(IntentType::ExploreMove, "wizard");
  roam.player_id = "player-b";
  roam.world_destination = true;
  roam.dest_x_feet = 22.5f;
  roam.dest_y_feet = 17.5f;
  CHECK(zone.submit(roam).ok);
  zone.advance_exploration(1.0f);
  CHECK(!zone.find_actor("wizard")->in_combat);
  CHECK(zone.find_actor("wizard")->world.x != wizard_before.x ||
        zone.find_actor("wizard")->world.y != wizard_before.y);

  zone.set_world_for_test("wizard", cell_center_feet(GridPos{19, 6}));
  zone.advance_exploration(0.1f);
  CHECK(zone.find_actor("wizard")->in_combat);
  CHECK(!order_contains(zone, "wizard"));
  CHECK(zone.find_actor("wizard")->joins_on_round > zone.round());
  bool saw_join = false;
  bool saw_slot = false;
  for (const CombatLogLine& line : zone.combat_log()) {
    if (line.text.find("joins combat") != std::string::npos) {
      saw_join = true;
    }
    if (line.text.find("next round") != std::string::npos) {
      saw_slot = true;
    }
  }
  CHECK(saw_join);
  CHECK(saw_slot);

  DiceEngine dice_atk(8);
  Encounter pull(dice_atk);
  pull.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  pull.start_exploration();
  Intent claim_pf = intent(IntentType::ClaimControl, "fighter");
  claim_pf.player_id = "player-a";
  Intent claim_pw = intent(IntentType::ClaimControl, "wizard");
  claim_pw.player_id = "player-b";
  CHECK(pull.submit(claim_pf).ok);
  CHECK(pull.submit(claim_pw).ok);
  pull.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  pull.set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  pull.set_world_for_test("cleric", cell_center_feet(GridPos{1, 1}));
  pull.find_actor("cleric")->follow_target_id.clear();
  pull.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  pull.set_world_for_test("goblin-2", cell_center_feet(GridPos{22, 12}));
  pull.set_world_for_test("wolf", cell_center_feet(GridPos{22, 11}));
  pull.set_world_for_test("skeleton", cell_center_feet(GridPos{23, 12}));
  CHECK(pull.evaluate_notice());
  CHECK(!pull.find_actor("wizard")->in_combat);
  pull.set_world_for_test("wizard", cell_center_feet(GridPos{16, 6}));
  pull.find_actor("wizard")->world = cell_center_feet(GridPos{16, 6});
  Intent bolt = intent(IntentType::CastSpell, "wizard");
  bolt.player_id = "player-b";
  bolt.action_id = "srd51.fire_bolt";
  bolt.target_id = "goblin-1";
  CHECK(pull.submit(bolt).ok);
  CHECK(pull.find_actor("wizard")->in_combat);
  CHECK(!order_contains(pull, "wizard"));
  CHECK(pull.find_actor("wizard")->joins_on_round > pull.round());

  DiceEngine dice_end(13);
  Encounter ending(dice_end);
  ending.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  ending.start_exploration();
  ending.setup_single_player("player-1", "fighter");
  ending.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  ending.set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  ending.set_world_for_test("cleric", cell_center_feet(GridPos{1, 1}));
  ending.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  ending.set_world_for_test("goblin-2", cell_center_feet(GridPos{22, 12}));
  ending.set_world_for_test("wolf", cell_center_feet(GridPos{22, 11}));
  ending.set_world_for_test("skeleton", cell_center_feet(GridPos{23, 12}));
  CHECK(ending.evaluate_notice());
  CHECK(ending.mode() == PlayMode::Combat);
  for (Actor& actor : const_cast<std::vector<Actor>&>(ending.actors())) {
    if (actor.side == Side::Enemy && actor.in_combat) {
      ending.set_hp_for_test(actor.id, 0);
    }
  }
  if (ending.current_actor() != nullptr) {
    ending.submit(intent(IntentType::EndTurn, ending.current_actor()->id));
  }
  // Force a finish check by ending turns until combat closes or a guard trips.
  int guard = 0;
  while (ending.mode() == PlayMode::Combat && ending.current_actor() != nullptr &&
         guard < 16) {
    ending.submit(intent(IntentType::EndTurn, ending.current_actor()->id));
    ++guard;
  }
  CHECK(ending.mode() == PlayMode::Exploration);
  CHECK(!ending.finished());
  CHECK(!ending.find_actor("wizard")->in_combat);
  CHECK(ending.turn_order().empty());
  CHECK(ending.current_actor() == nullptr);

  DiceEngine dice_split(11);
  Encounter split(dice_split);
  split.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  split.start_exploration();
  CHECK(!split.shared_party_vision());
  Intent claim_split_f = intent(IntentType::ClaimControl, "fighter");
  claim_split_f.player_id = "player-1";
  Intent claim_split_w = intent(IntentType::ClaimControl, "wizard");
  claim_split_w.player_id = "player-2";
  CHECK(split.submit(claim_split_f).ok);
  CHECK(split.submit(claim_split_w).ok);
  split.find_actor("cleric")->control = ai_owner();
  split.find_actor("cleric")->follow_target_id = "wizard";
  split.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  split.set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  split.set_world_for_test("cleric", cell_center_feet(GridPos{1, 1}));
  split.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  split.advance_exploration(0.01f);
  CHECK(split.player_can_see_actor("player-1", *split.find_actor("goblin-1")));
  CHECK(!split.player_can_see_actor("player-2", *split.find_actor("goblin-1")));
  CHECK(split.vision_owner_of(*split.find_actor("cleric")) == "player-2");
  split.find_actor("cleric")->follow_target_id.clear();
  CHECK(split.vision_owner_of(*split.find_actor("cleric")).empty());
  split.set_shared_party_vision(true);
  CHECK(split.player_can_see_actor("player-2", *split.find_actor("goblin-1")));
}

void test_single_player_follower_joins() {
  using namespace hexcore;

  // Single player: the wizard is picked as leader, then leadership goes back
  // to the fighter. The wizard must follow the fighter again and join the
  // Captain-style fight even when it is outside the join radius.
  DiceEngine dice(3);
  Encounter solo(dice);
  solo.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  solo.start_exploration();
  solo.setup_single_player("player-1", "fighter");
  CHECK(solo.submit(intent(IntentType::SelectLeader, "wizard")).ok);
  CHECK(solo.submit(intent(IntentType::SelectLeader, "fighter")).ok);
  CHECK_EQ(solo.leader_id(), "fighter");
  CHECK(!solo.find_actor("wizard")->control.is_player());
  CHECK_EQ(solo.find_actor("wizard")->follow_target_id, "fighter");
  solo.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  solo.set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  solo.set_world_for_test("cleric", cell_center_feet(GridPos{19, 7}));
  solo.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  solo.set_world_for_test("goblin-2", cell_center_feet(GridPos{22, 12}));
  solo.set_world_for_test("wolf", cell_center_feet(GridPos{22, 1}));
  solo.set_world_for_test("skeleton", cell_center_feet(GridPos{23, 12}));
  CHECK(solo.evaluate_notice());
  CHECK(solo.mode() == PlayMode::Combat);
  CHECK(solo.find_actor("wizard")->in_combat);
  CHECK(order_contains(solo, "wizard"));
  CHECK(solo.find_actor("cleric")->in_combat);

  // Co-op: a player-controlled wizard outside the bubble stays in free roam.
  DiceEngine coop_dice(21);
  Encounter coop(coop_dice);
  coop.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  coop.start_exploration();
  coop.set_connected_players({"player-a", "player-b"}, "player-a");
  Intent claim_f = intent(IntentType::ClaimControl, "fighter");
  claim_f.player_id = "player-a";
  Intent claim_w = intent(IntentType::ClaimControl, "wizard");
  claim_w.player_id = "player-b";
  CHECK(coop.submit(claim_f).ok);
  CHECK(coop.submit(claim_w).ok);
  coop.set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  coop.set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  coop.set_world_for_test("cleric", cell_center_feet(GridPos{19, 7}));
  coop.set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  coop.set_world_for_test("goblin-2", cell_center_feet(GridPos{22, 12}));
  coop.set_world_for_test("wolf", cell_center_feet(GridPos{22, 11}));
  coop.set_world_for_test("skeleton", cell_center_feet(GridPos{23, 12}));
  CHECK(coop.evaluate_notice());
  CHECK(coop.find_actor("fighter")->in_combat);
  CHECK(!coop.find_actor("wizard")->in_combat);
}

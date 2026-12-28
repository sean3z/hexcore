// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/content.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/grid.hpp"
#include "hexcore/world.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string data_root() { return std::string(HEXCORE_SOURCE_DIR) + "/data"; }

hexcore::Intent make_intent(hexcore::IntentType type, const std::string& actor) {
  hexcore::Intent intent;
  intent.type = type;
  intent.actor_id = actor;
  return intent;
}

void force_turn(hexcore::Encounter& encounter, const std::string& actor_id) {
  int guard = 0;
  while (encounter.current_actor() != nullptr &&
         encounter.current_actor()->id != actor_id && guard < 32) {
    hexcore::Intent end = make_intent(hexcore::IntentType::EndTurn,
                                      encounter.current_actor()->id);
    encounter.submit(end);
    ++guard;
  }
}

}  // namespace

void test_combat() {
  using namespace hexcore;

  CHECK_EQ(apply_defenses(10, DamageType::Fire, Defenses{}), 10);
  Defenses resist;
  resist.resistances.push_back(DamageType::Fire);
  CHECK_EQ(apply_defenses(11, DamageType::Fire, resist), 5);
  Defenses vuln;
  vuln.vulnerabilities.push_back(DamageType::Bludgeoning);
  CHECK_EQ(apply_defenses(7, DamageType::Bludgeoning, vuln), 14);
  Defenses immune;
  immune.immunities.push_back(DamageType::Poison);
  CHECK_EQ(apply_defenses(9, DamageType::Poison, immune), 0);
  Defenses both;
  both.resistances.push_back(DamageType::Fire);
  both.vulnerabilities.push_back(DamageType::Fire);
  CHECK_EQ(apply_defenses(10, DamageType::Fire, both), 10);

  CHECK_EQ(grid_distance_feet(GridPos{0, 0}, GridPos{3, 0}), 15);
  CHECK_EQ(grid_distance_feet(GridPos{0, 0}, GridPos{2, 2}), 10);

  GridMap map;
  map.width = 6;
  map.height = 3;
  map.blocked.assign(18, 0);
  map.difficult.assign(18, 0);
  map.set_blocked(GridPos{2, 0}, true);
  map.set_blocked(GridPos{2, 2}, true);
  map.set_difficult(GridPos{2, 1}, true);
  PathQuery query;
  query.start = GridPos{1, 1};
  query.goal = GridPos{3, 1};
  query.movement_remaining = 30;
  const PathResult path = find_path(map, query);
  CHECK(path.ok);
  CHECK_EQ(path.cost_feet, 15);  // difficult 10 + normal 5
  query.movement_remaining = 10;
  CHECK(!find_path(map, query).ok);

  query.movement_remaining = 30;
  query.prone = true;
  const PathResult crawl = find_path(map, query);
  CHECK(crawl.ok);
  CHECK_EQ(crawl.cost_feet, 25);  // difficult+crawl 15 + crawl 10

  CHECK(in_cone(GridPos{5, 5}, GridPos{8, 5}, GridPos{7, 5}, 15));
  CHECK(!in_cone(GridPos{5, 5}, GridPos{8, 5}, GridPos{5, 8}, 15));

  const std::string root = HEXCORE_SOURCE_DIR;
  const Character fighter = load_character_file(
      std::string(root) + "/data/srd51/characters/fighter.yaml",
      std::string(root) + "/schemas/v1/character.schema.yaml");
  CHECK_EQ(fighter.id, "srd51.pc.fighter");
  CHECK_EQ(fighter.level, 3);
  CHECK_EQ(fighter.hit_points, 28);
  CHECK(!fighter.attacks.empty());

  const Creature goblin = load_creature_file(
      std::string(root) + "/data/srd51/creatures/goblin.yaml",
      std::string(root) + "/schemas/v1/creature.schema.yaml");
  CHECK_EQ(goblin.armor_class, 15);
  CHECK_EQ(goblin.hit_points, 7);
  CHECK_EQ(goblin.attacks.size(), 2u);

  const Creature skeleton = load_creature_file(
      std::string(root) + "/data/srd51/creatures/skeleton.yaml",
      std::string(root) + "/schemas/v1/creature.schema.yaml");
  CHECK(has_damage_type(skeleton.defenses.vulnerabilities, DamageType::Bludgeoning));
  CHECK(has_damage_type(skeleton.defenses.immunities, DamageType::Poison));

  const Spell missile = load_spell_file(
      std::string(root) + "/data/srd51/spells/magic_missile.yaml",
      std::string(root) + "/schemas/v1/spell.schema.yaml");
  CHECK_EQ(missile.missiles, 3);
  CHECK_EQ(missile.resolution, "auto");

  DiceEngine dice_a(42);
  Encounter encounter_a(dice_a);
  encounter_a.load_from_data_root(data_root());
  encounter_a.start();
  CHECK(encounter_a.started());
  CHECK(encounter_a.current_actor() != nullptr);
  CHECK_EQ(encounter_a.turn_order().size(), 7u);
  CHECK(!dice_a.log().empty());
  CHECK(encounter_a.find_actor("fighter") != nullptr);
  CHECK(encounter_a.find_actor("fighter")->model.rfind("res://assets/", 0) == 0);
  CHECK(encounter_a.find_actor("wizard")->model.rfind("res://assets/", 0) == 0);
  CHECK(encounter_a.find_actor("cleric")->model.rfind("res://assets/", 0) == 0);
  CHECK(encounter_a.find_actor("cleric")->model_scale < 0.6f);
  CHECK(encounter_a.find_actor("skeleton")->model.rfind("res://assets/", 0) == 0);
  CHECK(encounter_a.find_actor("wolf")->model.rfind("res://assets/", 0) == 0);

  DiceEngine dice_b(42);
  Encounter encounter_b(dice_b);
  encounter_b.load_from_data_root(data_root());
  encounter_b.start();
  CHECK_EQ(encounter_a.turn_order()[0], encounter_b.turn_order()[0]);
  CHECK_EQ(dice_a.log().front().total, dice_b.log().front().total);

  // Wrong actor cannot act.
  Intent stolen = make_intent(IntentType::Dodge, "wizard");
  if (encounter_a.current_actor()->id != "wizard") {
    const IntentResult rejected = encounter_a.submit(stolen);
    CHECK(!rejected.ok);
  }

  force_turn(encounter_a, "fighter");
  CHECK(encounter_a.current_actor() != nullptr);
  CHECK_EQ(encounter_a.current_actor()->id, "fighter");

  const auto reachable = encounter_a.reachable("fighter");
  CHECK(!reachable.empty());
  Intent move = make_intent(IntentType::Move, "fighter");
  move.destination = reachable.front().first;
  const int movement_before = encounter_a.find_actor("fighter")->movement_remaining;
  CHECK(encounter_a.submit(move).ok);
  CHECK(encounter_a.find_actor("fighter")->movement_remaining < movement_before);

  CHECK(encounter_a.submit(make_intent(IntentType::Dash, "fighter")).ok);
  CHECK(!encounter_a.find_actor("fighter")->action_available);
  CHECK(!encounter_a.submit(make_intent(IntentType::Dodge, "fighter")).ok);

  encounter_a.apply_condition_for_test("goblin-1", Condition::Prone);
  CHECK(has_condition(encounter_a.find_actor("goblin-1")->conditions, Condition::Prone));
  encounter_a.apply_condition_for_test("fighter", Condition::Poisoned);
  CHECK(has_condition(encounter_a.find_actor("fighter")->conditions, Condition::Poisoned));
  encounter_a.apply_condition_for_test("wizard", Condition::Frightened, "wolf");
  CHECK(has_condition(encounter_a.find_actor("wizard")->conditions, Condition::Frightened));

  // Place fighter next to the skeleton and attack with a deterministic seed.
  encounter_a.find_actor("fighter")->position = GridPos{13, 5};
  encounter_a.find_actor("skeleton")->position = GridPos{14, 5};
  encounter_a.find_actor("fighter")->action_available = true;
  const int skeleton_hp = encounter_a.find_actor("skeleton")->hp;
  Intent swing = make_intent(IntentType::Attack, "fighter");
  swing.target_id = "skeleton";
  swing.action_id = "Longsword";
  const std::size_t rolls_before = dice_a.log().size();
  CHECK(encounter_a.submit(swing).ok);
  CHECK(dice_a.log().size() > rolls_before);
  CHECK(encounter_a.find_actor("skeleton")->hp <= skeleton_hp);

  // Cleric mace is bludgeoning, so the skeleton's vulnerability applies.
  DiceEngine dice_c(99);
  Encounter encounter_c(dice_c);
  encounter_c.load_from_data_root(data_root());
  encounter_c.start();
  force_turn(encounter_c, "cleric");
  encounter_c.find_actor("cleric")->position = GridPos{13, 5};
  encounter_c.find_actor("skeleton")->position = GridPos{14, 5};
  encounter_c.find_actor("skeleton")->hp = 13;
  bool saw_hit = false;
  for (int attempt = 0; attempt < 12 && encounter_c.find_actor("skeleton")->hp == 13;
       ++attempt) {
    encounter_c.find_actor("cleric")->action_available = true;
    Intent mace = make_intent(IntentType::Attack, "cleric");
    mace.target_id = "skeleton";
    mace.action_id = "Mace";
    encounter_c.submit(mace);
    if (encounter_c.find_actor("skeleton")->hp < 13) {
      saw_hit = true;
    }
  }
  CHECK(saw_hit);
  CHECK(encounter_c.find_actor("skeleton")->hp <= 13);

  DiceEngine dice_d(7);
  Encounter spells(dice_d);
  spells.load_from_data_root(data_root());
  spells.start();
  force_turn(spells, "wizard");
  spells.find_actor("wizard")->position = GridPos{10, 6};
  spells.find_actor("goblin-1")->position = GridPos{12, 6};
  Intent bolt = make_intent(IntentType::CastSpell, "wizard");
  bolt.action_id = "srd51.fire_bolt";
  bolt.target_id = "goblin-1";
  CHECK(spells.submit(bolt).ok);
  CHECK(!spells.find_actor("wizard")->action_available);

  spells.find_actor("wizard")->action_available = true;
  const int slots_before = spells.find_actor("wizard")->slots_remaining[1];
  Intent missiles = make_intent(IntentType::CastSpell, "wizard");
  missiles.action_id = "srd51.magic_missile";
  missiles.target_id = "goblin-1";
  CHECK(spells.submit(missiles).ok);
  CHECK_EQ(spells.find_actor("wizard")->slots_remaining[1], slots_before - 1);

  spells.find_actor("wizard")->action_available = true;
  spells.find_actor("goblin-2")->position = GridPos{11, 6};
  Intent hands = make_intent(IntentType::CastSpell, "wizard");
  hands.action_id = "srd51.burning_hands";
  hands.aim = GridPos{13, 6};
  CHECK(spells.submit(hands).ok);

  DiceEngine dice_e(11);
  Encounter heal(dice_e);
  heal.load_from_data_root(data_root());
  heal.start();
  force_turn(heal, "cleric");
  heal.find_actor("fighter")->hp = 10;
  heal.find_actor("cleric")->position = GridPos{2, 4};
  heal.find_actor("fighter")->position = GridPos{2, 5};
  Intent cure = make_intent(IntentType::CastSpell, "cleric");
  cure.action_id = "srd51.cure_wounds";
  cure.target_id = "fighter";
  CHECK(heal.submit(cure).ok);
  CHECK(heal.find_actor("fighter")->hp > 10);

  DiceEngine dice_f(21);
  Encounter dying(dice_f);
  dying.load_from_data_root(data_root());
  dying.start();
  if (dying.current_actor() != nullptr && dying.current_actor()->id == "fighter") {
    dying.submit(make_intent(IntentType::EndTurn, "fighter"));
  }
  dying.set_hp_for_test("fighter", 0);
  CHECK(dying.find_actor("fighter")->hp == 0);
  CHECK(has_condition(dying.find_actor("fighter")->conditions, Condition::Unconscious));
  force_turn(dying, "fighter");
  // Unconscious fighter either recovered on a natural 20 or skipped after a death save.
  CHECK(dying.current_actor() == nullptr || dying.current_actor()->id != "fighter" ||
        dying.find_actor("fighter")->hp > 0);

  DiceEngine dice_g(5);
  Encounter oa(dice_g);
  oa.load_from_data_root(data_root());
  oa.start();
  force_turn(oa, "fighter");
  oa.find_actor("fighter")->position = GridPos{5, 5};
  oa.find_actor("goblin-1")->position = GridPos{6, 5};
  oa.find_actor("goblin-1")->reaction_available = true;
  Intent flee = make_intent(IntentType::Move, "fighter");
  flee.destination = GridPos{4, 5};
  CHECK(oa.submit(flee).ok);
  CHECK(!oa.find_actor("goblin-1")->reaction_available);

  DiceEngine dice_h(5);
  Encounter disengage(dice_h);
  disengage.load_from_data_root(data_root());
  disengage.start();
  force_turn(disengage, "fighter");
  disengage.find_actor("fighter")->position = GridPos{5, 5};
  disengage.find_actor("goblin-1")->position = GridPos{6, 5};
  disengage.find_actor("goblin-1")->reaction_available = true;
  CHECK(disengage.submit(make_intent(IntentType::Disengage, "fighter")).ok);
  Intent leave = make_intent(IntentType::Move, "fighter");
  leave.destination = GridPos{4, 5};
  CHECK(disengage.submit(leave).ok);
  CHECK(disengage.find_actor("goblin-1")->reaction_available);

  DiceEngine dice_i(3);
  Encounter ai(dice_i);
  ai.load_from_data_root(data_root());
  ai.start();
  int ai_guard = 0;
  while (ai.current_actor() != nullptr && ai.current_actor()->side == Side::Enemy &&
         ai_guard < 8) {
    CHECK(ai.run_ai_if_needed());
    ++ai_guard;
  }
  CHECK(ai.current_actor() == nullptr || ai.current_actor()->side == Side::Party ||
        ai.finished());

  CHECK(parse_condition("frightened") == Condition::Frightened);
  CHECK_EQ(std::string(condition_name(Condition::Poisoned)), "poisoned");

  // High ground modifier, attack preview, and move preview (BG3 combat readability).
  DiceEngine dice_bg3(11);
  Encounter bg3(dice_bg3);
  bg3.load_from_data_root(data_root());
  bg3.start();
  force_turn(bg3, "fighter");
  bg3.find_actor("fighter")->position = GridPos{4, 4};
  bg3.find_actor("goblin-1")->position = GridPos{5, 4};
  bg3.find_actor("goblin-1")->reaction_available = true;

  MovePreview mp_oa = bg3.preview_move("fighter", GridPos{2, 4});
  CHECK(mp_oa.ok);
  CHECK(mp_oa.in_range);
  CHECK(!mp_oa.dash_reachable);
  CHECK(mp_oa.provokes_oa);
  CHECK(!mp_oa.oa_reactors.empty());

  CHECK(bg3.submit(make_intent(IntentType::Disengage, "fighter")).ok);
  MovePreview mp_safe = bg3.preview_move("fighter", GridPos{2, 4});
  CHECK(mp_safe.ok);
  CHECK(mp_safe.in_range);
  CHECK(!mp_safe.provokes_oa);

  DiceEngine dice_dash(12);
  Encounter dash_enc(dice_dash);
  dash_enc.load_from_data_root(data_root());
  dash_enc.start();
  force_turn(dash_enc, "fighter");
  dash_enc.find_actor("fighter")->position = GridPos{1, 1};
  dash_enc.find_actor("goblin-1")->position = GridPos{12, 10};
  MovePreview mp_dash = dash_enc.preview_move("fighter", GridPos{9, 1});
  CHECK(mp_dash.ok);
  CHECK(!mp_dash.in_range);
  CHECK(mp_dash.dash_reachable);
  CHECK(mp_dash.cost_feet == 40);

  AttackPreview ap_flat = bg3.preview_attack("fighter", "goblin-1", "");
  CHECK(ap_flat.ok);
  CHECK(ap_flat.in_range);
  CHECK(ap_flat.high_ground_bonus == 0);
  CHECK(ap_flat.hit_chance > 0 && ap_flat.hit_chance <= 100);
  CHECK(ap_flat.min_damage > 0 && ap_flat.max_damage >= ap_flat.min_damage);

  bg3.add_elevation_cells({{4, 4, 10}});
  AttackPreview ap_high = bg3.preview_attack("fighter", "goblin-1", "");
  CHECK(ap_high.ok);
  CHECK(ap_high.high_ground_bonus == 2);
  CHECK(ap_high.attack_bonus == ap_flat.attack_bonus + 2);
  CHECK(ap_high.hit_chance >= ap_flat.hit_chance);

  bg3.add_elevation_cells({{4, 4, 0}, {5, 4, 10}});
  AttackPreview ap_low = bg3.preview_attack("fighter", "goblin-1", "");
  CHECK(ap_low.ok);
  CHECK(ap_low.high_ground_bonus == -2);
  CHECK(ap_low.attack_bonus == ap_flat.attack_bonus - 2);

  // Line of sight + total cover enforcement.
  DiceEngine dice_los(13);
  Encounter los_enc(dice_los);
  los_enc.load_from_data_root(data_root());
  los_enc.start();
  force_turn(los_enc, "fighter");
  los_enc.find_actor("fighter")->position = GridPos{2, 4};
  los_enc.find_actor("goblin-1")->position = GridPos{6, 4};
  CHECK(los_enc.has_line_of_sight("fighter", "goblin-1"));
  los_enc.add_blocked_cells({{4, 4}, {4, 3}, {4, 5}});
  CHECK(!los_enc.has_line_of_sight("fighter", "goblin-1"));
  Intent blocked_atk = make_intent(IntentType::Attack, "fighter");
  blocked_atk.target_id = "goblin-1";
  blocked_atk.action_id = "Longbow";
  CHECK(!los_enc.submit(blocked_atk).ok);

  // Notice radius + LOS prevents distant enemies from starting combat on frame 1.
  DiceEngine dice_notice(14);
  Encounter notice_enc(dice_notice);
  notice_enc.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  notice_enc.start_exploration();
  CHECK(notice_enc.mode() == PlayMode::Exploration);
  CHECK(notice_enc.effective_notice_radius_feet() == 35);
  Actor* n_fighter = notice_enc.find_actor("fighter");
  Actor* n_goblin = nullptr;
  for (const Actor& a : notice_enc.actors()) {
    if (a.side == Side::Enemy) {
      n_goblin = notice_enc.find_actor(a.id);
      break;
    }
  }
  if (n_fighter != nullptr && n_goblin != nullptr) {
    // Move enemy 60 ft away (> 35 ft notice radius): should NOT notice.
    n_fighter->position = GridPos{1, 1};
    n_fighter->world = WorldPos{7.5f, 7.5f};
    n_goblin->position = GridPos{13, 1};
    n_goblin->world = WorldPos{67.5f, 7.5f};
    NoticeResult far_notice = notice_enc.notice_check(*n_goblin, *n_fighter);
    CHECK(!far_notice.noticed);
    // Move enemy 20 ft away (< 35 ft) with clear LOS: SHOULD notice.
    n_goblin->position = GridPos{5, 1};
    n_goblin->world = WorldPos{27.5f, 7.5f};
    NoticeResult near_notice = notice_enc.notice_check(*n_goblin, *n_fighter);
    CHECK(near_notice.noticed);
    // Place blocking wall between them: should NOT notice.
    notice_enc.add_blocked_cells({{3, 1}, {3, 0}, {3, 2}});
    NoticeResult walled_notice = notice_enc.notice_check(*n_goblin, *n_fighter);
    CHECK(!walled_notice.noticed);
    // Calling evaluate_notice with all enemies behind a wall must NOT pull them into combat.
    for (const Actor& a : notice_enc.actors()) {
      if (a.side == Side::Enemy) {
        Actor* e = notice_enc.find_actor(a.id);
        e->position = GridPos{13, 1};
        e->world = WorldPos{67.5f, 7.5f};
      }
    }
    CHECK(!notice_enc.evaluate_notice());
    CHECK(notice_enc.mode() == PlayMode::Exploration);
  }
}


namespace {

hexcore::GridMap wall_with_gap() {
  hexcore::GridMap map;
  map.width = 16;
  map.height = 12;
  map.blocked.assign(16 * 12, 0);
  map.difficult.assign(16 * 12, 0);
  map.elevation.assign(16 * 12, 0);
  for (int y = 0; y <= 8; ++y) {
    map.set_blocked(hexcore::GridPos{6, y}, true);
  }
  return map;
}

}  // namespace

void test_magic_missile_total_cover() {
  using namespace hexcore;
  DiceEngine dice(7);
  Encounter encounter(dice);
  encounter.load_from_data_root(data_root());
  encounter.start();
  encounter.apply_combat_grid(wall_with_gap());
  force_turn(encounter, "wizard");
  Actor* wizard = encounter.find_actor("wizard");
  Actor* goblin = encounter.find_actor("goblin-1");
  wizard->position = GridPos{4, 4};
  wizard->world = cell_center_feet(wizard->position);
  goblin->position = GridPos{8, 4};
  goblin->world = cell_center_feet(goblin->position);
  const int hp = goblin->hp;
  Intent missiles = make_intent(IntentType::CastSpell, "wizard");
  missiles.action_id = "srd51.magic_missile";
  missiles.target_id = "goblin-1";
  const IntentResult blocked = encounter.submit(missiles);
  CHECK(!blocked.ok);
  CHECK_EQ(encounter.find_actor("goblin-1")->hp, hp);

  // The same cast is legal when the target is seen through the gap.
  wizard->action_available = true;
  wizard->position = GridPos{6, 10};
  wizard->world = cell_center_feet(wizard->position);
  goblin->position = GridPos{8, 10};
  goblin->world = cell_center_feet(goblin->position);
  const int open_hp = goblin->hp;
  Intent open = make_intent(IntentType::CastSpell, "wizard");
  open.action_id = "srd51.magic_missile";
  open.target_id = "goblin-1";
  CHECK(encounter.submit(open).ok);
  CHECK(encounter.find_actor("goblin-1")->hp < open_hp);
}

void test_enemy_ai_paths_around_wall() {
  using namespace hexcore;
  DiceEngine dice(11);
  Encounter encounter(dice);
  encounter.load_from_data_root(data_root());
  encounter.start();
  encounter.apply_combat_grid(wall_with_gap());
  for (const char* id : {"fighter", "wizard", "cleric"}) {
    if (Actor* actor = encounter.find_actor(id)) {
      actor->position = GridPos{4, 4};
      actor->world = cell_center_feet(actor->position);
    }
  }
  Actor* goblin = encounter.find_actor("goblin-1");
  goblin->position = GridPos{8, 4};
  goblin->world = cell_center_feet(goblin->position);
  if (Actor* other = encounter.find_actor("goblin-2")) {
    other->hp = 0;
  }
  force_turn(encounter, "goblin-1");
  const GridPos before = encounter.find_actor("goblin-1")->position;
  CHECK(encounter.run_ai_if_needed());
  for (int round = 0; round < 8; ++round) {
    for (int step = 0; step < 16; ++step) {
      const Actor* cur = encounter.current_actor();
      if (!cur) break;
      if (cur->id == "goblin-1") break;
      if (!encounter.run_ai_if_needed()) {
        encounter.submit(make_intent(IntentType::EndTurn, cur->id));
      }
    }
    if (encounter.current_actor() && encounter.current_actor()->id == "goblin-1") encounter.run_ai_if_needed();
    const Actor* g = encounter.find_actor("goblin-1");
    if (encounter.current_actor() && encounter.current_actor()->id == "goblin-1") {
      encounter.submit(make_intent(IntentType::EndTurn, "goblin-1"));
    }
  }
  const GridPos after = encounter.find_actor("goblin-1")->position;
  CHECK(after != before);
  // The party is west of the wall, so reaching them means crossing to x < 6.
  CHECK(after.x < 6);
}


void test_throw_action() {
  using namespace hexcore;
  DiceEngine dice(5);
  Encounter encounter(dice);
  encounter.load_from_data_root(data_root());
  encounter.start();
  force_turn(encounter, "wizard");
  Actor* wizard = encounter.find_actor("wizard");
  Actor* goblin = encounter.find_actor("goblin-1");
  wizard->position = GridPos{4, 4};
  wizard->world = cell_center_feet(wizard->position);
  goblin->position = GridPos{6, 4};
  goblin->world = cell_center_feet(goblin->position);
  const ItemStack* dagger = find_stack_by_item(wizard->inventory, "dagger");
  CHECK(dagger != nullptr);
  const std::string dagger_instance = dagger == nullptr ? std::string() : dagger->instance_id;
  const std::size_t drops_before = encounter.drops().size();

  Intent toss = make_intent(IntentType::Throw, "wizard");
  toss.target_id = "goblin-1";
  toss.item_instance = dagger_instance;
  const AttackPreview preview = encounter.preview_throw("wizard", "goblin-1", dagger_instance);
  CHECK(preview.ok);
  CHECK(preview.in_range);
  CHECK(encounter.submit(toss).ok);
  CHECK(find_stack_by_item(encounter.find_actor("wizard")->inventory, "dagger") == nullptr);
  CHECK(encounter.drops().size() == drops_before + 1);
  bool landed = false;
  for (const WorldDrop& drop : encounter.drops()) {
    for (const ItemStack& item : drop.items) {
      if (item.item_id == "dagger") {
        landed = true;
      }
    }
  }
  CHECK(landed);

  // Beyond long range is invalid, and the item stays in the pack.
  DiceEngine dice_far(5);
  Encounter far(dice_far);
  far.load_from_data_root(data_root());
  far.start();
  force_turn(far, "wizard");
  Actor* far_wizard = far.find_actor("wizard");
  Actor* far_goblin = far.find_actor("goblin-1");
  far_wizard->position = GridPos{1, 1};
  far_wizard->world = cell_center_feet(far_wizard->position);
  far_goblin->position = GridPos{15, 11};
  far_goblin->world = cell_center_feet(far_goblin->position);
  const ItemStack* far_dagger = find_stack_by_item(far_wizard->inventory, "dagger");
  Intent far_toss = make_intent(IntentType::Throw, "wizard");
  far_toss.target_id = "goblin-1";
  far_toss.item_instance = far_dagger == nullptr ? std::string() : far_dagger->instance_id;
  CHECK(!far.submit(far_toss).ok);
  CHECK(find_stack_by_item(far.find_actor("wizard")->inventory, "dagger") != nullptr);

  DiceEngine dice_obj(8);
  Encounter improvised(dice_obj);
  improvised.load_from_data_root(data_root());
  improvised.start();
  force_turn(improvised, "wizard");
  Actor* thrower = improvised.find_actor("wizard");
  Actor* victim = improvised.find_actor("goblin-1");
  thrower->position = GridPos{4, 4};
  thrower->world = cell_center_feet(thrower->position);
  victim->position = GridPos{6, 4};
  victim->world = cell_center_feet(victim->position);
  add_item(thrower->inventory, improvised.items(), "holy_water", 1);
  const ItemStack* water = find_stack_by_item(thrower->inventory, "holy_water");
  CHECK(water != nullptr);
  Intent flask = make_intent(IntentType::Throw, "wizard");
  flask.target_id = "goblin-1";
  flask.item_instance = water == nullptr ? std::string() : water->instance_id;
  const AttackPreview flask_preview = improvised.preview_throw("wizard", "goblin-1", flask.item_instance);
  CHECK(flask_preview.ok);
  CHECK(improvised.submit(flask).ok);
  CHECK(find_stack_by_item(improvised.find_actor("wizard")->inventory, "holy_water") == nullptr);
  bool flask_landed = false;
  for (const WorldDrop& drop : improvised.drops()) {
    for (const ItemStack& item : drop.items) {
      if (item.item_id == "holy_water") {
        flask_landed = true;
      }
    }
  }
  CHECK(flask_landed);
}

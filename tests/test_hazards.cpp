// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"

#include <string>
#include <vector>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

bool log_contains(const hexcore::Encounter& encounter, const std::string& needle) {
  for (const hexcore::CombatLogLine& line : encounter.combat_log()) {
    if (line.text.find(needle) != std::string::npos) {
      return true;
    }
  }
  return false;
}

int log_index(const hexcore::Encounter& encounter, const std::string& needle) {
  const auto& log = encounter.combat_log();
  for (int i = 0; i < static_cast<int>(log.size()); ++i) {
    if (log[static_cast<std::size_t>(i)].text.find(needle) != std::string::npos) {
      return i;
    }
  }
  return -1;
}

bool all_initiative_below_twenty(const hexcore::Encounter& encounter) {
  for (const std::string& id : encounter.turn_order()) {
    if (encounter.initiative_of(id) >= 20) {
      return false;
    }
  }
  return !encounter.turn_order().empty();
}

void place_party_in_room(hexcore::CampaignSession& session, const std::string& room,
                         hexcore::GridPos cell) {
  hexcore::CampaignSave save = session.capture_save();
  save.current_room = room;
  session.apply_save(save);
  for (const hexcore::Actor& member : session.encounter().party_members()) {
    session.encounter().set_world_for_test(
        member.id, hexcore::WorldPos{static_cast<float>(cell.x) * 5.0f + 2.5f,
                                     static_cast<float>(cell.y) * 5.0f + 2.5f});
  }
}

}  // namespace

void test_hazards() {
  using namespace hexcore;
  const std::string root = HEXCORE_SOURCE_DIR;

  const Creature steward = load_creature_file(
      root + "/tests/fixtures/briarwatch_manor/creatures/briar_steward.yaml",
      root + "/schemas/v1/creature.schema.yaml");
  CHECK_EQ(steward.legendary.count, 2);
  CHECK(steward.legendary.options.size() >= 3u);
  CHECK_EQ(steward.legendary_resistance, 3);
  CHECK_EQ(steward.attacks.front().bonus, 5);
  CHECK_EQ(steward.attacks.front().damage, "1d10+3");

  const std::uint64_t trap_seed = 21;
  DiceEngine dice(trap_seed);
  Encounter gallery(dice);
  gallery.load_from_data_root(root + "/data", "srd51/encounters/manor_west_gallery.yaml");
  gallery.start_exploration();
  gallery.setup_single_player("player-1", "fighter");
  CHECK(!gallery.traps().empty());
  Actor* fighter = gallery.find_actor("fighter");
  CHECK(fighter != nullptr);
  fighter->position = GridPos{7, 4};
  sync_world_from_grid(*fighter);
  const int hp_before = fighter->hp;
  gallery.advance_exploration(0.05);
  CHECK(gallery.traps().front().triggered);
  const bool save_ok = log_contains(gallery, "Dexterity save vs DC 12") &&
                       log_contains(gallery, "success");
  const bool save_fail = log_contains(gallery, "failure");
  CHECK(save_ok || save_fail);
  if (save_fail) {
    CHECK(fighter->hp < hp_before);
    CHECK(hp_before - fighter->hp >= 2);
    CHECK(hp_before - fighter->hp <= 12);
    CHECK(has_condition(fighter->conditions, Condition::Prone));
  } else {
    CHECK_EQ(fighter->hp, hp_before);
    CHECK(!has_condition(fighter->conditions, Condition::Prone));
  }
  DiceEngine dice_again(trap_seed);
  Encounter gallery_again(dice_again);
  gallery_again.load_from_data_root(root + "/data", "srd51/encounters/manor_west_gallery.yaml");
  gallery_again.start_exploration();
  gallery_again.setup_single_player("player-1", "fighter");
  Actor* fighter_again = gallery_again.find_actor("fighter");
  fighter_again->position = GridPos{7, 4};
  sync_world_from_grid(*fighter_again);
  gallery_again.advance_exploration(0.05);
  CHECK_EQ(fighter_again->hp, fighter->hp);
  CHECK_EQ(has_condition(fighter_again->conditions, Condition::Prone),
           has_condition(fighter->conditions, Condition::Prone));

  bool saw_disarm_success = false;
  bool saw_disarm_fail = false;
  for (std::uint64_t seed = 1; seed < 80 && (!saw_disarm_success || !saw_disarm_fail); ++seed) {
    DiceEngine dice_search(seed);
    Encounter search_room(dice_search);
    search_room.load_from_data_root(root + "/data", "srd51/encounters/manor_west_gallery.yaml");
    search_room.start_exploration();
    search_room.setup_single_player("player-1", "cleric");
    Actor* cleric = search_room.find_actor("cleric");
    CHECK(cleric != nullptr);
    cleric->position = GridPos{7, 5};
    sync_world_from_grid(*cleric);
    Intent search;
    search.type = IntentType::Search;
    search.actor_id = "cleric";
    for (int i = 0; i < 8 && !search_room.traps().front().detected; ++i) {
      CHECK(search_room.submit(search).ok);
    }
    if (!search_room.traps().front().detected) {
      continue;
    }
    Intent disarm;
    disarm.type = IntentType::DisarmTrap;
    disarm.actor_id = "cleric";
    disarm.target_id = "gallery-pit";
    CHECK(search_room.submit(disarm).ok);
    CHECK(log_contains(search_room, "vs DC 12"));
    if (search_room.traps().front().disarmed) {
      saw_disarm_success = true;
      CHECK(!search_room.traps().front().triggered);
    } else {
      saw_disarm_fail = true;
      CHECK(!search_room.traps().front().disarmed);
      CHECK(!search_room.traps().front().triggered);
    }
  }
  CHECK(saw_disarm_success);
  CHECK(saw_disarm_fail);

  DiceEngine dice_passive(3);
  Encounter chapel_passive(dice_passive);
  CampaignSession passive_session(dice_passive, chapel_passive);
  passive_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  bool hidden_found = false;
  for (const CampaignDoor& door : passive_session.campaign().doors) {
    if (door.id == "chapel_to_crypt") {
      hidden_found = door.hidden;
      CHECK_EQ(door.perception_dc, 13);
      CHECK_EQ(door.name, "Hidden Crypt Door");
    }
  }
  CHECK(hidden_found);
  CHECK(passive_session.door_states().at("chapel_to_crypt").revealed == false);
  place_party_in_room(passive_session, "chapel", GridPos{8, 1});
  Actor* passive_cleric = passive_session.encounter().find_actor("cleric");
  CHECK(passive_cleric != nullptr);
  CHECK(passive_cleric->passive_perception >= 13);
  passive_session.advance_exploration(0.05);
  CHECK(passive_session.door_states().at("chapel_to_crypt").revealed);
  CHECK(log_contains(passive_session.encounter(), "Hidden door found: Hidden Crypt Door"));

  DiceEngine dice_search_door(9);
  Encounter chapel_search(dice_search_door);
  CampaignSession search_session(dice_search_door, chapel_search);
  search_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  place_party_in_room(search_session, "chapel", GridPos{8, 1});
  Actor* search_cleric = search_session.encounter().find_actor("cleric");
  Actor* search_fighter = search_session.encounter().find_actor("fighter");
  Actor* search_wizard = search_session.encounter().find_actor("wizard");
  CHECK(search_cleric != nullptr && search_fighter != nullptr && search_wizard != nullptr);
  search_session.encounter().set_hp_for_test("cleric", 0);
  search_cleric->passive_perception = 0;
  CHECK(!search_session.door_states().at("chapel_to_crypt").revealed);
  search_session.advance_exploration(0.05);
  CHECK(!search_session.door_states().at("chapel_to_crypt").revealed);
  Intent door_search;
  door_search.type = IntentType::Search;
  door_search.actor_id = "fighter";
  bool door_revealed = false;
  for (int i = 0; i < 20 && !door_revealed; ++i) {
    CHECK(search_session.submit(door_search).ok);
    door_revealed = search_session.door_states().at("chapel_to_crypt").revealed;
  }
  CHECK(door_revealed);
  CHECK(log_contains(search_session.encounter(), "Perception check:"));
  CHECK(log_contains(search_session.encounter(), "vs DC 13"));
  CHECK(log_contains(search_session.encounter(), "Hidden door found: Hidden Crypt Door"));
  CHECK(!log_contains(search_session.encounter(), "chapel_to_crypt"));

  DiceEngine mid_dice(11);
  Encounter mid_sanctum(mid_dice);
  mid_sanctum.load_from_data_root(root + "/data", "srd51/encounters/manor_sanctum.yaml");
  mid_sanctum.start();
  mid_sanctum.set_prompt_reactions(false);
  Actor* mid_boss = mid_sanctum.find_actor("steward");
  CHECK(mid_boss != nullptr);
  CHECK_EQ(mid_boss->legendary_max, 2);
  CHECK_EQ(mid_boss->legendary_remaining, 2);
  CHECK_EQ(mid_boss->legendary_resistance_remaining, 3);
  const Actor* mid_current = mid_sanctum.current_actor();
  CHECK(mid_current != nullptr);
  if (mid_current->id != "steward") {
    Intent legendary;
    legendary.type = IntentType::LegendaryAction;
    legendary.actor_id = "steward";
    legendary.action_id = "Grave Strike";
    CHECK(!mid_sanctum.submit(legendary).ok);
    CHECK_EQ(mid_sanctum.legendary_remaining_of("steward"), 2);
  }

  DiceEngine boss_dice(11);
  Encounter sanctum(boss_dice);
  sanctum.load_from_data_root(root + "/data", "srd51/encounters/manor_sanctum.yaml");
  sanctum.start();
  sanctum.set_prompt_reactions(false);
  Actor* boss = sanctum.find_actor("steward");
  CHECK(boss != nullptr);
  int guard = 0;
  bool saw_legendary = false;
  bool saw_reset = false;
  bool spent_before_reset = false;
  while (!sanctum.finished() && guard < 60) {
    CHECK(boss->legendary_remaining <= boss->legendary_max);
    const Actor* current = sanctum.current_actor();
    if (current != nullptr && current->id == "steward") {
      CHECK_EQ(boss->legendary_remaining, boss->legendary_max);
      if (spent_before_reset) {
        saw_reset = true;
      }
    }
    if (current != nullptr && current->side == Side::Party) {
      Intent end;
      end.type = IntentType::EndTurn;
      end.actor_id = current->id;
      sanctum.submit(end);
    } else {
      sanctum.run_ai_if_needed();
    }
    if (boss->legendary_remaining < boss->legendary_max) {
      spent_before_reset = true;
    }
    if (log_contains(sanctum, "legendary action")) {
      saw_legendary = true;
    }
    ++guard;
  }
  CHECK(saw_legendary);
  CHECK(saw_reset);

  std::uint64_t low_seed = 0;
  std::uint64_t high_seed = 0;
  for (std::uint64_t seed = 1; seed < 400 && (low_seed == 0 || high_seed == 0); ++seed) {
    DiceEngine probe(seed);
    Encounter room(probe);
    room.load_from_data_root(root + "/data", "srd51/encounters/manor_sanctum.yaml");
    room.start();
    if (all_initiative_below_twenty(room)) {
      if (low_seed == 0) {
        low_seed = seed;
      }
    } else if (high_seed == 0) {
      high_seed = seed;
    }
  }
  CHECK(low_seed != 0);
  CHECK(high_seed != 0);

  DiceEngine low_dice(low_seed);
  Encounter low_lair(low_dice);
  low_lair.load_from_data_root(root + "/data", "srd51/encounters/manor_sanctum.yaml");
  low_lair.start();
  CHECK(all_initiative_below_twenty(low_lair));
  CHECK(low_lair.lair_used_this_round());
  const int lair_at = log_index(low_lair, "Lair action:");
  const int first_turn = log_index(low_lair, "Round 1:");
  CHECK(lair_at >= 0);
  CHECK(first_turn >= 0);
  CHECK(lair_at < first_turn);

  DiceEngine high_dice(high_seed);
  Encounter high_lair(high_dice);
  high_lair.load_from_data_root(root + "/data", "srd51/encounters/manor_sanctum.yaml");
  high_lair.start();
  CHECK(!all_initiative_below_twenty(high_lair));
  const Actor* first = high_lair.current_actor();
  CHECK(first != nullptr);
  if (high_lair.initiative_of(first->id) >= 20) {
    CHECK(!high_lair.lair_used_this_round());
  }
  int lair_guard = 0;
  while (!high_lair.lair_used_this_round() && !high_lair.finished() && lair_guard < 20) {
    const Actor* current = high_lair.current_actor();
    if (current != nullptr && current->side == Side::Party) {
      Intent end;
      end.type = IntentType::EndTurn;
      end.actor_id = current->id;
      high_lair.submit(end);
    } else {
      high_lair.run_ai_if_needed();
    }
    ++lair_guard;
  }
  CHECK(high_lair.lair_used_this_round());
  CHECK(log_contains(high_lair, "initiative count 20"));

  DiceEngine ending_dice(5);
  Encounter ending_room(ending_dice);
  CampaignSession ending_session(ending_dice, ending_room);
  ending_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK(!ending_session.ending_complete());
  place_party_in_room(ending_session, "sanctum", GridPos{14, 6});
  ending_session.encounter().set_hp_for_test("steward", 0);
  ending_session.advance_exploration(0.05);
  CHECK(ending_session.ending_complete());
  CHECK_EQ(ending_session.ending_outcome(), "victory");
}

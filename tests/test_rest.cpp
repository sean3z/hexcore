// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/session.hpp"
#include "hexcore/vision.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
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

void finish_short_rest(hexcore::Encounter& encounter) {
  for (const hexcore::Actor& member : encounter.party_members()) {
    hexcore::Intent dice = intent(hexcore::IntentType::RestHitDice, member.id);
    dice.hit_dice = 0;
    encounter.submit(dice);
  }
}

}  // namespace

void test_rest() {
  using namespace hexcore;

  DiceEngine dice(3);
  Encounter rest(dice);
  rest.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  rest.start_exploration();
  CHECK_EQ(rest.rest_permission(), "short");
  CHECK(!rest.submit(intent(IntentType::LongRest, "fighter")).ok);

  rest.find_actor("fighter")->hp = 8;
  rest.find_actor("fighter")->hit_dice_remaining = 2;
  CHECK(rest.submit(intent(IntentType::ShortRest, "fighter")).ok);
  CHECK(rest.rest().active);
  CHECK_EQ(rest.rest().phase, "hit_dice");
  Intent spend = intent(IntentType::RestHitDice, "fighter");
  spend.hit_dice = 1;
  CHECK(rest.submit(spend).ok);
  CHECK(rest.rest().active);
  for (const Actor& member : rest.party_members()) {
    if (member.id == "fighter") {
      continue;
    }
    Intent dice_intent = intent(IntentType::RestHitDice, member.id);
    dice_intent.hit_dice = 0;
    CHECK(rest.submit(dice_intent).ok);
  }
  CHECK(!rest.rest().active);
  CHECK(rest.find_actor("fighter")->hp > 8);
  CHECK_EQ(rest.find_actor("fighter")->hit_dice_remaining, 1);

  rest.set_rest_permission_for_test("none");
  CHECK(!rest.submit(intent(IntentType::ShortRest, "fighter")).ok);

  rest.set_rest_permission_for_test("long");
  rest.find_actor("fighter")->hp = 0;
  CHECK(!rest.submit(intent(IntentType::LongRest, "fighter")).ok);
  rest.find_actor("fighter")->hp = 8;
  CHECK(rest.submit(intent(IntentType::LongRest, "fighter")).ok);
  CHECK_EQ(rest.find_actor("fighter")->hp, rest.find_actor("fighter")->max_hp);
  CHECK(!rest.submit(intent(IntentType::LongRest, "fighter")).ok);

  Encounter coop(dice);
  coop.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  coop.start_exploration();
  coop.set_connected_players({"player-1", "player-2"}, "player-1");
  Intent propose = intent(IntentType::ShortRest, "fighter");
  propose.player_id = "player-1";
  CHECK(coop.submit(propose).ok);
  CHECK(coop.rest().active);
  CHECK_EQ(coop.rest().phase, "ready");
  Intent decline = intent(IntentType::RestDecline, "wizard");
  decline.player_id = "player-2";
  CHECK(coop.submit(decline).ok);
  CHECK(!coop.rest().active);

  CHECK(coop.submit(propose).ok);
  Intent ready = intent(IntentType::RestReady, "wizard");
  ready.player_id = "player-2";
  CHECK(coop.submit(ready).ok);
  CHECK_EQ(coop.rest().phase, "hit_dice");
  finish_short_rest(coop);
  CHECK(!coop.rest().active);

  CHECK(coop.submit(propose).ok);
  Intent cancel = intent(IntentType::RestCancel, "fighter");
  cancel.player_id = "player-2";
  CHECK(!coop.submit(cancel).ok);
  cancel.player_id = "player-1";
  CHECK(coop.submit(cancel).ok);
  CHECK(!coop.rest().active);
}

void test_rest_clock() {
  using namespace hexcore;

  DiceEngine dice(5);
  Encounter rest(dice);
  rest.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  rest.start_exploration();
  rest.set_rest_permission_for_test("long");
  CHECK_EQ(rest.hours_since_long_rest(), 24);
  CHECK(rest.submit(intent(IntentType::LongRest, "fighter")).ok);
  // A long rest takes 8 hours, counted from its start.
  CHECK_EQ(rest.hours_since_long_rest(), 8);
  CHECK(!rest.submit(intent(IntentType::LongRest, "fighter")).ok);

  rest.advance_time(15);
  CHECK_EQ(rest.hours_since_long_rest(), 23);
  CHECK(!rest.submit(intent(IntentType::LongRest, "fighter")).ok);
  rest.advance_time(0);
  rest.advance_time(-3);
  CHECK_EQ(rest.hours_since_long_rest(), 23);
  rest.advance_time(1);
  CHECK_EQ(rest.hours_since_long_rest(), 24);
  CHECK(rest.submit(intent(IntentType::LongRest, "fighter")).ok);
  CHECK_EQ(rest.hours_since_long_rest(), 8);

  // A campaign door with travel_hours advances the same clock on transition.
  // Earlier tests leave the briarwatch_manor pack mounted, so start from the
  // mounted data root the way test_campaign does, with a campaign copy that
  // sets travel_hours on the entry hall door.
  const std::string root = HEXCORE_SOURCE_DIR;
  {
    DiceEngine warm_dice(11);
    Encounter warm(warm_dice);
    CampaignSession warmup(warm_dice, warm);
    warmup.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  }
  const std::string mounted = hexcore::active_mount().data_root;
  CHECK(!mounted.empty());
  const std::filesystem::path source =
      std::filesystem::path(mounted) / "srd51" / "campaigns" / "briarwatch_manor.yaml";
  std::ifstream in(source);
  std::stringstream buffer;
  buffer << in.rdbuf();
  in.close();
  std::string text = buffer.str();
  const std::string door = "to_entry: from_hall\n";
  const std::size_t at = text.find(door);
  CHECK(at != std::string::npos);
  text.insert(at + door.size(), "    travel_hours: 16\n");
  const std::string old_id = "id: hexcore.campaign.briarwatch_manor\n";
  CHECK(text.find(old_id) != std::string::npos);
  text.replace(text.find(old_id), old_id.size(), "id: hexcore.campaign.rest_clock_travel\n");
  const std::filesystem::path copy =
      std::filesystem::path(mounted) / "srd51" / "campaigns" / "rest_clock_travel.yaml";
  std::ofstream out(copy);
  out << text;
  out.close();

  DiceEngine travel_dice(11);
  Encounter travel(travel_dice);
  CampaignSession session(travel_dice, travel);
  session.start(mounted, "srd51/campaigns/rest_clock_travel.yaml");
  travel.set_hours_since_long_rest(8);
  Intent walk;
  walk.type = IntentType::ExploreMove;
  walk.actor_id = "fighter";
  walk.player_id = "player-1";
  walk.world_destination = true;
  walk.dest_x_feet = 2.5f;
  walk.dest_y_feet = 32.5f;
  CHECK(session.submit(walk).ok);
  for (int i = 0; i < 40 && session.current_room() == "entry_hall"; ++i) {
    session.advance_exploration(0.35f);
  }
  CHECK_EQ(session.current_room(), "dining_hall");
  CHECK_EQ(travel.hours_since_long_rest(), 24);
  std::filesystem::remove(copy);

}

void test_rest_interrupt_spawns_near_party() {
  using namespace hexcore;

  // The interrupt encounter is authored for a 16x12 map, but the party rests on
  // a 52x36 region. Its wolves must appear near the resting party and inside
  // the combat zone, and a distant pack must not be pulled into initiative.
  DiceEngine dice(3);
  Encounter rest(dice);
  rest.load_from_data_root(data_root(), "srd51/encounters/rest_interrupt_host.yaml");
  rest.start_exploration();
  RestInterrupt interrupt;
  interrupt.encounter = "srd51/encounters/rest_interrupt_pack.yaml";
  interrupt.chance = 100;
  rest.apply_rest_overlay("long", interrupt);
  CHECK(rest.submit(intent(IntentType::LongRest, "fighter")).ok);
  CHECK(rest.mode() == PlayMode::Combat);

  float px = 0.0f;
  float py = 0.0f;
  int n = 0;
  for (const Actor& member : rest.party_members()) {
    px += member.world.x;
    py += member.world.y;
    ++n;
  }
  CHECK(n > 0);
  px /= static_cast<float>(std::max(1, n));
  py /= static_cast<float>(std::max(1, n));
  for (const char* id : {"camp-wolf-1", "camp-wolf-2"}) {
    const Actor* wolf = rest.find_actor(id);
    CHECK(wolf != nullptr);
    if (wolf == nullptr) {
      continue;
    }
    CHECK(wolf->in_combat);
    CHECK(rest.party_can_see_actor(*wolf));
    CHECK(distance_feet(wolf->world, WorldPos{px, py}) <=
          static_cast<float>(rest.join_radius_feet()) + 0.01f);
    bool in_order = false;
    for (const std::string& turn : rest.turn_order()) {
      in_order = in_order || turn == id;
    }
    CHECK(in_order);
  }
  const Actor* far = rest.find_actor("far-wolf");
  CHECK(far != nullptr);
  if (far != nullptr) {
    CHECK(!far->in_combat);
  }
}

void test_door_return_to_origin() {
  using namespace hexcore;
  const std::string root = HEXCORE_SOURCE_DIR;
  {
    DiceEngine dice(11);
    Encounter encounter(dice);
    CampaignSession warmup(dice, encounter);
    warmup.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  }
  const std::filesystem::path mounted = active_mount().data_root;
  std::ifstream in(mounted / "srd51/campaigns/briarwatch_manor.yaml");
  std::stringstream buffer;
  buffer << in.rdbuf();
  std::string text = buffer.str();
  const auto begin = text.find("doors:");
  const auto end = text.find("ending:");
  CHECK(begin != std::string::npos && end != std::string::npos);
  if (begin == std::string::npos || end == std::string::npos) return;
  const std::string doors = R"YAML(doors:
  - id: village_enter
    from_room: entry_hall
    to_room: dining_hall
    to_entry: from_hall
    closed: false
    locked: false
    cells: [[2, 2]]
    return_entry: from_dining
  - id: vale_enter
    from_room: west_gallery
    to_room: dining_hall
    to_entry: from_gallery
    closed: false
    locked: false
    cells: [[15, 6]]
  - id: up
    from_room: dining_hall
    to_room: servants_hall
    to_entry: from_gallery
    closed: false
    locked: false
    cells: [[3, 3]]
  - id: down
    from_room: servants_hall
    to_room: dining_hall
    to_entry: from_hall
    closed: false
    locked: false
    cells: [[3, 3]]
  - id: leave
    from_room: dining_hall
    to_room: entry_hall
    to_entry: west_stairs
    closed: false
    locked: false
    cells: [[4, 4]]
    return_to_origin: true
)YAML";
  text.replace(begin, end - begin, doors);
  const std::string old_id = "hexcore.campaign.briarwatch_manor";
  text.replace(text.find(old_id), old_id.size(), "hexcore.campaign.return_origin");
  // Use a peaceful encounter in every room so this check only exercises travel.
  for (const char* room : {"entry_hall", "dining_hall", "west_gallery", "servants_hall"}) {
    const std::string from = std::string("encounter: srd51/encounters/manor_") + room + ".yaml";
    const auto pos = text.find(from);
    CHECK(pos != std::string::npos);
    if (pos != std::string::npos) text.replace(pos, from.size(), "encounter: srd51/encounters/manor_chapel.yaml");
  }
  const auto copy = mounted / "srd51/campaigns/return_origin.yaml";
  {
    std::ofstream out(copy);
    out << text;
  }

  DiceEngine dice(11);
  Encounter encounter(dice);
  CampaignSession session(dice, encounter);
  session.start(mounted.string(), "srd51/campaigns/return_origin.yaml");
  std::filesystem::remove(copy);
  auto initial = session.capture_save();
  for (const auto& room : session.campaign().rooms) initial.cleared_encounters.push_back(room.id);
  auto start_in = [&](const std::string& room) {
    initial.current_room = room;
    session.apply_save(initial);
  };
  auto take = [&](const std::string& id, const std::string& expected) {
    for (const auto& door : session.campaign().doors) {
      if (door.id != id) continue;
      CHECK_EQ(session.current_room(), door.from_room);
      Actor* leader = encounter.find_actor(encounter.leader_id());
      CHECK(leader != nullptr);
      if (leader != nullptr) {
        leader->position = GridPos{door.cells.front().first, door.cells.front().second};
        leader->world = cell_center_feet(leader->position);
      }
      session.advance_exploration(1.1f);
      CHECK_EQ(session.current_room(), expected);
      return;
    }
    CHECK(false);
  };
  auto at = [&](int x, int y) {
    const Actor* leader = encounter.find_actor(encounter.leader_id());
    CHECK(leader != nullptr);
    if (leader != nullptr) {
      CHECK_EQ(leader->position.x, x);
      CHECK_EQ(leader->position.y, y);
    }
  };

  start_in("entry_hall");
  take("village_enter", "dining_hall");
  CHECK_EQ(session.travel_origin().room, std::string("entry_hall"));
  CHECK_EQ(session.travel_origin().door, std::string("village_enter"));
  take("leave", "entry_hall");
  at(1, 6);

  start_in("west_gallery");
  take("vale_enter", "dining_hall");
  take("up", "servants_hall");
  take("down", "dining_hall");
  CHECK_EQ(session.travel_origin().room, std::string("west_gallery"));
  CHECK_EQ(session.travel_origin().door, std::string("vale_enter"));
  const auto saved = campaign_save_to_json(session.capture_save());
  session.apply_save(campaign_save_from_json(saved));
  CHECK_EQ(session.travel_origin().door, std::string("vale_enter"));
  const auto legacy_base = campaign_save_from_json(saved);
  take("leave", "west_gallery");
  at(14, 6);

  auto legacy = legacy_base;
  legacy.travel_origin = {};
  const auto legacy_json = campaign_save_to_json(legacy);
  CHECK(legacy_json.find("travel_origin") == std::string::npos);
  session.apply_save(campaign_save_from_json(saved));
  session.apply_save(campaign_save_from_json(legacy_json));
  CHECK(session.travel_origin().room.empty());
  take("up", "servants_hall");
  take("down", "dining_hall");
  take("leave", "entry_hall");
  at(1, 6);
}

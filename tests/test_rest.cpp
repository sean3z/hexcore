// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/session.hpp"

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

// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/session.hpp"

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

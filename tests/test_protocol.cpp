// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/protocol.hpp"

#include <string>

void test_protocol() {
  using namespace hexcore;

  Intent intent;
  intent.type = IntentType::ExploreMove;
  intent.actor_id = "fighter";
  intent.player_id = "player-1";
  intent.world_destination = true;
  intent.dest_x_feet = 22.5f;
  intent.dest_y_feet = 12.5f;
  intent.missile_targets = {"goblin-1", "goblin-2"};
  const auto intent_bytes = encode_intent_payload(intent);
  const Intent decoded_intent = decode_intent_payload(intent_bytes);
  CHECK_EQ(decoded_intent.actor_id, "fighter");
  CHECK_EQ(decoded_intent.player_id, "player-1");
  CHECK(decoded_intent.world_destination);
  CHECK_EQ(decoded_intent.missile_targets.size(), 2u);
  CHECK(decoded_intent.dest_x_feet > 22.0f);

  NetMessage hello;
  hello.type = MsgType::Hello;
  hello.hello.display_name = "Ada";
  hello.hello.rejoin_token = "token-1";
  const auto hello_bytes = encode_message(hello);
  const NetMessage hello_back = decode_message(hello_bytes);
  CHECK(hello_back.type == MsgType::Hello);
  CHECK_EQ(hello_back.hello.display_name, "Ada");
  CHECK_EQ(hello_back.hello.rejoin_token, "token-1");
  CHECK_EQ(hello_back.hello.protocol_version, kProtocolVersion);
  CHECK_EQ(kProtocolVersion, 10);
  CHECK_EQ(hello_back.hello.game_version, std::string(kGameVersion));

  NetMessage welcome;
  welcome.type = MsgType::Welcome;
  welcome.welcome.player_id = "player-2";
  welcome.welcome.slot = 1;
  welcome.welcome.rejoin_token = "rejoin-2";
  welcome.welcome.max_players = 6;
  const NetMessage welcome_back = decode_message(encode_message(welcome));
  CHECK_EQ(welcome_back.welcome.player_id, "player-2");
  CHECK_EQ(welcome_back.welcome.slot, 1);
  CHECK_EQ(welcome_back.welcome.max_players, 6);

  NetMessage snap;
  snap.type = MsgType::Snapshot;
  snap.snapshot.tick = 9;
  snap.snapshot.mode = "exploration";
  snap.snapshot.current = "fighter";
  ViewActor actor;
  actor.id = "fighter";
  actor.name = "Fighter";
  actor.side = "party";
  actor.hp = 28;
  actor.world_x_feet = 12.5f;
  actor.conditions = {"prone"};
  actor.model = "res://assets/kaykit/adventurers/Knight.glb";
  actor.model_scale = 0.5f;
  actor.model_keep = {"1H_Sword"};
  actor.class_name = "fighter";
  actor.features = {"second_wind", "action_surge"};
  snap.snapshot.actors.push_back(actor);
  ViewFogCell fog;
  fog.x = 2;
  fog.y = 3;
  fog.state = "visible";
  snap.snapshot.fog.push_back(fog);
  ViewCell blocked;
  blocked.x = 6;
  blocked.y = 4;
  snap.snapshot.blocked.push_back(blocked);
  ViewLight light;
  light.id = "torch-west-1";
  light.kind = "torch";
  snap.snapshot.lights.push_back(light);
  snap.snapshot.map_scene = "res://maps/sample_exploration.tscn";
  snap.snapshot.xp_share = 16;
  snap.snapshot.xp_ready = true;
  snap.snapshot.log.push_back("Exploration begins");
  ViewDice dice;
  dice.sequence = 1;
  dice.notation = "1d20+5";
  dice.total = 18;
  dice.faces = {13};
  snap.snapshot.dice.push_back(dice);
  LobbySlot slot;
  slot.slot = 0;
  slot.player_id = "player-1";
  slot.claimed = {"fighter"};
  snap.snapshot.lobby.slots.push_back(slot);
  const NetMessage snap_back = decode_message(encode_message(snap));
  CHECK(snap_back.type == MsgType::Snapshot);
  CHECK_EQ(snap_back.snapshot.tick, 9u);
  CHECK_EQ(snap_back.snapshot.actors.size(), 1u);
  CHECK_EQ(snap_back.snapshot.actors[0].hp, 28);
  CHECK_EQ(snap_back.snapshot.actors[0].model, "res://assets/kaykit/adventurers/Knight.glb");
  CHECK_EQ(snap_back.snapshot.actors[0].model_keep.size(), 1u);
  CHECK_EQ(snap_back.snapshot.actors[0].class_name, "fighter");
  CHECK_EQ(snap_back.snapshot.actors[0].features.size(), 2u);
  CHECK_EQ(snap_back.snapshot.fog[0].state, "visible");
  CHECK_EQ(snap_back.snapshot.blocked[0].x, 6);
  CHECK_EQ(snap_back.snapshot.lights[0].id, "torch-west-1");
  CHECK_EQ(snap_back.snapshot.map_scene, "res://maps/sample_exploration.tscn");
  CHECK_EQ(snap_back.snapshot.xp_share, 16);
  CHECK(snap_back.snapshot.xp_ready);
  CHECK_EQ(snap_back.snapshot.log[0], "Exploration begins");
  CHECK_EQ(snap_back.snapshot.dice[0].total, 18);
  CHECK_EQ(snap_back.snapshot.lobby.slots[0].claimed[0], "fighter");
  ViewQuest quest;
  quest.id = "briarwatch.quest.west_gallery";
  quest.name = "The West Gallery Key";
  quest.status = "active";
  quest.stage = "speak";
  quest.description = "Speak with Pell in the entry hall.";
  ViewQuestObjective objective;
  objective.id = "talk_pell";
  objective.kind = "talk";
  objective.text = "Talk to Pell";
  objective.count = 1;
  objective.have = 0;
  quest.objectives.push_back(objective);
  snap.snapshot.quests.push_back(quest);
  const NetMessage quest_back = decode_message(encode_message(snap));
  CHECK_EQ(quest_back.snapshot.quests.size(), 1u);
  CHECK_EQ(quest_back.snapshot.quests[0].objectives.size(), 1u);
  CHECK_EQ(quest_back.snapshot.quests[0].objectives[0].text, "Talk to Pell");

  NetMessage intent_msg;
  intent_msg.type = MsgType::Intent;
  intent_msg.intent = intent;
  const NetMessage intent_back = decode_message(encode_message(intent_msg));
  CHECK(intent_back.intent.type == IntentType::ExploreMove);
  CHECK_EQ(intent_back.intent.actor_id, "fighter");

  bool threw = false;
  try {
    std::vector<std::uint8_t> bad = hello_bytes;
    bad[0] = 'Z';
    decode_message(bad);
  } catch (...) {
    threw = true;
  }
  CHECK(threw);

  threw = false;
  try {
    std::vector<std::uint8_t> bad = hello_bytes;
    bad[4] = static_cast<std::uint8_t>(kProtocolVersion + 1);
    bad[5] = 0;
    decode_message(bad);
  } catch (const std::exception& ex) {
    threw = std::string(ex.what()).find("protocol version") != std::string::npos;
  }
  CHECK(threw);
}

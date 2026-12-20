// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/protocol.hpp"
#include "hexcore/session.hpp"
#include "hexcore/vision.hpp"

#include <cmath>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string data_root() { return std::string(HEXCORE_SOURCE_DIR) + "/data"; }

const hexcore::ViewActor* find_view_actor(const hexcore::ViewState& view,
                                          const std::string& id) {
  for (const hexcore::ViewActor& actor : view.actors) {
    if (actor.id == id) {
      return &actor;
    }
  }
  return nullptr;
}

std::string fog_at(const hexcore::ViewState& view, int x, int y) {
  for (const hexcore::ViewFogCell& cell : view.fog) {
    if (cell.x == x && cell.y == y) {
      return cell.state;
    }
  }
  return "";
}

hexcore::Intent explore(const std::string& actor, float x, float y) {
  hexcore::Intent intent;
  intent.type = hexcore::IntentType::ExploreMove;
  intent.actor_id = actor;
  intent.world_destination = true;
  intent.dest_x_feet = x;
  intent.dest_y_feet = y;
  return intent;
}

}  // namespace

void test_session() {
  using namespace hexcore;

  HostSession session;
  session.start_exploration(data_root(), 42, 6);
  CHECK_EQ(session.max_players(), 6);
  CHECK_EQ(session.host_player_id(), "player-1");
  CHECK(session.phase() == SessionPhase::Lobby);

  JoinResult client = session.join("Bea");
  CHECK(client.ok);
  CHECK_EQ(client.player_id, "player-2");
  CHECK_EQ(client.slot, 1);
  CHECK(!client.rejoin_token.empty());

  CHECK(session.claim("player-1", "fighter").ok);
  CHECK(session.claim("player-2", "wizard").ok);
  CHECK(!session.claim("player-2", "fighter").ok);
  CHECK(session.set_ready("player-1", true).ok);
  CHECK(session.phase() == SessionPhase::Lobby);
  CHECK(session.set_ready("player-2", true).ok);
  CHECK(session.phase() == SessionPhase::Playing);

  Intent stolen = explore("wizard", 20.0f, 20.0f);
  CHECK(!session.submit_intent("player-1", stolen).ok);

  Intent move_a = explore("fighter", 30.0f, 12.5f);
  Intent move_b = explore("wizard", 12.5f, 12.5f);
  CHECK(session.submit_intent("player-1", move_a).ok);
  CHECK(session.submit_intent("player-2", move_b).ok);
  session.tick(1.0f);
  CHECK(session.encounter().find_actor("fighter")->world.x > 12.5f);

  session.encounter().set_world_for_test("fighter", cell_center_feet(GridPos{20, 6}));
  session.encounter().set_world_for_test("wizard", cell_center_feet(GridPos{1, 3}));
  session.encounter().set_world_for_test("cleric", cell_center_feet(GridPos{1, 1}));
  session.encounter().find_actor("cleric")->follow_target_id = "wizard";
  session.encounter().find_actor("cleric")->control = ai_owner();
  session.encounter().set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
  session.encounter().advance_exploration(0.01f);

  CHECK(session.encounter().player_can_see_actor(
      "player-1", *session.encounter().find_actor("goblin-1")));
  CHECK(!session.encounter().player_can_see_actor(
      "player-2", *session.encounter().find_actor("goblin-1")));

  const ViewState view_a = session.snapshot_for("player-1");
  const ViewState view_b = session.snapshot_for("player-2");
  CHECK(find_view_actor(view_a, "goblin-1") != nullptr);
  CHECK(find_view_actor(view_b, "goblin-1") == nullptr);
  CHECK(fog_at(view_a, 21, 6) == "visible" || fog_at(view_a, 20, 6) == "visible");
  CHECK(fog_at(view_b, 21, 6) != "visible");

  session.encounter().set_shared_party_vision(true);
  CHECK(session.encounter().player_can_see_actor(
      "player-2", *session.encounter().find_actor("goblin-1")));
  session.encounter().set_shared_party_vision(false);

  const auto snap_bytes = session.encode_snapshot_message("player-2");
  const NetMessage decoded = decode_message(snap_bytes);
  CHECK(decoded.type == MsgType::Snapshot);
  CHECK(find_view_actor(decoded.snapshot, "goblin-1") == nullptr);

  ClientReplica replica_a;
  ClientReplica replica_b;
  replica_a.apply_snapshot(session.snapshot_for("player-1"));
  replica_b.apply_snapshot(session.snapshot_for("player-2"));
  session.tick(0.2f);
  replica_a.apply_delta(session.delta_for("player-1"));
  replica_b.apply_delta(session.delta_for("player-2"));
  CHECK(replica_a.has_snapshot());
  CHECK(replica_b.has_snapshot());

  CHECK(session.encounter().evaluate_notice() ||
        session.encounter().mode() == PlayMode::Combat);
  if (session.encounter().mode() != PlayMode::Combat) {
    session.encounter().set_world_for_test("goblin-1", cell_center_feet(GridPos{21, 6}));
    session.encounter().evaluate_notice();
  }

  if (session.encounter().mode() == PlayMode::Combat) {
    const Actor* current = session.encounter().current_actor();
    if (current != nullptr && current->id == "fighter") {
      Intent dodge;
      dodge.type = IntentType::Dodge;
      dodge.actor_id = "fighter";
      CHECK(!session.submit_intent("player-2", dodge).ok);
      CHECK(session.submit_intent("player-1", dodge).ok);
    } else if (current != nullptr && current->control.player_id == "player-2") {
      Intent dodge;
      dodge.type = IntentType::Dodge;
      dodge.actor_id = current->id;
      CHECK(!session.submit_intent("player-1", dodge).ok);
    }
  }

  const std::string token = client.rejoin_token;
  session.disconnect("player-2");
  CHECK(session.encounter().find_actor("wizard")->control.kind == ControlKind::Ai);
  JoinResult again = session.join("Bea", token);
  CHECK(again.ok);
  CHECK(again.rejoined);
  CHECK_EQ(again.player_id, "player-2");
  CHECK_EQ(again.slot, 1);
  CHECK(session.encounter().find_actor("wizard")->control.player_id == "player-2");

  HostSession deterministic_a;
  HostSession deterministic_b;
  deterministic_a.start_exploration(data_root(), 7, 2);
  deterministic_b.start_exploration(data_root(), 7, 2);
  deterministic_a.join("B");
  deterministic_b.join("B");
  deterministic_a.claim("player-1", "fighter");
  deterministic_b.claim("player-1", "fighter");
  deterministic_a.claim("player-2", "wizard");
  deterministic_b.claim("player-2", "wizard");
  deterministic_a.set_ready("player-1", true);
  deterministic_b.set_ready("player-1", true);
  deterministic_a.set_ready("player-2", true);
  deterministic_b.set_ready("player-2", true);
  deterministic_a.submit_intent("player-1", explore("fighter", 28.0f, 12.5f));
  deterministic_b.submit_intent("player-1", explore("fighter", 28.0f, 12.5f));
  deterministic_a.tick(0.5f);
  deterministic_b.tick(0.5f);
  CHECK_EQ(deterministic_a.dice().log().size(), deterministic_b.dice().log().size());
  CHECK(std::fabs(deterministic_a.encounter().find_actor("fighter")->world.x -
                  deterministic_b.encounter().find_actor("fighter")->world.x) < 0.001f);

  HostSession paused;
  paused.start_exploration(data_root(), 3, 2);
  JoinResult paused_client = paused.join("B");
  CHECK(paused.claim("player-1", "fighter").ok);
  CHECK(paused.claim("player-2", "wizard").ok);
  CHECK(paused.set_ready("player-1", true).ok);
  CHECK(paused.set_ready("player-2", true).ok);
  paused.set_disconnect_policy("pause");
  paused.disconnect("player-2");
  CHECK(paused.paused());
  CHECK(!paused.submit_intent("player-1", explore("fighter", 18.0f, 12.5f)).ok);
  JoinResult resume = paused.join("B", paused_client.rejoin_token);
  CHECK(resume.ok);
  CHECK(resume.rejoined);
  CHECK(!paused.paused());
  CHECK(paused.submit_intent("player-1", explore("fighter", 18.0f, 12.5f)).ok);

  HostSession quests;
  quests.start_exploration(data_root(), "srd51/encounters/sample_coop_quest.yaml", 42, 6);
  CHECK(quests.join("Bea").ok);
  CHECK(quests.claim("player-1", "fighter").ok);
  CHECK(quests.claim("player-2", "wizard").ok);
  CHECK(quests.set_ready("player-1", true).ok);
  CHECK(quests.set_ready("player-2", true).ok);
  Intent talk;
  talk.type = IntentType::StartDialogue;
  talk.actor_id = "fighter";
  talk.target_id = "pell";
  talk.player_id = "player-1";
  CHECK(quests.submit_intent("player-1", talk).ok);
  const ViewState host_view = quests.snapshot_for("player-1");
  const ViewState client_view = quests.snapshot_for("player-2");
  CHECK(!host_view.quests.empty());
  CHECK(!client_view.quests.empty());
  CHECK_EQ(host_view.quests.front().id, "briarwatch.quest.west_gallery");
  CHECK(!host_view.quests.front().objectives.empty());
  CHECK(!host_view.quests.front().objectives.front().text.empty());
  CHECK(!client_view.quests.front().objectives.front().text.empty());
  CHECK_EQ(host_view.quests.front().objectives.front().text,
           client_view.quests.front().objectives.front().text);
  const NetMessage encoded = decode_message(quests.encode_snapshot_message("player-2"));
  CHECK(!encoded.snapshot.quests.front().objectives.empty());
  CHECK_EQ(encoded.snapshot.quests.front().objectives.front().text,
           client_view.quests.front().objectives.front().text);
}

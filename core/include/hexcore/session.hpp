// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/protocol.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

enum class SessionPhase { Lobby, Playing };

struct JoinResult {
  bool ok = false;
  std::string error;
  std::string player_id;
  int slot = -1;
  std::string rejoin_token;
  bool rejoined = false;
};

// Host-authoritative co-op session. The rules core stays network-agnostic;
// this layer owns lobby slots, intent stamping, fog filtering, snapshots,
// reaction timeouts, and disconnect/rejoin.
class HostSession {
 public:
  HostSession();

  void start_exploration(const std::string& data_root, std::uint64_t seed,
                         int max_players = 0);
  void start_exploration(const std::string& data_root, const std::string& encounter_relative,
                         std::uint64_t seed, int max_players = 0);
  void start_campaign(const std::string& data_root, const std::string& campaign_relative,
                      std::uint64_t seed, int max_players = 0);
  void save_game(const std::string& path) const;
  void load_game(const std::string& path);
  JoinResult join(const std::string& display_name, const std::string& rejoin_token = {});
  IntentResult claim(const std::string& player_id, const std::string& actor_id);
  IntentResult submit_character(const std::string& player_id, const std::string& actor_id,
                                const std::string& draft_json);
  IntentResult set_ready(const std::string& player_id, bool ready);
  bool try_start_play();
  IntentResult submit_intent(const std::string& player_id, Intent intent);
  void disconnect(const std::string& player_id);
  void set_disconnect_policy(const std::string& policy);
  void tick(float seconds);

  ViewState snapshot_for(const std::string& player_id) const;
  ViewState delta_for(const std::string& player_id);
  LobbyMsg lobby() const;
  std::vector<NetMessage> drain_outbox(const std::string& player_id);

  SessionPhase phase() const { return phase_; }
  bool paused() const { return paused_; }
  int max_players() const { return max_players_; }
  const Encounter& encounter() const { return *encounter_; }
  Encounter& encounter() { return *encounter_; }
  const DiceEngine& dice() const { return *dice_; }
  const std::string& host_player_id() const { return host_player_id_; }

  NetMessage handle_client_message(const std::string& player_id, const NetMessage& incoming);
  std::vector<std::uint8_t> encode_snapshot_message(const std::string& player_id) const;

 private:
  struct Slot {
    int index = 0;
    std::string player_id;
    std::string display_name;
    std::string rejoin_token;
    bool occupied = false;
    bool connected = false;
    bool ready = false;
    std::vector<std::string> claimed;
    ViewState last_sent;
    bool has_snapshot = false;
    std::vector<NetMessage> outbox;
  };

  Slot* find_slot(const std::string& player_id);
  const Slot* find_slot(const std::string& player_id) const;
  Slot* find_token(const std::string& token);
  std::string make_token(int slot) const;
  IntentResult reject(const std::string& error) const;
  IntentResult validate_intent(const std::string& player_id, const Intent& intent) const;
  void apply_disconnect_policy(Slot& slot);
  void restore_slot_control(Slot& slot);
  void run_host_ai();
  void maybe_timeout_reaction(float seconds);
  void queue_views();
  ViewActor view_actor(const Actor& actor, const std::string& player_id) const;
  bool log_visible_to(const std::string& player_id, const std::string& line) const;
  void refresh_claimed(Slot& slot);

  std::unique_ptr<DiceEngine> dice_;
  std::unique_ptr<Encounter> encounter_;
  std::unique_ptr<CampaignSession> campaign_;
  void finish_lobby_setup(int max_players);
  CreationCatalog catalog_;
  std::string data_root_;
  std::vector<Slot> slots_;
  std::unordered_map<std::string, int> player_slots_;
  SessionPhase phase_ = SessionPhase::Lobby;
  int max_players_ = 6;
  std::string host_player_id_ = "player-1";
  std::uint64_t seed_ = 1;
  std::uint64_t tick_ = 0;
  bool paused_ = false;
  std::string pause_reason_;
  float reaction_elapsed_ms_ = 0.0f;
  std::string reaction_owner_;
  int reaction_timeout_ms_ = 15000;
  std::string disconnect_policy_ = "ai";
};

class ClientReplica {
 public:
  void apply_snapshot(const ViewState& snapshot);
  void apply_delta(const ViewState& delta);
  const ViewState& view() const { return view_; }
  bool has_snapshot() const { return has_snapshot_; }

 private:
  ViewState view_;
  bool has_snapshot_ = false;
};

}  // namespace hexcore

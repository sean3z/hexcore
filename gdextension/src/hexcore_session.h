// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include "hexcore/protocol.hpp"
#include "hexcore/session.hpp"

#include <memory>

namespace godot {

class HexcoreSession : public RefCounted {
  GDCLASS(HexcoreSession, RefCounted)

 protected:
  static void _bind_methods();

 public:
  HexcoreSession();

  void bind_live();

  Dictionary start_host(const String& data_root, int64_t seed, int max_players);
  Dictionary start_host_encounter(const String& data_root, const String& encounter_path, int64_t seed,
                                  int max_players);
  Dictionary start_host_campaign(const String& data_root, const String& campaign_path, int64_t seed,
                                 int max_players);
  Dictionary save_game(const String& path);
  Dictionary load_game(const String& path);
  Dictionary join_player(const String& display_name, const String& rejoin_token);
  Dictionary claim(const String& player_id, const String& actor_id);
  Dictionary submit_character(const String& player_id, const String& actor_id, const String& draft_json);
  Dictionary set_ready(const String& player_id, bool ready);
  Dictionary submit_intent(const String& player_id, const Dictionary& intent);
  void disconnect_player(const String& player_id);
  Dictionary tick(double seconds);
  Dictionary get_view_state(const String& player_id) const;
  Dictionary get_lobby() const;
  PackedByteArray encode_snapshot(const String& player_id) const;
  PackedByteArray encode_delta(const String& player_id);
  PackedByteArray encode_hello(const String& display_name, const String& rejoin_token) const;
  PackedByteArray encode_welcome(const String& player_id, int slot, const String& rejoin_token,
                                 int max_players) const;
  PackedByteArray encode_claim(const String& actor_id) const;
  PackedByteArray encode_submit_character(const String& actor_id, const String& draft_json) const;
  PackedByteArray encode_ready(bool ready) const;
  PackedByteArray encode_intent(const Dictionary& intent) const;
  Dictionary decode_message(const PackedByteArray& bytes) const;
  Dictionary handle_client_bytes(const String& player_id, const PackedByteArray& bytes);
  bool is_playing() const;
  bool is_paused() const;
  String get_host_player_id() const;
  int get_max_players() const;
  Array drain_outbox(const String& player_id);

 private:
  Dictionary fail(const String& error) const;
  Dictionary ok_result() const;
  Dictionary view_dict(const hexcore::ViewState& view) const;
  Dictionary lobby_dict(const hexcore::LobbyMsg& lobby) const;
  Dictionary message_dict(const hexcore::NetMessage& message) const;
  hexcore::Intent intent_from_dict(const Dictionary& intent) const;
  PackedByteArray to_packed(const std::vector<std::uint8_t>& bytes) const;
  std::vector<std::uint8_t> from_packed(const PackedByteArray& bytes) const;

  std::unique_ptr<hexcore::HostSession> session_;
  bool live_ = false;
};

}  // namespace godot

// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/combat.hpp"
#include "hexcore/rest.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/spell_vfx.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace hexcore {

inline constexpr std::uint16_t kProtocolVersion = 15;
inline constexpr char kProtocolMagic[4] = {'H', 'X', 'C', 'P'};
inline constexpr const char* kGameVersion = "0.1.3";

enum class MsgType : std::uint16_t {
  Hello = 1,
  Welcome = 2,
  Claim = 3,
  Ready = 4,
  Lobby = 5,
  Intent = 6,
  IntentAck = 7,
  Snapshot = 8,
  Delta = 9,
  ReactionPrompt = 10,
  Pause = 11,
  Rejoin = 12,
  Error = 13,
  StartPlay = 14,
  SubmitCharacter = 15
};

struct HelloMsg {
  std::uint16_t protocol_version = kProtocolVersion;
  std::string display_name;
  std::string rejoin_token;
  std::string game_version = kGameVersion;
  std::vector<std::string> pack_ids;
  std::vector<std::string> pack_versions;
  std::vector<std::string> pack_hashes;
};

struct WelcomeMsg {
  std::uint16_t protocol_version = kProtocolVersion;
  std::string player_id;
  int slot = 0;
  std::string rejoin_token;
  int max_players = 6;
  std::string game_version = kGameVersion;
};

struct ClaimMsg {
  std::string actor_id;
};

struct SubmitCharacterMsg {
  std::string actor_id;
  std::string draft_json;
};

struct ReadyMsg {
  bool ready = true;
};

struct LobbySlot {
  int slot = 0;
  std::string player_id;
  std::string display_name;
  bool connected = false;
  bool ready = false;
  std::vector<std::string> claimed;
};

struct LobbyMsg {
  bool playing = false;
  bool paused = false;
  std::vector<LobbySlot> slots;
};

struct IntentAckMsg {
  bool ok = false;
  std::string error;
};

struct ViewActor {
  std::string id;
  std::string name;
  std::string side;
  int hp = 0;
  int max_hp = 0;
  int ac = 10;
  int x = 0;
  int y = 0;
  float world_x_feet = 0.0f;
  float world_y_feet = 0.0f;
  bool in_combat = false;
  bool visible = true;
  bool hidden = false;
  std::string control;
  std::string player_id;
  std::string follow;
  int speed = 30;
  int movement = 30;
  bool action = true;
  bool bonus = true;
  bool reaction = true;
  bool conscious = true;
  bool alive = true;
  bool prone = false;
  std::vector<std::string> conditions;
  std::vector<std::string> attacks;
  std::vector<std::string> spells;
  std::vector<std::string> features;
  std::string class_name;
  int darkvision = 0;
  std::string model;
  std::string portrait;
  int temp_hp = 0;
  float model_scale = 1.0f;
  float model_width = 1.0f;
  std::string model_tint;
  std::vector<std::string> model_keep;
  bool ambient = false;
  std::string pose;
  int facing = 0;
  int legendary_remaining = 0;
  int legendary_max = 0;
  int copper = 0;
  int xp = 0;
  int level = 1;
  bool can_level_up = false;
};

struct ViewTrap {
  std::string id;
  std::string name;
  int x = 0;
  int y = 0;
  bool detected = false;
  bool disarmed = false;
  bool triggered = false;
  std::string scene_node;
};

struct ViewFogCell {
  int x = 0;
  int y = 0;
  std::string state;
};

struct ViewCell {
  int x = 0;
  int y = 0;
};

struct ViewAreaDoor {
  std::string id;
  std::string name;
  bool closed = true;
  bool locked = false;
  bool revealed = false;
  std::vector<ViewCell> cells;
  std::vector<ViewCell> area;
};

struct ViewLight {
  std::string id;
  std::string kind;
  float x_feet = 0.0f;
  float y_feet = 0.0f;
  int bright_feet = 20;
  int dim_feet = 20;
};

struct ViewDice {
  std::uint64_t sequence = 0;
  std::string notation;
  int total = 0;
  std::vector<int> faces;
  std::vector<int> dropped;
  int modifier = 0;
  int sides = 0;
  std::uint64_t group = 0;
  std::string mode;
  std::string actor_id;
  std::string label;
  std::string outcome;
  std::string damage_type;
  std::string mitigation;
};

struct ViewGameplayEvent {
  std::uint64_t sequence = 0;
  std::string key;
  std::string source_id;
  std::string target_id;
  std::string weapon;
  std::string damage_type;
  std::string spell_school;
  float x_feet = 0.0f;
  float y_feet = 0.0f;
};

struct ViewSpellEvent {
  std::uint64_t sequence = 0;
  std::string kind;
  std::string caster_id;
  std::string spell_id;
  std::string school;
  int level = 0;
  std::vector<std::string> target_ids;
  int point_x = 0;
  int point_y = 0;
  bool has_point = false;
  std::string area;
  int area_size_feet = 0;
  std::vector<ViewCell> cells;
  std::string target_id;
  std::string outcome;
  std::string damage_type;
  int amount = 0;
  std::string linger_id;
  std::string linger;
  bool concentration = false;
};

struct ViewLingerZone {
  std::string id;
  std::string caster_id;
  std::string spell_id;
  std::string school;
  std::string preset;
  std::string area;
  int area_size_feet = 0;
  int origin_x = 0;
  int origin_y = 0;
  bool follow_caster = false;
  bool concentration = false;
  int rounds_remaining = 0;
  std::vector<ViewCell> cells;
};

struct ViewDialogueResponse {
  std::string id;
  std::string text;
  bool has_check = false;
  std::string skill;
  int dc = 0;
};

struct ViewDialogue {
  bool active = false;
  DialoguePresentation presentation;
  std::string npc_id;
  std::string npc_name;
  std::string speaker;
  std::string text;
  std::string node_id;
  std::string initiator_player_id;
  std::string initiator_actor_id;
  std::string last_check;
  bool can_choose = false;
  std::vector<ViewDialogueResponse> responses;
};

struct ViewQuestObjective {
  std::string id;
  std::string kind;
  std::string text;
  int count = 1;
  int have = 0;
};

struct ViewQuest {
  std::string id;
  std::string name;
  std::string status;
  std::string stage;
  std::string description;
  std::vector<ViewQuestObjective> objectives;
};

struct ViewShopItem {
  std::string item_id;
  std::string name;
  int remaining = 0;
  bool infinite = false;
  int price_copper = 0;
  std::string price_text;
};

struct ViewState {
  std::uint64_t tick = 0;
  bool playing = false;
  bool paused = false;
  std::string pause_reason;
  std::string mode;
  int round = 0;
  std::string current;
  std::string current_side;
  bool finished = false;
  std::string winner;
  int width = 0;
  int height = 0;
  std::string leader;
  int join_radius_feet = 30;
  bool combat_active = false;
  std::string encounter_id;
  std::string map_scene;
  int xp_share = 0;
  bool xp_ready = false;
  float zone_x_feet = 0.0f;
  float zone_y_feet = 0.0f;
  bool pending_reaction = false;
  std::string reactor;
  std::string reaction_kind;
  std::string reaction_trigger;
  std::string reaction_attack;
  int reaction_timeout_ms = 0;
  std::vector<std::string> turn_order;
  std::vector<ViewActor> actors;
  std::vector<ViewFogCell> fog;
  std::vector<ViewCell> blocked;
  std::vector<ViewCell> difficult;
  std::vector<ViewLight> lights;
  std::vector<std::string> log;
  std::vector<ViewDice> dice;
  std::vector<ViewGameplayEvent> gameplay_events;
  std::vector<ViewSpellEvent> spell_events;
  std::vector<ViewLingerZone> linger_zones;
  LobbyMsg lobby;
  ViewDialogue dialogue;
  std::vector<ViewQuest> quests;
  std::vector<ViewTrap> traps;
  std::string current_room;
  std::string immersion_ambient;
  std::string immersion_music;
  std::string immersion_read_aloud;
  bool immersion_camera_enabled = true;
  bool immersion_camera_pan = true;
  float immersion_camera_duration = 1.4f;
  bool immersion_camera_skippable = true;
  std::string immersion_ambient_color;
  float immersion_ambient_energy = 0.18f;
  bool immersion_fog_enabled = true;
  std::string immersion_fog_color;
  float immersion_fog_density = 0.028f;
  bool immersion_volumetric = false;
  float immersion_volumetric_density = 0.0f;
  bool ending_complete = false;
  std::string ending_title;
  std::string ending_epilogue;
  std::string ending_outcome;
  std::vector<std::string> revealed_doors;
  std::vector<ViewAreaDoor> area_doors;
  std::vector<ViewCell> hidden_area_cells;
  bool shop_active = false;
  std::string shop_id;
  std::string shop_name;
  std::string shop_buyer_id;
  std::vector<ViewShopItem> shop_stock;
  bool rest_active = false;
  std::string rest_phase;
  std::string rest_kind;
  std::string rest_proposer;
  std::string rest_permission;
  int hours_since_long_rest = 24;
  std::string rest_event;
  int rest_event_seq = 0;
  std::vector<std::string> rest_ready_players;
  std::vector<std::string> rest_waiting_players;
  std::vector<RestHitDiceChoice> rest_hit_dice;
};

struct ReactionPromptMsg {
  std::string reactor_id;
  std::string kind;
  std::string trigger_id;
  std::string attack_name;
  int timeout_ms = 15000;
};

struct PauseMsg {
  bool paused = false;
  std::string reason;
};

struct ErrorMsg {
  std::string message;
};

struct NetMessage {
  MsgType type = MsgType::Error;
  HelloMsg hello;
  WelcomeMsg welcome;
  ClaimMsg claim;
  SubmitCharacterMsg submit_character;
  ReadyMsg ready;
  LobbyMsg lobby;
  Intent intent;
  IntentAckMsg ack;
  ViewState snapshot;
  ViewState delta;
  ReactionPromptMsg reaction;
  PauseMsg pause;
  ErrorMsg error;
};

std::vector<std::uint8_t> encode_message(const NetMessage& message);
NetMessage decode_message(const std::vector<std::uint8_t>& bytes);
std::vector<std::uint8_t> encode_intent_payload(const Intent& intent);
Intent decode_intent_payload(const std::vector<std::uint8_t>& bytes);

const char* msg_type_name(MsgType type);

}  // namespace hexcore

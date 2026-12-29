// SPDX-License-Identifier: Apache-2.0
#include "dialogue_presentation.h"
#include "hexcore_session.h"

#include "hexcore/error.hpp"
#include "hexcore/hxpak.hpp"
#include "hexcore/runtime.hpp"

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector2i.hpp>

using namespace godot;

void HexcoreSession::_bind_methods() {
  ClassDB::bind_method(D_METHOD("start_host", "data_root", "seed", "max_players"),
                       &HexcoreSession::start_host);
  ClassDB::bind_method(D_METHOD("start_host_encounter", "data_root", "encounter_path", "seed",
                                "max_players"),
                       &HexcoreSession::start_host_encounter);
  ClassDB::bind_method(D_METHOD("start_host_campaign", "data_root", "campaign_path", "seed",
                                "max_players"),
                       &HexcoreSession::start_host_campaign);
  ClassDB::bind_method(D_METHOD("save_game", "path"), &HexcoreSession::save_game);
  ClassDB::bind_method(D_METHOD("load_game", "path"), &HexcoreSession::load_game);
  ClassDB::bind_method(D_METHOD("join_player", "display_name", "rejoin_token"),
                       &HexcoreSession::join_player);
  ClassDB::bind_method(D_METHOD("claim", "player_id", "actor_id"), &HexcoreSession::claim);
  ClassDB::bind_method(D_METHOD("submit_character", "player_id", "actor_id", "draft_json"),
                       &HexcoreSession::submit_character);
  ClassDB::bind_method(D_METHOD("set_ready", "player_id", "ready"), &HexcoreSession::set_ready);
  ClassDB::bind_method(D_METHOD("submit_intent", "player_id", "intent"),
                       &HexcoreSession::submit_intent);
  ClassDB::bind_method(D_METHOD("disconnect_player", "player_id"),
                       &HexcoreSession::disconnect_player);
  ClassDB::bind_method(D_METHOD("tick", "seconds"), &HexcoreSession::tick);
  ClassDB::bind_method(D_METHOD("get_view_state", "player_id"), &HexcoreSession::get_view_state);
  ClassDB::bind_method(D_METHOD("get_lobby"), &HexcoreSession::get_lobby);
  ClassDB::bind_method(D_METHOD("encode_snapshot", "player_id"),
                       &HexcoreSession::encode_snapshot);
  ClassDB::bind_method(D_METHOD("encode_delta", "player_id"), &HexcoreSession::encode_delta);
  ClassDB::bind_method(D_METHOD("encode_hello", "display_name", "rejoin_token"),
                       &HexcoreSession::encode_hello);
  ClassDB::bind_method(D_METHOD("encode_welcome", "player_id", "slot", "rejoin_token", "max_players"),
                       &HexcoreSession::encode_welcome);
  ClassDB::bind_method(D_METHOD("encode_claim", "actor_id"), &HexcoreSession::encode_claim);
  ClassDB::bind_method(D_METHOD("encode_submit_character", "actor_id", "draft_json"),
                       &HexcoreSession::encode_submit_character);
  ClassDB::bind_method(D_METHOD("encode_ready", "ready"), &HexcoreSession::encode_ready);
  ClassDB::bind_method(D_METHOD("encode_intent", "intent"), &HexcoreSession::encode_intent);
  ClassDB::bind_method(D_METHOD("decode_message", "bytes"), &HexcoreSession::decode_message);
  ClassDB::bind_method(D_METHOD("handle_client_bytes", "player_id", "bytes"),
                       &HexcoreSession::handle_client_bytes);
  ClassDB::bind_method(D_METHOD("is_playing"), &HexcoreSession::is_playing);
  ClassDB::bind_method(D_METHOD("is_paused"), &HexcoreSession::is_paused);
  ClassDB::bind_method(D_METHOD("get_host_player_id"), &HexcoreSession::get_host_player_id);
  ClassDB::bind_method(D_METHOD("get_max_players"), &HexcoreSession::get_max_players);
  ClassDB::bind_method(D_METHOD("drain_outbox", "player_id"), &HexcoreSession::drain_outbox);
}

HexcoreSession::HexcoreSession() = default;

void HexcoreSession::bind_live() { live_ = true; }

Dictionary HexcoreSession::fail(const String& error) const {
  Dictionary result;
  result["ok"] = false;
  result["error"] = error;
  return result;
}

Dictionary HexcoreSession::ok_result() const {
  Dictionary result;
  result["ok"] = true;
  return result;
}

PackedByteArray HexcoreSession::to_packed(const std::vector<std::uint8_t>& bytes) const {
  PackedByteArray out;
  out.resize(static_cast<int64_t>(bytes.size()));
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    out.set(static_cast<int64_t>(i), bytes[i]);
  }
  return out;
}

std::vector<std::uint8_t> HexcoreSession::from_packed(const PackedByteArray& bytes) const {
  std::vector<std::uint8_t> out;
  out.resize(static_cast<std::size_t>(bytes.size()));
  for (int64_t i = 0; i < bytes.size(); ++i) {
    out[static_cast<std::size_t>(i)] = bytes[i];
  }
  return out;
}

Dictionary HexcoreSession::start_host_encounter(const String& data_root, const String& encounter_path,
                                               int64_t seed, int max_players) {
  try {
    if (live_) {
      hexcore::live_runtime().reseed(static_cast<std::uint64_t>(seed));
    }
    session_ = std::make_unique<hexcore::HostSession>();
    session_->start_exploration(std::string(data_root.utf8().get_data()),
                                std::string(encounter_path.utf8().get_data()),
                                static_cast<std::uint64_t>(seed), max_players);
    Dictionary result = ok_result();
    result["player_id"] = String(session_->host_player_id().c_str());
    result["lobby"] = get_lobby();
    result["state"] = get_view_state(session_->host_player_id().c_str());
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::start_host_campaign(const String& data_root, const String& campaign_path,
                                              int64_t seed, int max_players) {
  try {
    if (live_) {
      hexcore::live_runtime().reseed(static_cast<std::uint64_t>(seed));
    }
    session_ = std::make_unique<hexcore::HostSession>();
    if (campaign_path.is_empty()) {
      return fail("campaign path is required");
    }
    const String path = campaign_path;
    session_->start_campaign(std::string(data_root.utf8().get_data()),
                             std::string(path.utf8().get_data()), static_cast<std::uint64_t>(seed),
                             max_players);
    Dictionary result = ok_result();
    result["player_id"] = String(session_->host_player_id().c_str());
    result["lobby"] = get_lobby();
    result["state"] = get_view_state(session_->host_player_id().c_str());
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::start_host(const String& data_root, int64_t seed, int max_players) {
  try {
    if (live_) {
      hexcore::live_runtime().reseed(static_cast<std::uint64_t>(seed));
    }
    session_ = std::make_unique<hexcore::HostSession>();
    session_->start_exploration(std::string(data_root.utf8().get_data()),
                                static_cast<std::uint64_t>(seed), max_players);
    Dictionary result = ok_result();
    result["player_id"] = String(session_->host_player_id().c_str());
    result["lobby"] = get_lobby();
    result["state"] = get_view_state(session_->host_player_id().c_str());
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::save_game(const String& path) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const String resolved = ProjectSettings::get_singleton()->globalize_path(path);
    session_->save_game(std::string(resolved.utf8().get_data()));
    return ok_result();
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::load_game(const String& path) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const String resolved = ProjectSettings::get_singleton()->globalize_path(path);
    session_->load_game(std::string(resolved.utf8().get_data()));
    Dictionary result = ok_result();
    result["state"] = get_view_state(session_->host_player_id().c_str());
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::join_player(const String& display_name, const String& rejoin_token) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const hexcore::JoinResult joined =
        session_->join(std::string(display_name.utf8().get_data()),
                       std::string(rejoin_token.utf8().get_data()));
    Dictionary result;
    result["ok"] = joined.ok;
    result["error"] = String(joined.error.c_str());
    result["player_id"] = String(joined.player_id.c_str());
    result["slot"] = joined.slot;
    result["rejoin_token"] = String(joined.rejoin_token.c_str());
    result["rejoined"] = joined.rejoined;
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::claim(const String& player_id, const String& actor_id) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const hexcore::IntentResult result =
        session_->claim(std::string(player_id.utf8().get_data()),
                        std::string(actor_id.utf8().get_data()));
    Dictionary out;
    out["ok"] = result.ok;
    out["error"] = String(result.error.c_str());
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::submit_character(const String& player_id, const String& actor_id,
                                            const String& draft_json) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const hexcore::IntentResult submitted = session_->submit_character(
        std::string(player_id.utf8().get_data()), std::string(actor_id.utf8().get_data()),
        std::string(draft_json.utf8().get_data()));
    Dictionary result;
    result["ok"] = submitted.ok;
    result["error"] = String(submitted.error.c_str());
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::set_ready(const String& player_id, bool ready) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const hexcore::IntentResult result =
        session_->set_ready(std::string(player_id.utf8().get_data()), ready);
    Dictionary out;
    out["ok"] = result.ok;
    out["error"] = String(result.error.c_str());
    out["playing"] = session_->phase() == hexcore::SessionPhase::Playing;
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

hexcore::Intent HexcoreSession::intent_from_dict(const Dictionary& intent) const {
  hexcore::Intent out;
  const String type = intent.get("type", "end_turn");
  out.type = hexcore::parse_intent_type(std::string(type.utf8().get_data()));
  out.actor_id = std::string(String(intent.get("actor_id", "")).utf8().get_data());
  out.target_id = std::string(String(intent.get("target_id", "")).utf8().get_data());
  out.action_id = std::string(String(intent.get("action_id", "")).utf8().get_data());
  out.player_id = std::string(String(intent.get("player_id", "")).utf8().get_data());
  out.destination = hexcore::GridPos{int(intent.get("x", 0)), int(intent.get("y", 0))};
  out.aim = hexcore::GridPos{int(intent.get("aim_x", 0)), int(intent.get("aim_y", 0))};
  out.dest_x_feet = float(intent.get("dest_x_feet", 0.0));
  out.dest_y_feet = float(intent.get("dest_y_feet", 0.0));
  out.world_destination = bool(intent.get("world_destination", false));
  out.slot_level = int(intent.get("slot_level", 0));
  out.item_instance = std::string(String(intent.get("item_instance", "")).utf8().get_data());
  out.slot = std::string(String(intent.get("slot", "")).utf8().get_data());
  out.quantity = int(intent.get("quantity", 1));
  out.copper = int(intent.get("copper", 0));
  out.hit_dice = int(intent.get("hit_dice", 1));
  return out;
}

Dictionary HexcoreSession::submit_intent(const String& player_id, const Dictionary& intent) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const hexcore::IntentResult result =
        session_->submit_intent(std::string(player_id.utf8().get_data()),
                                intent_from_dict(intent));
    Dictionary out;
    out["ok"] = result.ok;
    out["error"] = String(result.error.c_str());
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

void HexcoreSession::disconnect_player(const String& player_id) {
  if (!session_) {
    return;
  }
  try {
    session_->disconnect(std::string(player_id.utf8().get_data()));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
  }
}

Dictionary HexcoreSession::tick(double seconds) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    session_->tick(static_cast<float>(seconds));
    Dictionary result = ok_result();
    result["playing"] = session_->phase() == hexcore::SessionPhase::Playing;
    result["paused"] = session_->paused();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::lobby_dict(const hexcore::LobbyMsg& lobby) const {
  Dictionary out;
  out["playing"] = lobby.playing;
  out["paused"] = lobby.paused;
  Array slots;
  for (const hexcore::LobbySlot& slot : lobby.slots) {
    Dictionary entry;
    entry["slot"] = slot.slot;
    entry["player_id"] = String(slot.player_id.c_str());
    entry["display_name"] = String(slot.display_name.c_str());
    entry["connected"] = slot.connected;
    entry["ready"] = slot.ready;
    Array claimed;
    for (const std::string& id : slot.claimed) {
      claimed.push_back(String(id.c_str()));
    }
    entry["claimed"] = claimed;
    slots.push_back(entry);
  }
  out["slots"] = slots;
  return out;
}

Dictionary HexcoreSession::view_dict(const hexcore::ViewState& view) const {
  Dictionary state;
  state["ok"] = true;
  state["tick"] = static_cast<int64_t>(view.tick);
  state["playing"] = view.playing;
  state["paused"] = view.paused;
  state["pause_reason"] = String(view.pause_reason.c_str());
  state["round"] = view.round;
  state["finished"] = view.finished;
  state["winner"] = String(view.winner.c_str());
  state["width"] = view.width;
  state["height"] = view.height;
  state["mode"] = String(view.mode.c_str());
  state["leader"] = String(view.leader.c_str());
  state["join_radius_feet"] = view.join_radius_feet;
  state["combat_active"] = view.combat_active;
  state["encounter_id"] = String(view.encounter_id.c_str());
  state["map_scene"] = String(view.map_scene.c_str());
  state["xp_share"] = view.xp_share;
  state["xp_ready"] = view.xp_ready;
  state["zone_x_feet"] = view.zone_x_feet;
  state["zone_y_feet"] = view.zone_y_feet;
  state["current"] = String(view.current.c_str());
  state["current_side"] = String(view.current_side.c_str());
  Dictionary dialogue;
  dialogue["active"] = view.dialogue.active;
  dialogue["npc_id"] = String(view.dialogue.npc_id.c_str());
  dialogue["npc_name"] = String(view.dialogue.npc_name.c_str());
  dialogue["speaker"] = String(view.dialogue.speaker.c_str());
  dialogue["text"] = String(view.dialogue.text.c_str());
  dialogue["node_id"] = String(view.dialogue.node_id.c_str());
  if (view.dialogue.active) {
    write_dialogue_presentation(dialogue, view.dialogue.presentation);
  }
  dialogue["initiator_player_id"] = String(view.dialogue.initiator_player_id.c_str());
  dialogue["initiator_actor_id"] = String(view.dialogue.initiator_actor_id.c_str());
  dialogue["last_check"] = String(view.dialogue.last_check.c_str());
  dialogue["can_choose"] = view.dialogue.can_choose;
  Array responses;
  for (const hexcore::ViewDialogueResponse& response : view.dialogue.responses) {
    Dictionary entry;
    entry["id"] = String(response.id.c_str());
    entry["text"] = String(response.text.c_str());
    entry["has_check"] = response.has_check;
    entry["skill"] = String(response.skill.c_str());
    entry["dc"] = response.dc;
    responses.push_back(entry);
  }
  dialogue["responses"] = responses;
  state["dialogue"] = dialogue;
  Array quests;
  for (const hexcore::ViewQuest& quest : view.quests) {
    Dictionary entry;
    entry["id"] = String(quest.id.c_str());
    entry["name"] = String(quest.name.c_str());
    entry["status"] = String(quest.status.c_str());
    entry["stage"] = String(quest.stage.c_str());
    entry["description"] = String(quest.description.c_str());
    Array objectives;
    for (const hexcore::ViewQuestObjective& objective : quest.objectives) {
      Dictionary obj;
      obj["id"] = String(objective.id.c_str());
      obj["kind"] = String(objective.kind.c_str());
      obj["text"] = String(objective.text.c_str());
      obj["count"] = objective.count;
      obj["have"] = objective.have;
      objectives.push_back(obj);
    }
    entry["objectives"] = objectives;
    quests.push_back(entry);
  }
  state["quests"] = quests;
  Array traps;
  for (const hexcore::ViewTrap& trap : view.traps) {
    Dictionary entry;
    entry["id"] = String(trap.id.c_str());
    entry["name"] = String(trap.name.c_str());
    entry["x"] = trap.x;
    entry["y"] = trap.y;
    entry["detected"] = trap.detected;
    entry["disarmed"] = trap.disarmed;
    entry["triggered"] = trap.triggered;
    traps.push_back(entry);
  }
  state["traps"] = traps;
  {
    Array events;
    for (const hexcore::ViewGameplayEvent& event : view.gameplay_events) {
      Dictionary row;
      row["sequence"] = static_cast<int64_t>(event.sequence);
      row["key"] = String(event.key.c_str());
      row["source_id"] = String(event.source_id.c_str());
      row["target_id"] = String(event.target_id.c_str());
      row["weapon"] = String(event.weapon.c_str());
      row["damage_type"] = String(event.damage_type.c_str());
      row["spell_school"] = String(event.spell_school.c_str());
      row["x_feet"] = event.x_feet;
      row["y_feet"] = event.y_feet;
      events.push_back(row);
    }
    state["gameplay_events"] = events;
  }
  {
    Array events;
    for (const hexcore::ViewSpellEvent& event : view.spell_events) {
      Dictionary row;
      row["sequence"] = static_cast<int64_t>(event.sequence);
      row["kind"] = String(event.kind.c_str());
      row["caster_id"] = String(event.caster_id.c_str());
      row["spell_id"] = String(event.spell_id.c_str());
      row["school"] = String(event.school.c_str());
      row["level"] = event.level;
      Array targets;
      for (const std::string& id : event.target_ids) {
        targets.push_back(String(id.c_str()));
      }
      row["target_ids"] = targets;
      row["point_x"] = event.point_x;
      row["point_y"] = event.point_y;
      row["has_point"] = event.has_point;
      row["area"] = String(event.area.c_str());
      row["area_size_feet"] = event.area_size_feet;
      Array cells;
      for (const hexcore::ViewCell& cell : event.cells) {
        cells.push_back(Vector2i(cell.x, cell.y));
      }
      row["cells"] = cells;
      row["target_id"] = String(event.target_id.c_str());
      row["outcome"] = String(event.outcome.c_str());
      row["damage_type"] = String(event.damage_type.c_str());
      row["amount"] = event.amount;
      row["linger_id"] = String(event.linger_id.c_str());
      row["linger"] = String(event.linger.c_str());
      row["concentration"] = event.concentration;
      events.push_back(row);
    }
    state["spell_events"] = events;
  }
  {
    Array zones;
    for (const hexcore::ViewLingerZone& zone : view.linger_zones) {
      Dictionary row;
      row["id"] = String(zone.id.c_str());
      row["caster_id"] = String(zone.caster_id.c_str());
      row["spell_id"] = String(zone.spell_id.c_str());
      row["school"] = String(zone.school.c_str());
      row["preset"] = String(zone.preset.c_str());
      row["area"] = String(zone.area.c_str());
      row["area_size_feet"] = zone.area_size_feet;
      row["origin_x"] = zone.origin_x;
      row["origin_y"] = zone.origin_y;
      row["follow_caster"] = zone.follow_caster;
      row["concentration"] = zone.concentration;
      row["rounds_remaining"] = zone.rounds_remaining;
      Array cells;
      for (const hexcore::ViewCell& cell : zone.cells) {
        cells.push_back(Vector2i(cell.x, cell.y));
      }
      row["cells"] = cells;
      zones.push_back(row);
    }
    state["linger_zones"] = zones;
  }
  state["current_room"] = String(view.current_room.c_str());
  {
    Dictionary block;
    block["ambient"] = String(view.immersion_ambient.c_str());
    block["music"] = String(view.immersion_music.c_str());
    block["read_aloud"] = String(view.immersion_read_aloud.c_str());
    Dictionary camera;
    camera["enabled"] = view.immersion_camera_enabled;
    camera["pan"] = view.immersion_camera_pan;
    camera["duration"] = view.immersion_camera_duration;
    camera["skippable"] = view.immersion_camera_skippable;
    block["camera"] = camera;
    Dictionary lighting;
    lighting["ambient_color"] = String(view.immersion_ambient_color.c_str());
    lighting["ambient_energy"] = view.immersion_ambient_energy;
    lighting["fog_enabled"] = view.immersion_fog_enabled;
    lighting["fog_color"] = String(view.immersion_fog_color.c_str());
    lighting["fog_density"] = view.immersion_fog_density;
    lighting["volumetric"] = view.immersion_volumetric;
    lighting["volumetric_density"] = view.immersion_volumetric_density;
    block["lighting"] = lighting;
    state["immersion"] = block;
  }
  state["ending_complete"] = view.ending_complete;
  state["ending_title"] = String(view.ending_title.c_str());
  state["ending_epilogue"] = String(view.ending_epilogue.c_str());
  state["ending_outcome"] = String(view.ending_outcome.c_str());
  Array revealed;
  for (const std::string& id : view.revealed_doors) {
    revealed.push_back(String(id.c_str()));
  }
  state["revealed_doors"] = revealed;
  Array area_doors;
  for (const hexcore::ViewAreaDoor& door : view.area_doors) {
    Dictionary entry;
    entry["id"] = String(door.id.c_str());
    entry["name"] = String(door.name.c_str());
    entry["closed"] = door.closed;
    entry["locked"] = door.locked;
    entry["revealed"] = door.revealed;
    Array cells;
    for (const hexcore::ViewCell& cell : door.cells) {
      cells.push_back(Vector2i(cell.x, cell.y));
    }
    entry["cells"] = cells;
    Array area;
    for (const hexcore::ViewCell& cell : door.area) {
      area.push_back(Vector2i(cell.x, cell.y));
    }
    entry["area"] = area;
    area_doors.push_back(entry);
  }
  state["area_doors"] = area_doors;
  Array hidden_area_cells;
  for (const hexcore::ViewCell& cell : view.hidden_area_cells) {
    hidden_area_cells.push_back(Vector2i(cell.x, cell.y));
  }
  state["hidden_area_cells"] = hidden_area_cells;
  Dictionary shop;
  shop["active"] = view.shop_active;
  shop["id"] = String(view.shop_id.c_str());
  shop["name"] = String(view.shop_name.c_str());
  shop["buyer_id"] = String(view.shop_buyer_id.c_str());
  Array stock;
  for (const hexcore::ViewShopItem& item : view.shop_stock) {
    Dictionary row;
    row["item_id"] = String(item.item_id.c_str());
    row["name"] = String(item.name.c_str());
    row["remaining"] = item.remaining;
    row["infinite"] = item.infinite;
    row["price_copper"] = item.price_copper;
    row["price_text"] = String(item.price_text.c_str());
    stock.push_back(row);
  }
  shop["stock"] = stock;
  state["shop"] = shop;
  Dictionary rest;
  rest["active"] = view.rest_active;
  rest["phase"] = String(view.rest_phase.c_str());
  rest["kind"] = String(view.rest_kind.c_str());
  rest["proposer"] = String(view.rest_proposer.c_str());
  rest["permission"] = String(view.rest_permission.c_str());
  rest["hours_since_long_rest"] = view.hours_since_long_rest;
  rest["event"] = String(view.rest_event.c_str());
  rest["event_seq"] = view.rest_event_seq;
  Array ready_players;
  for (const std::string& id : view.rest_ready_players) {
    ready_players.push_back(String(id.c_str()));
  }
  rest["ready_players"] = ready_players;
  Array waiting_players;
  for (const std::string& id : view.rest_waiting_players) {
    waiting_players.push_back(String(id.c_str()));
  }
  rest["waiting_players"] = waiting_players;
  Array hit_dice;
  for (const hexcore::RestHitDiceChoice& row : view.rest_hit_dice) {
    Dictionary entry;
    entry["actor_id"] = String(row.actor_id.c_str());
    entry["remaining"] = row.remaining;
    entry["submitted"] = row.submitted;
    entry["chosen"] = row.chosen;
    hit_dice.push_back(entry);
  }
  rest["hit_dice"] = hit_dice;
  state["rest"] = rest;

  Array blocked;
  for (const hexcore::ViewCell& cell : view.blocked) {
    blocked.push_back(Vector2i(cell.x, cell.y));
  }
  state["blocked"] = blocked;
  Array difficult;
  for (const hexcore::ViewCell& cell : view.difficult) {
    difficult.push_back(Vector2i(cell.x, cell.y));
  }
  state["difficult"] = difficult;
  Array lights;
  for (const hexcore::ViewLight& light : view.lights) {
    Dictionary entry;
    entry["id"] = String(light.id.c_str());
    entry["kind"] = String(light.kind.c_str());
    entry["x_feet"] = light.x_feet;
    entry["y_feet"] = light.y_feet;
    entry["bright_feet"] = light.bright_feet;
    entry["dim_feet"] = light.dim_feet;
    lights.push_back(entry);
  }
  state["lights"] = lights;
  Array fog;
  for (const hexcore::ViewFogCell& cell : view.fog) {
    Dictionary entry;
    entry["x"] = cell.x;
    entry["y"] = cell.y;
    entry["state"] = String(cell.state.c_str());
    fog.push_back(entry);
  }
  state["fog"] = fog;
  Array actors;
  for (const hexcore::ViewActor& actor : view.actors) {
    Dictionary entry;
    entry["id"] = String(actor.id.c_str());
    entry["name"] = String(actor.name.c_str());
    entry["side"] = String(actor.side.c_str());
    entry["hp"] = actor.hp;
    entry["max_hp"] = actor.max_hp;
    entry["ac"] = actor.ac;
    entry["x"] = actor.x;
    entry["y"] = actor.y;
    entry["world_x_feet"] = actor.world_x_feet;
    entry["world_y_feet"] = actor.world_y_feet;
    entry["in_combat"] = actor.in_combat;
    entry["visible"] = actor.visible;
    entry["hidden"] = actor.hidden;
    entry["control"] = String(actor.control.c_str());
    entry["player_id"] = String(actor.player_id.c_str());
    entry["follow"] = String(actor.follow.c_str());
    entry["speed"] = actor.speed;
    entry["movement"] = actor.movement;
    entry["action"] = actor.action;
    entry["bonus"] = actor.bonus;
    entry["reaction"] = actor.reaction;
    entry["conscious"] = actor.conscious;
    entry["alive"] = actor.alive;
    entry["prone"] = actor.prone;
    entry["darkvision"] = actor.darkvision;
    Array conditions;
    for (const std::string& condition : actor.conditions) {
      conditions.push_back(String(condition.c_str()));
    }
    entry["conditions"] = conditions;
    Array attacks;
    Array attack_info;
    for (const std::string& attack : actor.attacks) {
      attacks.push_back(String(attack.c_str()));
      Dictionary info;
      info["name"] = String(attack.c_str());
      info["kind"] = "melee";
      info["reach"] = 5;
      info["range_normal"] = 0;
      info["range_long"] = 0;
      info["bonus"] = 0;
      attack_info.push_back(info);
    }
    entry["attacks"] = attacks;
    entry["attack_info"] = attack_info;
    Array spells;
    for (const std::string& spell : actor.spells) {
      spells.push_back(String(spell.c_str()));
    }
    entry["spells"] = spells;
    entry["class"] = String(actor.class_name.c_str());
    Array features;
    for (const std::string& feature : actor.features) {
      features.push_back(String(feature.c_str()));
    }
    entry["features"] = features;
    entry["model"] = String(actor.model.c_str());
    entry["portrait"] = String(actor.portrait.c_str());
    entry["temp_hp"] = actor.temp_hp;
    entry["model_scale"] = actor.model_scale;
    entry["model_width"] = actor.model_width;
    entry["model_tint"] = String(actor.model_tint.c_str());
    entry["ambient"] = actor.ambient;
    entry["pose"] = String(actor.pose.c_str());
    entry["facing"] = actor.facing;
    Array keep;
    for (const std::string& piece : actor.model_keep) {
      keep.push_back(String(piece.c_str()));
    }
    entry["model_keep"] = keep;
    entry["copper"] = actor.copper;
    entry["xp"] = actor.xp;
    entry["level"] = actor.level;
    entry["can_level_up"] = actor.can_level_up;
    actors.push_back(entry);
  }
  state["actors"] = actors;
  Dictionary pending;
  pending["active"] = view.pending_reaction;
  pending["reactor"] = String(view.reactor.c_str());
  pending["kind"] = String(view.reaction_kind.c_str());
  pending["trigger"] = String(view.reaction_trigger.c_str());
  pending["attack"] = String(view.reaction_attack.c_str());
  pending["timeout_ms"] = view.reaction_timeout_ms;
  state["pending_reaction"] = pending;
  Array order;
  for (const std::string& id : view.turn_order) {
    order.push_back(String(id.c_str()));
  }
  state["turn_order"] = order;
  Array log;
  for (const std::string& line : view.log) {
    log.push_back(String(line.c_str()));
  }
  state["log"] = log;
  Array dice;
  for (const hexcore::ViewDice& roll : view.dice) {
    Dictionary row;
    row["sequence"] = static_cast<int64_t>(roll.sequence);
    row["notation"] = String(roll.notation.c_str());
    row["total"] = roll.total;
    row["modifier"] = roll.modifier;
    row["sides"] = roll.sides;
    row["group"] = static_cast<int64_t>(roll.group);
    row["mode"] = String(roll.mode.c_str());
    row["actor_id"] = String(roll.actor_id.c_str());
    row["label"] = String(roll.label.c_str());
    row["outcome"] = String(roll.outcome.c_str());
    row["damage_type"] = String(roll.damage_type.c_str());
    row["mitigation"] = String(roll.mitigation.c_str());
    Array faces;
    for (int face : roll.faces) {
      faces.push_back(face);
    }
    row["dice"] = faces;
    Array dropped;
    for (int face : roll.dropped) {
      dropped.push_back(face);
    }
    row["dropped"] = dropped;
    dice.push_back(row);
  }
  state["dice"] = dice;
  state["lobby"] = lobby_dict(view.lobby);
  return state;
}

Dictionary HexcoreSession::get_view_state(const String& player_id) const {
  if (!session_) {
    Dictionary state;
    state["ok"] = false;
    return state;
  }
  try {
    return view_dict(session_->snapshot_for(std::string(player_id.utf8().get_data())));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::get_lobby() const {
  if (!session_) {
    return fail("session not started");
  }
  try {
    return lobby_dict(session_->lobby());
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

PackedByteArray HexcoreSession::encode_snapshot(const String& player_id) const {
  if (!session_) {
    return PackedByteArray();
  }
  try {
    return to_packed(session_->encode_snapshot_message(std::string(player_id.utf8().get_data())));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

PackedByteArray HexcoreSession::encode_delta(const String& player_id) {
  if (!session_) {
    return PackedByteArray();
  }
  try {
    hexcore::NetMessage message;
    message.type = hexcore::MsgType::Delta;
    message.delta = session_->delta_for(std::string(player_id.utf8().get_data()));
    return to_packed(hexcore::encode_message(message));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

PackedByteArray HexcoreSession::encode_hello(const String& display_name,
                                             const String& rejoin_token) const {
  try {
    hexcore::NetMessage message;
    message.type = rejoin_token.is_empty() ? hexcore::MsgType::Hello : hexcore::MsgType::Rejoin;
    message.hello.display_name = std::string(display_name.utf8().get_data());
    message.hello.rejoin_token = std::string(rejoin_token.utf8().get_data());
    for (const hexcore::HandshakePack& pack : hexcore::active_handshake_packs()) {
      message.hello.pack_ids.push_back(pack.id);
      message.hello.pack_versions.push_back(pack.version);
      message.hello.pack_hashes.push_back(pack.manifest_hash);
    }
    return to_packed(hexcore::encode_message(message));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

PackedByteArray HexcoreSession::encode_welcome(const String& player_id, int slot,
                                               const String& rejoin_token,
                                               int max_players) const {
  try {
    hexcore::NetMessage message;
    message.type = hexcore::MsgType::Welcome;
    message.welcome.player_id = std::string(player_id.utf8().get_data());
    message.welcome.slot = slot;
    message.welcome.rejoin_token = std::string(rejoin_token.utf8().get_data());
    message.welcome.max_players = max_players;
    return to_packed(hexcore::encode_message(message));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

PackedByteArray HexcoreSession::encode_claim(const String& actor_id) const {
  try {
    hexcore::NetMessage message;
    message.type = hexcore::MsgType::Claim;
    message.claim.actor_id = std::string(actor_id.utf8().get_data());
    return to_packed(hexcore::encode_message(message));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

PackedByteArray HexcoreSession::encode_submit_character(const String& actor_id,
                                                        const String& draft_json) const {
  try {
    hexcore::NetMessage message;
    message.type = hexcore::MsgType::SubmitCharacter;
    message.submit_character.actor_id = std::string(actor_id.utf8().get_data());
    message.submit_character.draft_json = std::string(draft_json.utf8().get_data());
    return to_packed(hexcore::encode_message(message));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

PackedByteArray HexcoreSession::encode_ready(bool ready) const {
  try {
    hexcore::NetMessage message;
    message.type = hexcore::MsgType::Ready;
    message.ready.ready = ready;
    return to_packed(hexcore::encode_message(message));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

PackedByteArray HexcoreSession::encode_intent(const Dictionary& intent) const {
  try {
    hexcore::NetMessage message;
    message.type = hexcore::MsgType::Intent;
    message.intent = intent_from_dict(intent);
    return to_packed(hexcore::encode_message(message));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return PackedByteArray();
  }
}

Dictionary HexcoreSession::message_dict(const hexcore::NetMessage& message) const {
  Dictionary out;
  out["ok"] = true;
  out["type"] = String(hexcore::msg_type_name(message.type));
  if (message.type == hexcore::MsgType::Hello || message.type == hexcore::MsgType::Rejoin) {
    out["display_name"] = String(message.hello.display_name.c_str());
    out["rejoin_token"] = String(message.hello.rejoin_token.c_str());
    out["protocol_version"] = message.hello.protocol_version;
    out["game_version"] = String(message.hello.game_version.c_str());
    Array pack_ids;
    Array pack_versions;
    Array pack_hashes;
    for (std::size_t i = 0; i < message.hello.pack_ids.size(); ++i) {
      pack_ids.push_back(String(message.hello.pack_ids[i].c_str()));
      pack_versions.push_back(String(message.hello.pack_versions[i].c_str()));
      pack_hashes.push_back(String(message.hello.pack_hashes[i].c_str()));
    }
    out["pack_ids"] = pack_ids;
    out["pack_versions"] = pack_versions;
    out["pack_hashes"] = pack_hashes;
  } else if (message.type == hexcore::MsgType::Welcome) {
    out["player_id"] = String(message.welcome.player_id.c_str());
    out["slot"] = message.welcome.slot;
    out["rejoin_token"] = String(message.welcome.rejoin_token.c_str());
    out["max_players"] = message.welcome.max_players;
    out["protocol_version"] = message.welcome.protocol_version;
    out["game_version"] = String(message.welcome.game_version.c_str());
  } else if (message.type == hexcore::MsgType::Claim) {
    out["actor_id"] = String(message.claim.actor_id.c_str());
  } else if (message.type == hexcore::MsgType::SubmitCharacter) {
    out["actor_id"] = String(message.submit_character.actor_id.c_str());
    out["draft_json"] = String(message.submit_character.draft_json.c_str());
  } else if (message.type == hexcore::MsgType::Ready) {
    out["ready"] = message.ready.ready;
  } else if (message.type == hexcore::MsgType::Intent) {
    Dictionary intent;
    intent["type"] = String(hexcore::intent_type_name(message.intent.type));
    intent["actor_id"] = String(message.intent.actor_id.c_str());
    intent["target_id"] = String(message.intent.target_id.c_str());
    intent["action_id"] = String(message.intent.action_id.c_str());
    intent["player_id"] = String(message.intent.player_id.c_str());
    intent["x"] = message.intent.destination.x;
    intent["y"] = message.intent.destination.y;
    intent["aim_x"] = message.intent.aim.x;
    intent["aim_y"] = message.intent.aim.y;
    intent["dest_x_feet"] = message.intent.dest_x_feet;
    intent["dest_y_feet"] = message.intent.dest_y_feet;
    intent["world_destination"] = message.intent.world_destination;
    out["intent"] = intent;
  } else if (message.type == hexcore::MsgType::IntentAck) {
    out["accepted"] = message.ack.ok;
    out["error"] = String(message.ack.error.c_str());
  } else if (message.type == hexcore::MsgType::Snapshot) {
    out["state"] = view_dict(message.snapshot);
  } else if (message.type == hexcore::MsgType::Delta) {
    out["state"] = view_dict(message.delta);
  } else if (message.type == hexcore::MsgType::Error) {
    out["ok"] = false;
    out["error"] = String(message.error.message.c_str());
  }
  return out;
}

Dictionary HexcoreSession::decode_message(const PackedByteArray& bytes) const {
  try {
    return message_dict(hexcore::decode_message(from_packed(bytes)));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreSession::handle_client_bytes(const String& player_id,
                                               const PackedByteArray& bytes) {
  if (!session_) {
    return fail("session not started");
  }
  try {
    const hexcore::NetMessage incoming = hexcore::decode_message(from_packed(bytes));
    const hexcore::NetMessage reply =
        session_->handle_client_message(std::string(player_id.utf8().get_data()), incoming);
    return message_dict(reply);
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return fail(String(ex.what()));
  }
}

bool HexcoreSession::is_playing() const {
  return session_ && session_->phase() == hexcore::SessionPhase::Playing;
}

bool HexcoreSession::is_paused() const { return session_ && session_->paused(); }

String HexcoreSession::get_host_player_id() const {
  return session_ ? String(session_->host_player_id().c_str()) : String();
}

int HexcoreSession::get_max_players() const { return session_ ? session_->max_players() : 0; }

Array HexcoreSession::drain_outbox(const String& player_id) {
  Array out;
  if (!session_) {
    return out;
  }
  try {
    for (const hexcore::NetMessage& message :
         session_->drain_outbox(std::string(player_id.utf8().get_data()))) {
      if (message.type == hexcore::MsgType::Snapshot) {
        out.push_back(to_packed(hexcore::encode_message(message)));
      } else if (message.type == hexcore::MsgType::Delta) {
        out.push_back(to_packed(hexcore::encode_message(message)));
      }
    }
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreSession: ") + ex.what());
    return out;
  }
}

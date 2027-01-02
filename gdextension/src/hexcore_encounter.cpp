// SPDX-License-Identifier: Apache-2.0
#include "dialogue_presentation.h"
#include "hexcore_encounter.h"

#include "hexcore/actor.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/content.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/error.hpp"
#include "hexcore/cover.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/immersion.hpp"
#include "hexcore/narrative.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/shop.hpp"
#include "hexcore/sounds.hpp"
#include "hexcore/spell_vfx.hpp"
#include "hexcore/vision.hpp"
#include "hexcore/campaign.hpp"
#include "hexcore/areas.hpp"
#include "hexcore/runtime.hpp"
#include "hexcore/files.hpp"

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <filesystem>

using namespace godot;

void HexcoreEncounter::_bind_methods() {
  ADD_SIGNAL(MethodInfo("started", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("ended", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("turn_started", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("trigger_fired", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("door_opened", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("door_closed", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("dialogue_started", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("transition_requested", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("room_changed", PropertyInfo(Variant::STRING, "room_id"),
                        PropertyInfo(Variant::STRING, "room_name")));
  ADD_SIGNAL(MethodInfo("surface_created", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("surface_changed", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("surface_cleared", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("location_changed", PropertyInfo(Variant::STRING, "region_name"),
                        PropertyInfo(Variant::STRING, "sub_area_name"),
                        PropertyInfo(Variant::BOOL, "is_interior")));
  ADD_SIGNAL(MethodInfo("interior_entered", PropertyInfo(Variant::STRING, "sub_area_id"),
                        PropertyInfo(Variant::STRING, "roof_group")));
  ADD_SIGNAL(MethodInfo("interior_exited", PropertyInfo(Variant::STRING, "sub_area_id"),
                        PropertyInfo(Variant::STRING, "roof_group")));
  ADD_SIGNAL(MethodInfo("action_economy_changed", PropertyInfo(Variant::STRING, "actor_id"),
                        PropertyInfo(Variant::BOOL, "action_available"),
                        PropertyInfo(Variant::BOOL, "bonus_available"),
                        PropertyInfo(Variant::INT, "movement_remaining"),
                        PropertyInfo(Variant::INT, "speed"),
                        PropertyInfo(Variant::BOOL, "reaction_available")));
  ClassDB::bind_method(D_METHOD("registered_areas"), &HexcoreEncounter::registered_areas);
  ClassDB::bind_method(D_METHOD("fire_trigger", "trigger_id", "detail"), &HexcoreEncounter::fire_trigger);
  ClassDB::bind_method(D_METHOD("open_door", "door_id"), &HexcoreEncounter::open_door);
  ClassDB::bind_method(D_METHOD("close_door", "door_id"), &HexcoreEncounter::close_door);
  ClassDB::bind_method(D_METHOD("request_transition", "link_id", "target_area"),
                       &HexcoreEncounter::request_transition);
  ClassDB::bind_method(D_METHOD("start_in_place_combat", "reason", "radius_feet"),
                       &HexcoreEncounter::start_in_place_combat);
  ClassDB::bind_method(D_METHOD("derive_grid", "min_x", "min_z", "max_x", "max_z"),
                       &HexcoreEncounter::derive_grid);
  ClassDB::bind_method(D_METHOD("add_blocked_cells", "cells"),
                       &HexcoreEncounter::add_blocked_cells);
  ClassDB::bind_method(D_METHOD("add_elevation_cells", "cells"),
                       &HexcoreEncounter::add_elevation_cells);
  ClassDB::bind_method(D_METHOD("register_sub_area", "area"),
                       &HexcoreEncounter::register_sub_area);
  ClassDB::bind_method(D_METHOD("get_location"), &HexcoreEncounter::get_location);
  ClassDB::bind_method(D_METHOD("get_active_chunks", "chunk_size_feet", "radius_chunks"),
                       &HexcoreEncounter::get_active_chunks);
  ClassDB::bind_method(D_METHOD("set_formation", "formation"),
                       &HexcoreEncounter::set_formation);
  ClassDB::bind_method(D_METHOD("preview_move", "actor_id", "x", "y"),
                       &HexcoreEncounter::preview_move);
  ClassDB::bind_method(D_METHOD("preview_attack", "actor_id", "target_id", "attack_name"),
                       &HexcoreEncounter::preview_attack);
  ClassDB::bind_method(D_METHOD("submit_shove", "actor_id", "target_id"),
                       &HexcoreEncounter::submit_shove);
  ClassDB::bind_method(D_METHOD("submit_throw", "actor_id", "target_id", "item_ref"),
                       &HexcoreEncounter::submit_throw);
  ClassDB::bind_method(D_METHOD("preview_throw", "actor_id", "target_id", "item_ref"),
                       &HexcoreEncounter::preview_throw);
  ClassDB::bind_method(D_METHOD("submit_jump", "actor_id", "x", "y"),
                       &HexcoreEncounter::submit_jump);
  ClassDB::bind_method(D_METHOD("start_sample", "data_root", "seed"),
                       &HexcoreEncounter::start_sample);
  ClassDB::bind_method(D_METHOD("start_encounter", "data_root", "encounter_path", "seed"),
                       &HexcoreEncounter::start_encounter);
  ClassDB::bind_method(D_METHOD("start_campaign", "data_root", "campaign_path", "seed"),
                       &HexcoreEncounter::start_campaign);
  ClassDB::bind_method(D_METHOD("continue_game", "data_root", "save_path", "seed"),
                       &HexcoreEncounter::continue_game);
  ClassDB::bind_method(D_METHOD("start_default_combat", "data_root", "seed"),
                       &HexcoreEncounter::start_default_combat);
  ClassDB::bind_method(D_METHOD("start_combat_sample", "data_root", "seed"),
                       &HexcoreEncounter::start_combat_sample);
  ClassDB::bind_method(D_METHOD("save_game", "path"), &HexcoreEncounter::save_game);
  ClassDB::bind_method(D_METHOD("load_game", "path"), &HexcoreEncounter::load_game);
  ClassDB::bind_method(D_METHOD("has_campaign"), &HexcoreEncounter::has_campaign);
  ClassDB::bind_method(D_METHOD("claim_xp"), &HexcoreEncounter::claim_xp);
  ClassDB::bind_method(D_METHOD("apply_party_sheets", "paths"),
                       &HexcoreEncounter::apply_party_sheets);
  ClassDB::bind_method(D_METHOD("apply_leveled_sheet", "actor_id", "sheet_json"),
                       &HexcoreEncounter::apply_leveled_sheet);
  ClassDB::bind_method(D_METHOD("get_state"), &HexcoreEncounter::get_state);
  ClassDB::bind_method(D_METHOD("get_reachable", "actor_id"),
                       &HexcoreEncounter::get_reachable);
  ClassDB::bind_method(D_METHOD("submit_move", "actor_id", "x", "y"),
                       &HexcoreEncounter::submit_move);
  ClassDB::bind_method(
      D_METHOD("submit_explore_move", "actor_id", "player_id", "x_feet", "y_feet"),
      &HexcoreEncounter::submit_explore_move);
  ClassDB::bind_method(D_METHOD("submit_select_leader", "actor_id", "player_id"),
                       &HexcoreEncounter::submit_select_leader);
  ClassDB::bind_method(D_METHOD("submit_claim", "actor_id", "player_id"),
                       &HexcoreEncounter::submit_claim);
  ClassDB::bind_method(D_METHOD("advance_time", "hours"), &HexcoreEncounter::advance_time);
  ClassDB::bind_method(D_METHOD("advance_exploration", "seconds"),
                       &HexcoreEncounter::advance_exploration);
  ClassDB::bind_method(D_METHOD("submit_attack", "actor_id", "target_id", "attack_name"),
                       &HexcoreEncounter::submit_attack);
  ClassDB::bind_method(
      D_METHOD("submit_cast", "actor_id", "spell_id", "target_id", "aim_x", "aim_y"),
      &HexcoreEncounter::submit_cast);
  ClassDB::bind_method(D_METHOD("submit_cast_slot", "actor_id", "spell_id", "target_id", "aim_x",
                                "aim_y", "slot_level"),
                       &HexcoreEncounter::submit_cast_slot);
  ClassDB::bind_method(D_METHOD("submit_simple", "actor_id", "action"),
                       &HexcoreEncounter::submit_simple);
  ClassDB::bind_method(D_METHOD("submit_intent_dict", "intent"),
                       &HexcoreEncounter::submit_intent_dict);
  ClassDB::bind_method(D_METHOD("force_door", "door_id", "method", "actor_id"),
                       &HexcoreEncounter::force_door);
  ClassDB::bind_method(D_METHOD("set_connected_players", "players", "host_player_id"),
                       &HexcoreEncounter::set_connected_players);
  ClassDB::bind_method(D_METHOD("submit_reaction", "actor_id", "accept"),
                       &HexcoreEncounter::submit_reaction);
  ClassDB::bind_method(D_METHOD("spell_approach", "actor_id", "spell_id", "target_id"),
                       &HexcoreEncounter::spell_approach);
  ClassDB::bind_method(D_METHOD("get_cover", "attacker_id", "target_id"),
                       &HexcoreEncounter::get_cover);
  ClassDB::bind_method(D_METHOD("has_line_of_sight", "attacker_id", "target_id"),
                       &HexcoreEncounter::has_line_of_sight);
  ClassDB::bind_method(D_METHOD("dev_enter_room", "room_id"),
                       &HexcoreEncounter::dev_enter_room);
  ClassDB::bind_method(D_METHOD("run_ai"), &HexcoreEncounter::run_ai);
  ClassDB::bind_method(D_METHOD("get_combat_log"), &HexcoreEncounter::get_combat_log);
  ClassDB::bind_method(D_METHOD("get_dice_log"), &HexcoreEncounter::get_dice_log);
  ClassDB::bind_method(D_METHOD("get_gameplay_events"), &HexcoreEncounter::get_gameplay_events);
  ClassDB::bind_method(D_METHOD("get_spell_events"), &HexcoreEncounter::get_spell_events);
  ClassDB::bind_method(D_METHOD("get_linger_zones"), &HexcoreEncounter::get_linger_zones);
  ClassDB::bind_method(D_METHOD("get_surfaces"), &HexcoreEncounter::get_surfaces);
  ClassDB::bind_method(D_METHOD("create_surface", "surface_id", "cells", "duration_rounds", "save_dc"),
                       &HexcoreEncounter::create_surface);
  ClassDB::bind_method(D_METHOD("clear_surface", "cells"), &HexcoreEncounter::clear_surface);
  ClassDB::bind_method(D_METHOD("resolve_spell_vfx", "spell_id"), &HexcoreEncounter::resolve_spell_vfx);
  ClassDB::bind_method(D_METHOD("spell_area_cells", "spell_id", "origin_x", "origin_y", "aim_x", "aim_y"),
                       &HexcoreEncounter::spell_area_cells);
  ClassDB::bind_method(D_METHOD("resolve_sound", "event"), &HexcoreEncounter::resolve_sound);
}

HexcoreEncounter::HexcoreEncounter() = default;

void HexcoreEncounter::bind_live() { live_ = true; }

hexcore::DiceEngine* HexcoreEncounter::dice_engine() {
  if (live_) {
    return &hexcore::live_runtime().dice();
  }
  return dice_.get();
}

hexcore::Encounter* HexcoreEncounter::encounter_ptr() { return encounter_.get(); }

namespace {
hexcore::DiceEngine& prepare_dice(bool live, std::unique_ptr<hexcore::DiceEngine>& dice, int64_t seed) {
  if (live) {
    hexcore::live_runtime().reseed(static_cast<std::uint64_t>(seed));
    return hexcore::live_runtime().dice();
  }
  dice = std::make_unique<hexcore::DiceEngine>(static_cast<std::uint64_t>(seed));
  return *dice;
}
}  // namespace

Dictionary HexcoreEncounter::fail(const String& error) const {
  Dictionary result;
  result["ok"] = false;
  result["error"] = error;
  return result;
}

Dictionary HexcoreEncounter::result_dict(const hexcore::IntentResult& result) const {
  Dictionary out;
  out["ok"] = result.ok;
  out["error"] = String(result.error.c_str());
  return out;
}

Dictionary HexcoreEncounter::start_encounter(const String& data_root, const String& encounter_path,
                                            int64_t seed) {
  try {
    data_root_ = hexcore::play_data_root(std::string(data_root.utf8().get_data()));
    hexcore::DiceEngine& dice = prepare_dice(live_, dice_, seed);
    encounter_ = std::make_unique<hexcore::Encounter>(dice);
    campaign_ = std::make_unique<hexcore::CampaignSession>(dice, *encounter_);
    if (encounter_path.is_empty()) {
      return fail("encounter or campaign path is required");
    }
    const std::string relative = std::string(encounter_path.utf8().get_data());
    if (relative.find("campaigns/") != std::string::npos) {
      campaign_->start(data_root_, relative);
    } else {
      campaign_->start_single_encounter(data_root_, relative);
    }
    const std::filesystem::path root(data_root_);
    const std::string schema_root = hexcore::resolve_runtime_schema_root(data_root_);
    const std::string rules_path = hexcore::resolve_rules_path(data_root_);
    catalog_ = hexcore::load_creation_catalog(data_root_, schema_root, rules_path);
    catalog_loaded_ = true;
    if (live_) {
      hexcore::live_runtime().load_catalog(data_root_, schema_root, rules_path);
    }
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::start_campaign(const String& data_root, const String& campaign_path,
                                           int64_t seed) {
  if (campaign_path.is_empty()) {
    return fail("campaign path is required");
  }
  return start_encounter(data_root, campaign_path, seed);
}

Dictionary HexcoreEncounter::start_sample(const String& data_root, int64_t seed) {
  (void)data_root;
  (void)seed;
  return fail("start_sample requires an explicit campaign path; call start_campaign");
}

Dictionary HexcoreEncounter::continue_game(const String& data_root, const String& save_path,
                                          int64_t seed) {
  try {
    data_root_ = hexcore::play_data_root(std::string(data_root.utf8().get_data()));
    hexcore::DiceEngine& dice = prepare_dice(live_, dice_, seed);
    encounter_ = std::make_unique<hexcore::Encounter>(dice);
    campaign_ = std::make_unique<hexcore::CampaignSession>(dice, *encounter_);
    const String resolved = ProjectSettings::get_singleton()->globalize_path(save_path);
    const hexcore::MountedPack mount = hexcore::active_mount();
    if (mount.campaign_relative.empty()) {
      return fail("continue_game requires a mounted campaign pack");
    }
    campaign_->continue_from_save(data_root_, mount.campaign_relative,
                                  std::string(resolved.utf8().get_data()));
    const std::filesystem::path root(data_root_);
    const std::string schema_root = hexcore::resolve_runtime_schema_root(data_root_);
    const std::string rules_path = hexcore::resolve_rules_path(data_root_);
    catalog_ = hexcore::load_creation_catalog(data_root_, schema_root, rules_path);
    catalog_loaded_ = true;
    if (live_) {
      hexcore::live_runtime().load_catalog(data_root_, schema_root, rules_path);
    }
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::save_game(const String& path) {
  if (!campaign_) {
    return fail("encounter has not started");
  }
  try {
    const String resolved = ProjectSettings::get_singleton()->globalize_path(path);
    campaign_->save_to_file(std::string(resolved.utf8().get_data()));
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::load_game(const String& path) {
  if (!campaign_) {
    return fail("encounter has not started");
  }
  try {
    const String resolved = ProjectSettings::get_singleton()->globalize_path(path);
    campaign_->load_from_file(std::string(resolved.utf8().get_data()));
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

bool HexcoreEncounter::has_campaign() const {
  return campaign_ != nullptr && campaign_->active();
}

Dictionary HexcoreEncounter::claim_xp() {
  if (!encounter_) {
    return fail("encounter has not started");
  }
  try {
    Dictionary result;
    result["ok"] = true;
    result["xp_share"] = encounter_->pending_xp_share();
    result["xp_ready"] = encounter_->xp_ready();
    encounter_->mark_xp_claimed();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::apply_party_sheets(const Array& paths) {
  if (!encounter_ || !catalog_loaded_) {
    return fail("encounter has not started");
  }
  try {
    std::vector<std::string> party_ids;
    for (const hexcore::Actor& actor : encounter_->actors()) {
      if (actor.side == hexcore::Side::Party) {
        party_ids.push_back(actor.id);
      }
    }
    if (paths.size() > static_cast<int>(party_ids.size())) {
      return fail("party has more sheets than encounter slots");
    }
    for (int i = 0; i < paths.size(); ++i) {
      const String raw = String(paths[i]);
      const String resolved = ProjectSettings::get_singleton()->globalize_path(raw);
      hexcore::CharacterSheet sheet =
          hexcore::load_sheet_file(std::string(resolved.utf8().get_data()));
      hexcore::CreationResult checked = hexcore::validate_sheet(sheet, catalog_);
      if (!checked.ok) {
        std::string error = "invalid character sheet";
        if (!checked.errors.empty()) {
          error = checked.errors.front();
        }
        return fail(String(error.c_str()));
      }
      encounter_->replace_party_character(
          party_ids[static_cast<std::size_t>(i)],
          hexcore::character_from_sheet(checked.sheet, catalog_));
      if (campaign_) {
        campaign_->remember_party_sheet(party_ids[static_cast<std::size_t>(i)],
                                        hexcore::sheet_to_json(checked.sheet));
      }
      hexcore::Actor* spawned =
          encounter_->find_actor(party_ids[static_cast<std::size_t>(i)]);
      if (spawned != nullptr) {
        spawned->hp = checked.sheet.hp;
        spawned->xp = checked.sheet.xp;
        spawned->level = checked.sheet.level;
      }
    }
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::apply_leveled_sheet(const String& actor_id, const String& sheet_json) {
  if (!encounter_ || !catalog_loaded_) {
    return fail("encounter has not started");
  }
  try {
    hexcore::CharacterSheet parsed =
        hexcore::sheet_from_json(std::string(sheet_json.utf8().get_data()));
    hexcore::CreationResult checked = hexcore::validate_sheet(parsed, catalog_);
    if (!checked.ok) {
      std::string error = "invalid character sheet";
      if (!checked.errors.empty()) {
        error = checked.errors.front();
      }
      return fail(String(error.c_str()));
    }
    encounter_->apply_leveled_character(std::string(actor_id.utf8().get_data()),
                                        hexcore::character_from_sheet(checked.sheet, catalog_),
                                        checked.sheet.xp);
    if (campaign_) {
      campaign_->remember_party_sheet(std::string(actor_id.utf8().get_data()),
                                      hexcore::sheet_to_json(checked.sheet));
    }
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::start_combat_sample(const String& data_root, int64_t seed) {
  return start_default_combat(data_root, seed);
}

Dictionary HexcoreEncounter::start_default_combat(const String& data_root, int64_t seed) {
  try {
    hexcore::DiceEngine& dice = prepare_dice(live_, dice_, seed);
    encounter_ = std::make_unique<hexcore::Encounter>(dice);
    data_root_ = std::string(data_root.utf8().get_data());
    campaign_.reset();
    encounter_->load_from_data_root(data_root_);
    encounter_->start();
    encounter_->set_prompt_reactions(true);
    const std::filesystem::path root(data_root_);
    const std::string schema_root = hexcore::resolve_runtime_schema_root(data_root_);
    const std::string rules_path = hexcore::resolve_rules_path(data_root_);
    catalog_ = hexcore::load_creation_catalog(data_root_, schema_root, rules_path);
    catalog_loaded_ = true;
    if (live_) {
      hexcore::live_runtime().load_catalog(data_root_, schema_root, rules_path);
    }
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::get_state() const {
  Dictionary state;
  if (!encounter_) {
    state["ok"] = false;
    return state;
  }
  try {
  state["ok"] = true;
  state["round"] = encounter_->round();
  state["finished"] = encounter_->finished();
  state["winner"] = String(encounter_->winner().c_str());
  state["width"] = encounter_->map().width;
  state["height"] = encounter_->map().height;
  state["mode"] = String(hexcore::play_mode_name(encounter_->mode()));
  state["leader"] = String(encounter_->leader_id().c_str());
  state["ambient"] = String(hexcore::ambient_light_name(encounter_->ambient()));
  state["join_radius_feet"] = encounter_->join_radius_feet();
  state["combat_active"] = encounter_->combat_active();
  state["encounter_id"] = String(encounter_->encounter_id().c_str());
  state["encounter_name"] = String(encounter_->encounter_name().c_str());
  state["map_scene"] = String(encounter_->map_scene().c_str());
  state["current_room"] = campaign_ ? String(campaign_->current_room().c_str()) : String();
  if (campaign_) {
    state["world_seed"] = static_cast<int64_t>(campaign_->world_seed());
  }
  if (encounter_->generated_dungeon().has_value()) {
    const hexcore::GeneratedDungeon& gen = *encounter_->generated_dungeon();
    Dictionary proc;
    proc["seed"] = String(std::to_string(gen.seed).c_str());
    proc["width"] = gen.width;
    proc["height"] = gen.height;
    proc["entrance"] = Vector2i(gen.entrance.x, gen.entrance.y);
    proc["exit"] = Vector2i(gen.exit.x, gen.exit.y);
    Array return_door;
    for (const auto& cell : gen.return_door_cells) {
      return_door.push_back(Vector2i(cell.first, cell.second));
    }
    proc["return_door"] = return_door;
    Array rooms;
    for (const hexcore::DungeonRoom& r : gen.rooms) {
      Dictionary rd;
      rd["id"] = r.id;
      rd["x"] = r.x;
      rd["y"] = r.y;
      rd["width"] = r.width;
      rd["height"] = r.height;
      rd["role"] = String(hexcore::dungeon_room_role_name(r.role).c_str());
      rd["name"] = String(r.name.c_str());
      rooms.push_back(rd);
    }
    proc["rooms"] = rooms;
    Array corridors;
    for (const hexcore::DungeonCorridor& c : gen.corridors) {
      Dictionary cd;
      cd["from_room"] = c.from_room;
      cd["to_room"] = c.to_room;
      cd["is_loop"] = c.is_loop;
      Array ccells;
      for (const hexcore::GridPos& p : c.cells) {
        ccells.push_back(Vector2i(p.x, p.y));
      }
      cd["cells"] = ccells;
      corridors.push_back(cd);
    }
    proc["corridors"] = corridors;
    Array doorways;
    for (const hexcore::GridPos& p : gen.doorways) {
      doorways.push_back(Vector2i(p.x, p.y));
    }
    proc["doorways"] = doorways;
    state["procedural_dungeon"] = proc;
  }
  {
    const hexcore::ImmersionDef immersion =
        campaign_ ? campaign_->current_immersion() : encounter_->immersion();
    Dictionary block;
    block["ambient"] = String(immersion.ambient.c_str());
    block["music"] = String(immersion.music.c_str());
    block["read_aloud"] = String(immersion.read_aloud.c_str());
    Dictionary camera;
    camera["enabled"] = immersion.camera.enabled;
    camera["pan"] = immersion.camera.pan;
    camera["duration"] = immersion.camera.duration;
    camera["skippable"] = immersion.camera.skippable;
    block["camera"] = camera;
    Dictionary lighting;
    lighting["ambient_color"] = String(immersion.lighting.ambient_color.c_str());
    lighting["ambient_energy"] = immersion.lighting.ambient_energy;
    lighting["fog_enabled"] = immersion.lighting.fog_enabled;
    lighting["fog_color"] = String(immersion.lighting.fog_color.c_str());
    lighting["fog_density"] = immersion.lighting.fog_density;
    lighting["volumetric"] = immersion.lighting.volumetric;
    lighting["volumetric_density"] = immersion.lighting.volumetric_density;
    block["lighting"] = lighting;
    state["immersion"] = block;
  }
  {
    Array events;
    for (const hexcore::GameplayEvent& event : encounter_->gameplay_events()) {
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
  state["spell_events"] = get_spell_events();
  state["linger_zones"] = get_linger_zones();
  state["surfaces"] = get_surfaces();
  state["campaign_id"] = campaign_ ? String(campaign_->campaign_id().c_str()) : String();
  state["current_room_name"] = campaign_ ? String(campaign_->current_room_name().c_str()) : String();
  state["region_name"] = String(encounter_->region_name().c_str());
  state["sub_area_id"] = String(encounter_->current_sub_area_id().c_str());
  state["sub_area_name"] = String(encounter_->current_sub_area_name().c_str());
  state["in_interior"] = encounter_->in_interior();
  state["formation"] = String(encounter_->formation().c_str());
  {
    Array roofs;
    for (const std::string& rg : encounter_->active_roof_groups()) {
      roofs.push_back(String(rg.c_str()));
    }
    state["active_roof_groups"] = roofs;
  }
  Array doors;
  if (campaign_) {
    auto room_display_name = [&](const std::string& room_id) -> std::string {
      for (const hexcore::CampaignRoom& r : campaign_->campaign().rooms) {
        if (r.id == room_id) {
          return r.name.empty() ? r.id : r.name;
        }
      }
      return room_id;
    };
    for (const hexcore::CampaignDoor& def : campaign_->campaign().doors) {
      if (def.from_room != campaign_->current_room()) {
        continue;
      }
      auto it = campaign_->door_states().find(def.id);
      const bool closed = it != campaign_->door_states().end() ? it->second.closed : def.closed;
      const bool locked = it != campaign_->door_states().end() ? it->second.locked : def.locked;
      const bool revealed = it != campaign_->door_states().end() ? it->second.revealed : !def.hidden;
      Dictionary entry;
      entry["id"] = String(def.id.c_str());
      entry["closed"] = closed;
      entry["locked"] = locked;
      entry["revealed"] = revealed;
      const hexcore::CampaignDoorDestination destination = campaign_->door_destination(def);
      entry["to_room"] = String(destination.room.c_str());
      const std::string dest_name = room_display_name(destination.room);
      entry["to_room_name"] = String(dest_name.c_str());
      std::string door_name = def.name.empty() ? dest_name : def.name;
      if (destination.room != def.to_room && def.name == room_display_name(def.to_room)) {
        door_name = dest_name;
      }
      entry["name"] = String(door_name.c_str());
      Array cells;
      for (const auto& cell : def.cells) {
        cells.push_back(Vector2i(cell.first, cell.second));
      }
      entry["cells"] = cells;
      doors.push_back(entry);
    }
  }
  state["doors"] = doors;
  Array area_doors;
  Array hidden_area_cells;
  for (const hexcore::AreaDoorRuntime& door : encounter_->area_doors()) {
    Dictionary entry;
    entry["id"] = String(door.def.id.c_str());
    entry["name"] = String(door.def.name.c_str());
    entry["closed"] = door.closed;
    entry["locked"] = door.locked;
    entry["revealed"] = door.revealed;
    Array cells;
    for (const auto& cell : door.def.cells) {
      cells.push_back(Vector2i(cell.first, cell.second));
    }
    entry["cells"] = cells;
    Array area;
    for (const auto& cell : door.def.area) {
      area.push_back(Vector2i(cell.first, cell.second));
      if (!door.revealed && door.closed) {
        hidden_area_cells.push_back(Vector2i(cell.first, cell.second));
      }
    }
    entry["area"] = area;
    area_doors.push_back(entry);
  }
  state["area_doors"] = area_doors;
  state["hidden_area_cells"] = hidden_area_cells;
  state["xp_share"] = encounter_->pending_xp_share();
  state["xp_ready"] = encounter_->xp_ready();
  const hexcore::WorldPos zone = encounter_->combat_zone_center();
  state["zone_x_feet"] = zone.x;
  state["zone_y_feet"] = zone.y;

  Array blocked;
  Array difficult;
  for (int y = 0; y < encounter_->map().height; ++y) {
    for (int x = 0; x < encounter_->map().width; ++x) {
      const hexcore::GridPos pos{x, y};
      if (encounter_->map().is_blocked(pos)) {
        blocked.push_back(Vector2i(x, y));
      }
      if (encounter_->map().is_difficult(pos)) {
        difficult.push_back(Vector2i(x, y));
      }
    }
  }
  state["blocked"] = blocked;
  state["difficult"] = difficult;

  Array lights;
  for (const hexcore::LightSource& light : encounter_->lights()) {
    Dictionary entry;
    entry["id"] = String(light.id.c_str());
    entry["kind"] = String(light.kind.c_str());
    entry["x_feet"] = light.position.x;
    entry["y_feet"] = light.position.y;
    entry["bright_feet"] = light.bright_feet;
    entry["dim_feet"] = light.dim_feet;
    lights.push_back(entry);
  }
  state["lights"] = lights;

  const std::uint64_t fog_rev = encounter_->fog_revision();
  const std::string cur_room = campaign_ ? campaign_->current_room() : std::string();
  const std::string cur_enc_id = encounter_->encounter_id();
  if (cached_fog_encounter_ != encounter_.get() || cached_fog_revision_ != fog_rev ||
      cached_fog_room_ != cur_room || cached_fog_encounter_id_ != cur_enc_id ||
      cached_fog_.is_empty()) {
    Array fog;
    for (int y = 0; y < encounter_->map().height; ++y) {
      for (int x = 0; x < encounter_->map().width; ++x) {
        Dictionary cell;
        cell["x"] = x;
        cell["y"] = y;
        const hexcore::FogState fog_state = encounter_->party_fog_at(hexcore::GridPos{x, y});
        cell["state"] = fog_state == hexcore::FogState::Visible
                            ? "visible"
                            : (fog_state == hexcore::FogState::Explored ? "explored" : "unseen");
        fog.push_back(cell);
      }
    }
    cached_fog_ = fog;
    cached_fog_encounter_ = encounter_.get();
    cached_fog_revision_ = fog_rev;
    cached_fog_room_ = cur_room;
    cached_fog_encounter_id_ = cur_enc_id;
  }
  state["fog_revision"] = static_cast<int64_t>(fog_rev);
  state["fog"] = cached_fog_;

  Array anchors;
  for (const hexcore::WorldPos& anchor : encounter_->combat_zone_anchors()) {
    Dictionary point;
    point["x_feet"] = anchor.x;
    point["y_feet"] = anchor.y;
    anchors.push_back(point);
  }
  state["zone_anchors"] = anchors;

  Array actors;
  for (const hexcore::Actor& actor : encounter_->actors()) {
    Dictionary entry;
    entry["id"] = String(actor.id.c_str());
    entry["name"] = String(actor.name.c_str());
    entry["side"] = hexcore::side_name_for(actor);
    entry["is_npc"] = actor.is_npc;
    entry["disposition"] = String(actor.disposition.c_str());
    entry["dialogue"] = String(actor.dialogue_id.c_str());
    entry["ambient"] = actor.ambient;
    entry["pose"] = String(actor.pose.c_str());
    entry["facing"] = actor.facing_yaw;
    entry["hp"] = actor.hp;
    entry["max_hp"] = actor.max_hp;
    entry["death_successes"] = actor.death_successes;
    entry["death_failures"] = actor.death_failures;
    entry["spell_save_dc"] = actor.spellcasting.save_dc;
    entry["spell_attack_bonus"] = actor.spellcasting.attack_bonus;
    entry["proficiency_bonus"] = actor.proficiency();
    entry["xp"] = actor.xp;
    entry["level"] = actor.level;
    entry["can_level_up"] = actor.level < 20 && actor.xp >= hexcore::xp_for_level(actor.level + 1);
    entry["ac"] = actor.armor_class;
    entry["x"] = actor.position.x;
    entry["y"] = actor.position.y;
    entry["world_x_feet"] = actor.world.x;
    entry["world_y_feet"] = actor.world.y;
    float path_feet = 0.0f;
    hexcore::WorldPos path_prev = actor.world;
    for (const hexcore::WorldPos& waypoint : actor.explore_path) {
      path_feet += hexcore::distance_feet(path_prev, waypoint);
      path_prev = waypoint;
    }
    entry["explore_path_feet"] = path_feet;
    entry["in_combat"] = actor.in_combat;
    entry["darkvision"] = actor.darkvision_feet;
    entry["view_distance"] = actor.view_distance_feet;
    entry["hidden"] = actor.hidden;
    entry["grayscale"] = actor.grayscale_sight;
    entry["visible"] = encounter_->party_can_see_actor(actor);
    entry["light"] = String(hexcore::light_level_name(encounter_->light_at_actor(actor)));
    entry["control"] = String(hexcore::control_kind_name(actor.control.kind));
    entry["player_id"] = String(actor.control.player_id.c_str());
    entry["follow"] = String(actor.follow_target_id.c_str());
    entry["speed"] = actor.speed;
    entry["movement"] = actor.movement_remaining;
    entry["action"] = actor.action_available;
    entry["bonus"] = actor.bonus_available;
    entry["reaction"] = actor.reaction_available;
    entry["conscious"] = actor.conscious();
    entry["alive"] = actor.alive();
    entry["prone"] = hexcore::has_condition(actor.conditions, hexcore::Condition::Prone);
    Array conditions;
    for (hexcore::Condition condition : actor.conditions) {
      conditions.push_back(String(hexcore::condition_name(condition)));
    }
    entry["conditions"] = conditions;
    Array attacks;
    Array attack_names;
    for (const hexcore::WeaponAttack& attack : actor.attacks) {
      attack_names.push_back(String(attack.name.c_str()));
      Dictionary info;
      info["name"] = String(attack.name.c_str());
      info["kind"] = String(attack.kind.c_str());
      info["reach"] = attack.reach_feet;
      info["range_normal"] = attack.range_normal;
      info["range_long"] = attack.range_long;
      info["bonus"] = hexcore::weapon_attack_bonus(actor, attack);
      attacks.push_back(info);
    }
    entry["attacks"] = attack_names;
    entry["attack_info"] = attacks;
    entry["armor_note"] = String(actor.armor_note.c_str());
    entry["armor_proficient"] = actor.armor_proficient;
    entry["stealth_disadvantage"] = actor.stealth_disadvantage;
    Dictionary inventory;
    Dictionary equipped;
    equipped["main_hand"] = String(actor.inventory.equipped.main_hand.c_str());
    equipped["off_hand"] = String(actor.inventory.equipped.off_hand.c_str());
    equipped["armor"] = String(actor.inventory.equipped.armor.c_str());
    inventory["equipped"] = equipped;
    Array pack;
    for (const hexcore::ItemStack& stack : actor.inventory.items) {
      Dictionary item;
      item["instance_id"] = String(stack.instance_id.c_str());
      item["item_id"] = String(stack.item_id.c_str());
      item["quantity"] = stack.quantity;
      const hexcore::ItemDef* def = hexcore::find_item(encounter_->items(), stack.item_id);
      item["name"] = def == nullptr ? String(stack.item_id.c_str()) : String(def->name.c_str());
      item["kind"] = def == nullptr ? String("gear") : String(hexcore::item_kind_name(def->kind));
      item["weapon_kind"] = def == nullptr ? String() : String(def->weapon_kind.c_str());
      item["model"] = def == nullptr ? String() : String(def->model.c_str());
      item["model_scale"] = def == nullptr ? 1.0f : def->model_scale;
      pack.push_back(item);
    }
    inventory["items"] = pack;
    entry["inventory"] = inventory;
    entry["copper"] = actor.copper;
    entry["gold_text"] = String(hexcore::format_coins(actor.copper).c_str());
    Array spells;
    for (const std::string& spell : actor.spellcasting.spells) {
      spells.push_back(String(spell.c_str()));
    }
    entry["spells"] = spells;
    entry["spell_attack"] = actor.spellcasting.attack_bonus;
    entry["spell_dc"] = actor.spellcasting.save_dc;
    Array slots;
    for (int slot : actor.slots_remaining) {
      slots.push_back(slot);
    }
    entry["slots"] = slots;
    entry["concentrating"] = String(actor.concentrating_spell.c_str());
    entry["surprised"] = actor.surprised;
    entry["blessed"] = !actor.blessed_by.empty();
    entry["shield"] = actor.shield_bonus;
    entry["hit_dice"] = actor.hit_dice_remaining;
    entry["turned"] = actor.turned;
    entry["race"] = String(actor.race.c_str());
    entry["class"] = String(actor.class_name.c_str());
    Dictionary abilities;
    abilities["str"] = actor.abilities.strength;
    abilities["dex"] = actor.abilities.dexterity;
    abilities["con"] = actor.abilities.constitution;
    abilities["int"] = actor.abilities.intelligence;
    abilities["wis"] = actor.abilities.wisdom;
    abilities["cha"] = actor.abilities.charisma;
    entry["abilities"] = abilities;
    Array skills;
    for (const std::string& skill : actor.skills) {
      skills.push_back(String(skill.c_str()));
    }
    entry["skills"] = skills;
    Array saves;
    for (hexcore::Ability save : actor.save_proficiencies) {
      saves.push_back(String(hexcore::ability_abbrev(save)));
    }
    entry["save_proficiencies"] = saves;
    entry["initiative"] = actor.abilities.modifier(hexcore::Ability::Dexterity);
    Array features;
    for (const std::string& feature : actor.features) {
      features.push_back(String(feature.c_str()));
    }
    entry["features"] = features;
    Array traits;
    for (const std::string& trait : actor.traits) {
      traits.push_back(String(trait.c_str()));
    }
    entry["traits"] = traits;
    entry["size"] = String(actor.size.c_str());
    entry["model"] = String(actor.model.c_str());
    entry["portrait"] = String(actor.portrait.c_str());
    entry["temp_hp"] = actor.temp_hp;
    entry["model_scale"] = actor.model_scale;
    entry["model_width"] = actor.model_width;
    entry["model_tint"] = String(actor.model_tint.c_str());
    Array keep;
    for (const std::string& piece : actor.model_keep) {
      keep.push_back(String(piece.c_str()));
    }
    entry["model_keep"] = keep;
    const hexcore::ItemStack* main_stack =
        hexcore::find_stack(actor.inventory, actor.inventory.equipped.main_hand);
    const hexcore::ItemStack* off_stack =
        hexcore::find_stack(actor.inventory, actor.inventory.equipped.off_hand);
    const hexcore::ItemDef* main_def =
        main_stack == nullptr ? nullptr : hexcore::find_item(encounter_->items(), main_stack->item_id);
    const hexcore::ItemDef* off_def =
        off_stack == nullptr ? nullptr : hexcore::find_item(encounter_->items(), off_stack->item_id);
    entry["held_main_model"] = main_def == nullptr ? String() : String(main_def->model.c_str());
    entry["held_off_model"] = off_def == nullptr ? String() : String(off_def->model.c_str());
    entry["held_main_scale"] = main_def == nullptr ? 1.0f : main_def->model_scale;
    entry["held_off_scale"] = off_def == nullptr ? 1.0f : off_def->model_scale;
    entry["legendary_remaining"] = actor.legendary_remaining;
    entry["legendary_max"] = actor.legendary_max;
    actors.push_back(entry);
  }
  state["actors"] = actors;
  Array containers;
  for (const hexcore::ContainerState& container : encounter_->containers()) {
    if (encounter_->cell_hidden_by_closed_door(hexcore::GridPos{container.x, container.y})) {
      continue;
    }
    Dictionary entry;
    entry["id"] = String(container.id.c_str());
    entry["name"] = String(container.name.c_str());
    entry["scene_node"] = String(container.scene_node.c_str());
    entry["x"] = container.x;
    entry["y"] = container.y;
    entry["opened"] = container.opened;
    Array contents;
    for (const hexcore::ItemStack& stack : container.contents) {
      Dictionary item;
      item["instance_id"] = String(stack.instance_id.c_str());
      item["item_id"] = String(stack.item_id.c_str());
      item["quantity"] = stack.quantity;
      const hexcore::ItemDef* def = hexcore::find_item(encounter_->items(), stack.item_id);
      item["name"] = def == nullptr ? String(stack.item_id.c_str()) : String(def->name.c_str());
      item["model"] = def == nullptr ? String() : String(def->model.c_str());
      contents.push_back(item);
    }
    entry["contents"] = contents;
    containers.push_back(entry);
  }
  state["containers"] = containers;
  Array drops;
  for (const hexcore::WorldDrop& drop : encounter_->drops()) {
    Dictionary entry;
    entry["id"] = String(drop.id.c_str());
    entry["source_id"] = String(drop.source_id.c_str());
    entry["x"] = drop.x;
    entry["y"] = drop.y;
    drops.push_back(entry);
  }
  state["drops"] = drops;
  Dictionary pending;
  pending["active"] = encounter_->pending_reaction().active;
  pending["reactor"] = String(encounter_->pending_reaction().reactor_id.c_str());
  pending["kind"] = String(encounter_->pending_reaction().kind.c_str());
  pending["trigger"] = String(encounter_->pending_reaction().trigger_id.c_str());
  pending["attack"] = String(encounter_->pending_reaction().attack_name.c_str());
  state["pending_reaction"] = pending;

  Array order;
  for (const std::string& id : encounter_->turn_order()) {
    order.push_back(String(id.c_str()));
  }
  state["turn_order"] = order;
  const hexcore::Actor* current = encounter_->current_actor();
  state["current"] = current ? String(current->id.c_str()) : String();
  state["current_side"] = current ? hexcore::side_name_for(*current) : "";
  Dictionary dialogue;
  const hexcore::DialogueView& talk = encounter_->dialogue();
  dialogue["active"] = talk.active;
  dialogue["npc_id"] = String(talk.npc_id.c_str());
  dialogue["npc_name"] = String(talk.npc_name.c_str());
  if (const hexcore::Actor* npc = encounter_->find_actor(talk.npc_id)) {
    dialogue["portrait"] = String(npc->portrait.c_str());
  }
  dialogue["speaker"] = String(talk.speaker.c_str());
  dialogue["text"] = String(talk.text.c_str());
  dialogue["node_id"] = String(talk.node_id.c_str());
  if (talk.active) {
    write_dialogue_presentation(dialogue, talk.presentation);
  }
  dialogue["initiator_player_id"] = String(talk.initiator_player_id.c_str());
  dialogue["initiator_actor_id"] = String(talk.initiator_actor_id.c_str());
  dialogue["last_check"] = String(talk.last_check.c_str());
  Array responses;
  for (const hexcore::DialogueViewResponse& response : talk.responses) {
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
  Dictionary shop;
  const hexcore::ShopView& open_shop = encounter_->shop();
  shop["active"] = open_shop.active;
  shop["id"] = String(open_shop.shop_id.c_str());
  shop["name"] = String(open_shop.name.c_str());
  shop["buyer_id"] = String(open_shop.buyer_id.c_str());
  Array stock;
  for (const hexcore::ShopViewItem& item : open_shop.stock) {
    Dictionary row;
    row["item_id"] = String(item.item_id.c_str());
    row["name"] = String(item.name.c_str());
    row["remaining"] = item.remaining;
    row["infinite"] = item.infinite;
    row["price_copper"] = item.price_copper;
    row["price_text"] = String(item.price_text.c_str());
    const hexcore::ItemDef* def = hexcore::find_item(encounter_->items(), item.item_id);
    row["model"] = def == nullptr ? String() : String(def->model.c_str());
    stock.push_back(row);
  }
  shop["stock"] = stock;
  state["shop"] = shop;
  Dictionary rest;
  const hexcore::RestState& rest_state = encounter_->rest();
  rest["active"] = rest_state.active;
  rest["phase"] = String(rest_state.phase.c_str());
  rest["kind"] = String(rest_state.kind.c_str());
  rest["proposer"] = String(rest_state.proposer_id.c_str());
  rest["permission"] = String(encounter_->rest_permission().c_str());
  rest["hours_since_long_rest"] = encounter_->hours_since_long_rest();
  rest["event"] = String(rest_state.last_event.c_str());
  rest["event_seq"] = rest_state.event_seq;
  Array ready_players;
  for (const auto& ready : rest_state.ready) {
    if (ready.second) {
      ready_players.push_back(String(ready.first.c_str()));
    }
  }
  rest["ready_players"] = ready_players;
  Array waiting_players;
  for (const std::string& player : encounter_->connected_players()) {
    auto found = rest_state.ready.find(player);
    if (found == rest_state.ready.end() || !found->second) {
      waiting_players.push_back(String(player.c_str()));
    }
  }
  rest["waiting_players"] = waiting_players;
  Array hit_dice;
  for (const hexcore::Actor& member : encounter_->party_members()) {
    Dictionary row;
    row["actor_id"] = String(member.id.c_str());
    row["name"] = String(member.name.c_str());
    row["remaining"] = member.hit_dice_remaining;
    auto found = rest_state.hit_dice.find(member.id);
    row["submitted"] = found != rest_state.hit_dice.end();
    row["chosen"] = found == rest_state.hit_dice.end() ? 0 : found->second;
    hit_dice.push_back(row);
  }
  rest["hit_dice"] = hit_dice;
  state["rest"] = rest;
  Array quests;
  for (const auto& quest_entry : encounter_->narrative().quests) {
    Dictionary entry;
    entry["id"] = String(quest_entry.second.quest_id.c_str());
    entry["status"] = String(quest_entry.second.status.c_str());
    entry["stage"] = String(quest_entry.second.stage_id.c_str());
    auto found = encounter_->quests().find(quest_entry.second.quest_id);
    if (found != encounter_->quests().end()) {
      entry["name"] = String(found->second.name.c_str());
      entry["summary"] = String(found->second.summary.c_str());
      for (const hexcore::QuestStage& stage : found->second.stages) {
        if (stage.id == quest_entry.second.stage_id) {
          entry["description"] = String(stage.description.c_str());
          Array objectives;
          for (const hexcore::QuestObjective& objective : stage.objectives) {
            Dictionary obj;
            obj["id"] = String(objective.id.c_str());
            obj["kind"] = String(objective.kind.c_str());
            obj["text"] = String(objective.text.c_str());
            obj["count"] = objective.count;
            auto have = quest_entry.second.objectives.find(objective.id);
            obj["have"] = have == quest_entry.second.objectives.end() ? 0 : have->second;
            objectives.push_back(obj);
          }
          entry["objectives"] = objectives;
        }
      }
    }
    quests.push_back(entry);
  }
  state["quests"] = quests;
  Dictionary flags;
  for (const auto& flag : encounter_->narrative().flags) {
    flags[String(flag.first.c_str())] = String(flag.second.c_str());
  }
  state["flags"] = flags;
  Array traps;
  for (const hexcore::TrapRuntime& trap : encounter_->traps()) {
    Dictionary entry;
    entry["id"] = String(trap.def.id.c_str());
    entry["name"] = String(trap.def.name.c_str());
    entry["detected"] = trap.detected;
    entry["disarmed"] = trap.disarmed;
    entry["triggered"] = trap.triggered;
    entry["scene_node"] = String(trap.def.scene_node.c_str());
    if (!trap.def.cells.empty()) {
      entry["x"] = trap.def.cells.front().first;
      entry["y"] = trap.def.cells.front().second;
    }
    traps.push_back(entry);
  }
  state["traps"] = traps;
  state["ending_complete"] = campaign_ ? campaign_->ending_complete() : false;
  state["ending_title"] = campaign_ ? String(campaign_->ending().title.c_str()) : String();
  state["ending_epilogue"] = campaign_ ? String(campaign_->ending().epilogue.c_str()) : String();
  state["ending_outcome"] = campaign_ ? String(campaign_->ending_outcome().c_str()) : String();
  Array revealed;
  if (campaign_) {
    for (const std::string& id : campaign_->revealed_hidden_doors()) {
      revealed.push_back(String(id.c_str()));
    }
  }
  state["revealed_doors"] = revealed;
  return state;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Array HexcoreEncounter::get_reachable(const String& actor_id) const {
  Array cells;
  if (!encounter_) {
    return cells;
  }
  try {
    for (const auto& cell : encounter_->reachable(std::string(actor_id.utf8().get_data()))) {
      Dictionary entry;
      entry["x"] = cell.first.x;
      entry["y"] = cell.first.y;
      entry["cost"] = cell.second;
      cells.push_back(entry);
    }
    return cells;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return cells;
  }
}

Dictionary HexcoreEncounter::submit_move(const String& actor_id, int x, int y) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::IntentType::Move;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.destination = hexcore::GridPos{x, y};
    return result_dict(encounter_->submit(intent));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_explore_move(const String& actor_id,
                                                 const String& player_id, double x_feet,
                                                 double y_feet) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::IntentType::ExploreMove;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.player_id = std::string(player_id.utf8().get_data());
    intent.world_destination = true;
    intent.dest_x_feet = static_cast<float>(x_feet);
    intent.dest_y_feet = static_cast<float>(y_feet);
    return result_dict(encounter_->submit(intent));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_select_leader(const String& actor_id,
                                                  const String& player_id) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::IntentType::SelectLeader;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.player_id = std::string(player_id.utf8().get_data());
    return result_dict(encounter_->submit(intent));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_claim(const String& actor_id, const String& player_id) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::IntentType::ClaimControl;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.player_id = std::string(player_id.utf8().get_data());
    return result_dict(encounter_->submit(intent));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::advance_exploration(double seconds) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    if (campaign_) {
      campaign_->advance_exploration(static_cast<float>(seconds));
    } else {
      encounter_->advance_exploration(static_cast<float>(seconds));
    }
    emit_live_signals();
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_attack(const String& actor_id, const String& target_id,
                                           const String& attack_name) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::IntentType::Attack;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.target_id = std::string(target_id.utf8().get_data());
    intent.action_id = std::string(attack_name.utf8().get_data());
    Dictionary out = result_dict(campaign_ ? campaign_->submit(intent) : encounter_->submit(intent));
    emit_live_signals();
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_cast(const String& actor_id, const String& spell_id,
                                         const String& target_id, int aim_x, int aim_y) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::IntentType::CastSpell;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.action_id = std::string(spell_id.utf8().get_data());
    intent.target_id = std::string(target_id.utf8().get_data());
    intent.aim = hexcore::GridPos{aim_x, aim_y};
    return result_dict(campaign_ ? campaign_->submit(intent) : encounter_->submit(intent));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_cast_slot(const String& actor_id, const String& spell_id,
                                              const String& target_id, int aim_x, int aim_y,
                                              int slot_level) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::IntentType::CastSpell;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.action_id = std::string(spell_id.utf8().get_data());
    intent.target_id = std::string(target_id.utf8().get_data());
    intent.aim = hexcore::GridPos{aim_x, aim_y};
    intent.slot_level = slot_level;
    return result_dict(encounter_->submit(intent));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_reaction(const String& actor_id, bool accept) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = accept ? hexcore::IntentType::React : hexcore::IntentType::DeclineReaction;
    intent.actor_id = std::string(actor_id.utf8().get_data());
    return result_dict(encounter_->submit(intent));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

bool HexcoreEncounter::has_line_of_sight(const String& attacker_id, const String& target_id) const {
  if (!encounter_) {
    return false;
  }
  return encounter_->has_line_of_sight(
      std::string(attacker_id.utf8().get_data()),
      std::string(target_id.utf8().get_data()));
}

Dictionary HexcoreEncounter::spell_approach(const String& actor_id, const String& spell_id,
                                            const String& target_id) const {
  Dictionary out;
  out["ok"] = false;
  if (!encounter_) {
    return out;
  }
  try {
    const auto cell = encounter_->spell_approach(std::string(actor_id.utf8().get_data()),
                                                 std::string(spell_id.utf8().get_data()),
                                                 std::string(target_id.utf8().get_data()));
    if (cell) {
      out["ok"] = true;
      out["x"] = cell->x;
      out["y"] = cell->y;
    }
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
  }
  return out;
}

Dictionary HexcoreEncounter::get_cover(const String& attacker_id, const String& target_id) const {
  Dictionary out;
  if (!encounter_) {
    out["ok"] = false;
    return out;
  }
  try {
    const hexcore::Cover cover = encounter_->cover_against(std::string(attacker_id.utf8().get_data()),
                                                           std::string(target_id.utf8().get_data()));
    out["ok"] = true;
    out["cover"] = String(hexcore::cover_name(cover));
    out["ac_bonus"] = hexcore::cover_ac_bonus(cover);
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_simple(const String& actor_id, const String& action) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::parse_intent_type(std::string(action.utf8().get_data()));
    intent.actor_id = std::string(actor_id.utf8().get_data());
    intent.action_id = std::string(action.utf8().get_data());
    Dictionary result = result_dict(campaign_ ? campaign_->submit(intent) : encounter_->submit(intent));
    emit_live_signals();
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::force_door(const String& door_id, const String& method,
                                        const String& actor_id) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::IntentResult outcome;
    if (campaign_) {
      outcome = campaign_->force_door(std::string(door_id.utf8().get_data()),
                                      std::string(method.utf8().get_data()),
                                      std::string(actor_id.utf8().get_data()));
    } else {
      hexcore::Actor* actor = encounter_->find_actor(std::string(actor_id.utf8().get_data()));
      if (actor == nullptr) {
        return fail("unknown actor");
      }
      outcome = encounter_->force_area_door(*actor, std::string(door_id.utf8().get_data()),
                                           std::string(method.utf8().get_data()));
    }
    Dictionary result = result_dict(outcome);
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::submit_intent_dict(const Dictionary& intent_dict) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    const String type = intent_dict.get("type", "end_turn");
    intent.type = hexcore::parse_intent_type(std::string(type.utf8().get_data()));
    intent.actor_id = std::string(String(intent_dict.get("actor_id", "")).utf8().get_data());
    intent.target_id = std::string(String(intent_dict.get("target_id", "")).utf8().get_data());
    intent.action_id = std::string(String(intent_dict.get("action_id", "")).utf8().get_data());
    intent.player_id = std::string(String(intent_dict.get("player_id", "")).utf8().get_data());
    intent.item_instance =
        std::string(String(intent_dict.get("item_instance", "")).utf8().get_data());
    intent.slot = std::string(String(intent_dict.get("slot", "")).utf8().get_data());
    intent.quantity = int(intent_dict.get("quantity", 1));
    intent.copper = int(intent_dict.get("copper", 0));
    intent.hit_dice = int(intent_dict.get("hit_dice", 1));
    intent.aim = hexcore::GridPos{int(intent_dict.get("aim_x", intent_dict.get("x", 0))),
                                  int(intent_dict.get("aim_y", intent_dict.get("y", 0)))};
    Dictionary result = result_dict(campaign_ ? campaign_->submit(intent) : encounter_->submit(intent));
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

void HexcoreEncounter::set_connected_players(const PackedStringArray& players,
                                            const String& host_player_id) {
  if (!encounter_) {
    return;
  }
  std::vector<std::string> ids;
  for (int i = 0; i < players.size(); ++i) {
    ids.push_back(std::string(players[i].utf8().get_data()));
  }
  encounter_->set_connected_players(ids, std::string(host_player_id.utf8().get_data()));
}

Dictionary HexcoreEncounter::run_ai() {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    Dictionary result;
    result["ok"] = campaign_ ? campaign_->run_ai_if_needed() : encounter_->run_ai_if_needed();
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Array HexcoreEncounter::get_combat_log() const {
  Array lines;
  if (!encounter_) {
    return lines;
  }
  try {
    for (const hexcore::CombatLogLine& line : encounter_->combat_log()) {
      lines.push_back(String(line.text.c_str()));
    }
    return lines;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return lines;
  }
}

Array HexcoreEncounter::get_gameplay_events() const {
  Array events;
  if (!encounter_) {
    return events;
  }
  try {
    for (const hexcore::GameplayEvent& event : encounter_->gameplay_events()) {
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
    return events;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return events;
  }
}

namespace {

Dictionary spell_event_dict(const hexcore::SpellEvent& event) {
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
  for (const hexcore::GridPos& cell : event.cells) {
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
  return row;
}

Dictionary linger_zone_dict(const hexcore::LingerZone& zone) {
  Dictionary row;
  row["id"] = String(zone.id.c_str());
  row["caster_id"] = String(zone.caster_id.c_str());
  row["spell_id"] = String(zone.spell_id.c_str());
  row["school"] = String(zone.school.c_str());
  row["preset"] = String(zone.preset.c_str());
  row["area"] = String(zone.area.c_str());
  row["area_size_feet"] = zone.area_size_feet;
  row["origin_x"] = zone.origin.x;
  row["origin_y"] = zone.origin.y;
  row["follow_caster"] = zone.follow_caster;
  row["concentration"] = zone.concentration;
  row["rounds_remaining"] = zone.rounds_remaining;
  Array cells;
  for (const hexcore::GridPos& cell : zone.cells) {
    cells.push_back(Vector2i(cell.x, cell.y));
  }
  row["cells"] = cells;
  return row;
}

}  // namespace

Array HexcoreEncounter::get_spell_events() const {
  Array events;
  if (!encounter_) {
    return events;
  }
  try {
    for (const hexcore::SpellEvent& event : encounter_->spell_events()) {
      events.push_back(spell_event_dict(event));
    }
    return events;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return events;
  }
}

Array HexcoreEncounter::get_surfaces() const {
  Array out;
  if (!encounter_) {
    return out;
  }
  for (const hexcore::ActiveSurfaceCell& cell : encounter_->surfaces().all_cells()) {
    Dictionary row;
    row["x"] = cell.x;
    row["y"] = cell.y;
    row["id"] = String(cell.surface_id.c_str());
    row["rounds_remaining"] = cell.rounds_remaining;
    row["save_dc"] = cell.save_dc;
    const hexcore::SurfaceDef* def = encounter_->surfaces().find_def(cell.surface_id);
    if (def != nullptr) {
      row["name"] = String(def->name.c_str());
      row["color"] = String(def->color.c_str());
      row["difficult_terrain"] = def->difficult_terrain;
      row["obscured"] = def->obscured;
    }
    out.push_back(row);
  }
  return out;
}

void HexcoreEncounter::create_surface(const String& surface_id, const Array& cells,
                                      int duration_rounds, int save_dc) {
  if (!live_ || !encounter_) {
    return;
  }
  std::vector<hexcore::GridPos> parsed;
  parsed.reserve(static_cast<std::size_t>(cells.size()));
  for (int i = 0; i < cells.size(); ++i) {
    Variant v = cells[i];
    if (v.get_type() == Variant::ARRAY) {
      Array row = v;
      if (row.size() >= 2) {
        parsed.push_back(hexcore::GridPos{int(row[0]), int(row[1])});
      }
    } else if (v.get_type() == Variant::DICTIONARY) {
      Dictionary row = v;
      parsed.push_back(hexcore::GridPos{int(row.get("x", 0)), int(row.get("y", 0))});
    } else if (v.get_type() == Variant::VECTOR2I) {
      Vector2i p = v;
      parsed.push_back(hexcore::GridPos{p.x, p.y});
    }
  }
  encounter_->create_surface(std::string(surface_id.utf8().get_data()), parsed,
                             duration_rounds, save_dc, {});
}

void HexcoreEncounter::clear_surface(const Array& cells) {
  if (!live_ || !encounter_) {
    return;
  }
  std::vector<hexcore::GridPos> parsed;
  for (int i = 0; i < cells.size(); ++i) {
    Variant v = cells[i];
    if (v.get_type() == Variant::ARRAY) {
      Array row = v;
      if (row.size() >= 2) {
        parsed.push_back(hexcore::GridPos{int(row[0]), int(row[1])});
      }
    } else if (v.get_type() == Variant::DICTIONARY) {
      Dictionary row = v;
      parsed.push_back(hexcore::GridPos{int(row.get("x", 0)), int(row.get("y", 0))});
    } else if (v.get_type() == Variant::VECTOR2I) {
      Vector2i p = v;
      parsed.push_back(hexcore::GridPos{p.x, p.y});
    }
  }
  encounter_->clear_surface(parsed);
}

Array HexcoreEncounter::get_linger_zones() const {
  Array zones;
  if (!encounter_) {
    return zones;
  }
  try {
    for (const hexcore::LingerZone& zone : encounter_->linger_zones()) {
      zones.push_back(linger_zone_dict(zone));
    }
    return zones;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return zones;
  }
}

Dictionary HexcoreEncounter::resolve_spell_vfx(const String& spell_id) const {
  Dictionary out;
  out["ok"] = false;
  if (!encounter_) {
    return out;
  }
  try {
    const hexcore::ResolvedSpellVfx vfx =
        encounter_->spell_vfx_for(std::string(spell_id.utf8().get_data()));
    out["ok"] = !vfx.delivery.empty();
    out["delivery"] = String(vfx.delivery.c_str());
    out["cast_color"] = String(vfx.cast_color.c_str());
    out["impact"] = String(vfx.impact.c_str());
    out["linger"] = String(vfx.linger.c_str());
    out["camera_shake"] = vfx.camera_shake;
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return out;
  }
}

Array HexcoreEncounter::spell_area_cells(const String& spell_id, int origin_x, int origin_y, int aim_x,
                                         int aim_y) const {
  Array out;
  if (!encounter_) {
    return out;
  }
  const auto cells = encounter_->preview_spell_area(std::string(spell_id.utf8().get_data()),
                                                   hexcore::GridPos{origin_x, origin_y},
                                                   hexcore::GridPos{aim_x, aim_y});
  for (const hexcore::GridPos& cell : cells) {
    Dictionary row;
    row["x"] = cell.x;
    row["y"] = cell.y;
    out.push_back(row);
  }
  return out;
}

Dictionary HexcoreEncounter::resolve_sound(const Dictionary& event) const {
  Dictionary cue;
  cue["ok"] = false;
  if (!encounter_) {
    return cue;
  }
  try {
    hexcore::SoundQuery query;
    query.event = std::string(String(event.get("key", event.get("event", ""))).utf8().get_data());
    query.weapon = std::string(String(event.get("weapon", "")).utf8().get_data());
    query.damage_type = std::string(String(event.get("damage_type", "")).utf8().get_data());
    query.school = std::string(String(event.get("spell_school", event.get("school", ""))).utf8().get_data());
    const hexcore::SoundCue* found = hexcore::resolve_sound_cue(encounter_->sound_map(), query);
    if (found == nullptr) {
      return cue;
    }
    cue["ok"] = true;
    cue["event"] = String(found->event.c_str());
    Array files;
    for (const std::string& file : found->files) {
      files.push_back(String(file.c_str()));
    }
    cue["files"] = files;
    cue["pitch_jitter"] = found->pitch_jitter;
    cue["volume_jitter"] = found->volume_jitter;
    cue["volume"] = found->volume;
    cue["spatial"] = found->spatial;
    return cue;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return cue;
  }
}

Array HexcoreEncounter::get_dice_log() const {
  Array lines;
  hexcore::DiceEngine* dice = const_cast<HexcoreEncounter*>(this)->dice_engine();
  if (dice == nullptr) {
    return lines;
  }
  try {
    for (const hexcore::RollLogEntry& entry : dice->log()) {
      Dictionary row;
      row["sequence"] = static_cast<int64_t>(entry.sequence);
      row["notation"] = String(entry.notation.c_str());
      row["total"] = entry.total;
      row["modifier"] = entry.modifier;
      row["sides"] = entry.sides;
      row["group"] = static_cast<int64_t>(entry.group);
      row["actor_id"] = String(entry.actor_id.c_str());
      row["label"] = String(entry.label.c_str());
      row["outcome"] = String(entry.outcome.c_str());
      row["damage_type"] = String(entry.damage_type.c_str());
      row["mitigation"] = String(entry.mitigation.c_str());
      row["mode"] = entry.mode == hexcore::RollMode::Advantage
                        ? "advantage"
                        : (entry.mode == hexcore::RollMode::Disadvantage ? "disadvantage" : "normal");
      Array faces;
      for (int face : entry.dice) {
        faces.push_back(face);
      }
      row["dice"] = faces;
      Array dropped;
      for (int face : entry.dropped) {
        dropped.push_back(face);
      }
      row["dropped"] = dropped;
      lines.push_back(row);
    }
    return lines;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreEncounter: ") + ex.what());
    return lines;
  }
}

Array HexcoreEncounter::registered_areas() const {
  Array out;
  for (const hexcore::AreaRecord& record : hexcore::live_areas().list()) {
    Dictionary row;
    row["id"] = String(record.id.c_str());
    row["kind"] = String(record.kind.c_str());
    out.push_back(row);
  }
  return out;
}

void HexcoreEncounter::fire_trigger(const String& trigger_id, const String& detail) {
  hexcore::live_areas().fire_trigger(std::string(trigger_id.utf8().get_data()),
                                     std::string(detail.utf8().get_data()));
}

void HexcoreEncounter::open_door(const String& door_id) {
  hexcore::live_areas().set_door_open(std::string(door_id.utf8().get_data()), true);
}

void HexcoreEncounter::close_door(const String& door_id) {
  hexcore::live_areas().set_door_open(std::string(door_id.utf8().get_data()), false);
}

void HexcoreEncounter::request_transition(const String& link_id, const String& target_area) {
  hexcore::live_areas().request_transition(std::string(link_id.utf8().get_data()),
                                           std::string(target_area.utf8().get_data()));
}

Dictionary HexcoreEncounter::start_in_place_combat(const String& reason, int radius_feet) {
  try {
    hexcore::Encounter* encounter = encounter_ptr();
    if (encounter == nullptr) {
      return fail("no live encounter");
    }
    encounter->start_in_place_combat(std::string(reason.utf8().get_data()), radius_feet);
    Dictionary result;
    result["ok"] = true;
    result["state"] = get_state();
    return result;
  } catch (const std::exception& ex) {
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::derive_grid(double min_x, double min_z, double max_x, double max_z) {
  const hexcore::GridMap grid = hexcore::derive_combat_grid(static_cast<float>(min_x), static_cast<float>(min_z),
                                                            static_cast<float>(max_x), static_cast<float>(max_z));
  if (hexcore::Encounter* encounter = encounter_ptr()) {
    encounter->apply_combat_grid(grid);
  }
  Dictionary out;
  out["width"] = grid.width;
  out["height"] = grid.height;
  return out;
}

void HexcoreEncounter::add_blocked_cells(const Array& cells) {
  if (!encounter_) {
    return;
  }
  std::vector<hexcore::GridPos> blocked;
  blocked.reserve(static_cast<std::size_t>(cells.size()));
  for (int i = 0; i < cells.size(); ++i) {
    const Variant item = cells[i];
    if (item.get_type() == Variant::VECTOR2I) {
      const Vector2i v = item;
      blocked.push_back(hexcore::GridPos{v.x, v.y});
    } else if (item.get_type() == Variant::ARRAY) {
      const Array pair = item;
      if (pair.size() >= 2) {
        blocked.push_back(hexcore::GridPos{int(pair[0]), int(pair[1])});
      }
    }
  }
  if (campaign_ && campaign_->active()) {
    campaign_->add_blocked_cells(blocked);
  } else {
    encounter_->add_blocked_cells(blocked);
  }
}

void HexcoreEncounter::emit_live_signals() {
  if (!encounter_) {
    return;
  }
  if (campaign_ && campaign_->active()) {
    const std::string room_id = campaign_->current_room();
    if (!room_id.empty() && room_id != last_emitted_room_) {
      last_emitted_room_ = room_id;
      emit_signal("room_changed", String(room_id.c_str()),
                  String(campaign_->current_room_name().c_str()));
    }
  }
  {
    const std::string sa_name = encounter_->current_sub_area_name();
    const bool interior = encounter_->in_interior();
    const std::string region =
        !encounter_->region_name().empty()
            ? encounter_->region_name()
            : (campaign_ && campaign_->active() ? campaign_->current_room_name()
                                                : encounter_->encounter_name());
    const std::string key = region + "|" + sa_name;
    if (!region.empty() && (key != last_emitted_sub_area_ || interior != last_emitted_interior_)) {
      last_emitted_sub_area_ = key;
      last_emitted_interior_ = interior;
      emit_signal("location_changed", String(region.c_str()),
                  String(sa_name.c_str()), interior);
    }
  }
  const hexcore::Actor* active = nullptr;
  if (encounter_->mode() == hexcore::PlayMode::Combat) {
    active = encounter_->current_actor();
  } else {
    active = encounter_->find_actor(encounter_->leader_id());
  }
  if (active != nullptr) {
    if (active->id != last_econ_actor_ ||
        active->action_available != last_econ_action_ ||
        active->bonus_available != last_econ_bonus_ ||
        active->reaction_available != last_econ_reaction_ ||
        active->movement_remaining != last_econ_move_ ||
        active->speed != last_econ_speed_) {
      last_econ_actor_ = active->id;
      last_econ_action_ = active->action_available;
      last_econ_bonus_ = active->bonus_available;
      last_econ_reaction_ = active->reaction_available;
      last_econ_move_ = active->movement_remaining;
      last_econ_speed_ = active->speed;
      emit_signal("action_economy_changed", String(active->id.c_str()),
                  active->action_available, active->bonus_available,
                  active->movement_remaining, active->speed,
                  active->reaction_available);
    }
  }
}

Dictionary HexcoreEncounter::preview_move(const String& actor_id, int x, int y) const {
  Dictionary out;
  out["ok"] = false;
  if (!live_ || !encounter_) {
    out["error"] = "no encounter running";
    return out;
  }
  const hexcore::MovePreview preview = encounter_->preview_move(
      std::string(actor_id.utf8().get_data()), hexcore::GridPos{x, y});
  out["ok"] = preview.ok;
  out["cost_feet"] = preview.cost_feet;
  out["movement_remaining"] = preview.movement_remaining;
  out["in_range"] = preview.in_range;
  out["dash_reachable"] = preview.dash_reachable;
  out["dash_available"] = preview.dash_available;
  out["out_of_range"] = preview.out_of_range;
  out["provokes_oa"] = preview.provokes_oa;
  out["error"] = String(preview.error.c_str());
  Array steps;
  for (const hexcore::GridPos& step : preview.steps) {
    Dictionary cell;
    cell["x"] = step.x;
    cell["y"] = step.y;
    steps.push_back(cell);
  }
  out["steps"] = steps;
  Array reactors;
  for (const std::string& rid : preview.oa_reactors) {
    reactors.push_back(String(rid.c_str()));
  }
  out["oa_reactors"] = reactors;
  return out;
}

Dictionary HexcoreEncounter::preview_attack(const String& actor_id, const String& target_id,
                                            const String& attack_name) const {
  Dictionary out;
  out["ok"] = false;
  if (!live_ || !encounter_) {
    out["error"] = "no encounter running";
    return out;
  }
  const hexcore::AttackPreview preview = encounter_->preview_attack(
      std::string(actor_id.utf8().get_data()),
      std::string(target_id.utf8().get_data()),
      std::string(attack_name.utf8().get_data()));
  out["ok"] = preview.ok;
  out["in_range"] = preview.in_range;
  out["is_save"] = preview.is_save;
  out["distance_feet"] = preview.distance_feet;
  out["range_feet"] = preview.range_feet;
  out["hit_chance"] = preview.hit_chance;
  out["crit_chance"] = preview.crit_chance;
  out["attack_bonus"] = preview.attack_bonus;
  out["target_ac"] = preview.target_ac;
  out["min_damage"] = preview.min_damage;
  out["max_damage"] = preview.max_damage;
  out["damage_dice"] = String(preview.damage_dice.c_str());
  out["damage_type"] = String(preview.damage_type.c_str());
  out["cover"] = String(preview.cover.c_str());
  out["cover_ac_bonus"] = preview.cover_ac_bonus;
  out["high_ground_bonus"] = preview.high_ground_bonus;
  out["advantage"] = preview.advantage;
  out["disadvantage"] = preview.disadvantage;
  out["save_ability"] = String(preview.save_ability.c_str());
  out["save_dc"] = preview.save_dc;
  out["error"] = String(preview.error.c_str());
  Array reasons;
  for (const std::string& reason : preview.reasons) {
    reasons.push_back(String(reason.c_str()));
  }
  out["reasons"] = reasons;
  return out;
}

Dictionary HexcoreEncounter::submit_throw(const String& actor_id, const String& target_id,
                                         const String& item_ref) {
  if (!live_ || !encounter_) {
    return fail("no encounter running");
  }
  hexcore::Intent intent;
  intent.type = hexcore::IntentType::Throw;
  intent.actor_id = std::string(actor_id.utf8().get_data());
  intent.target_id = std::string(target_id.utf8().get_data());
  intent.item_instance = std::string(item_ref.utf8().get_data());
  return result_dict(encounter_->submit(intent));
}

Dictionary HexcoreEncounter::preview_throw(const String& actor_id, const String& target_id,
                                          const String& item_ref) const {
  Dictionary out;
  out["ok"] = false;
  if (!live_ || !encounter_) {
    out["error"] = "no encounter running";
    return out;
  }
  const hexcore::AttackPreview preview = encounter_->preview_throw(
      std::string(actor_id.utf8().get_data()),
      std::string(target_id.utf8().get_data()),
      std::string(item_ref.utf8().get_data()));
  out["ok"] = preview.ok;
  out["in_range"] = preview.in_range;
  out["distance_feet"] = preview.distance_feet;
  out["range_feet"] = preview.range_feet;
  out["hit_chance"] = preview.hit_chance;
  out["crit_chance"] = preview.crit_chance;
  out["attack_bonus"] = preview.attack_bonus;
  out["target_ac"] = preview.target_ac;
  out["damage_dice"] = String(preview.damage_dice.c_str());
  out["damage_type"] = String(preview.damage_type.c_str());
  out["cover"] = String(preview.cover.c_str());
  out["cover_ac_bonus"] = preview.cover_ac_bonus;
  out["advantage"] = preview.advantage;
  out["disadvantage"] = preview.disadvantage;
  out["error"] = String(preview.error.c_str());
  Array reasons;
  for (const std::string& reason : preview.reasons) {
    reasons.push_back(String(reason.c_str()));
  }
  out["reasons"] = reasons;
  return out;
}

Dictionary HexcoreEncounter::submit_shove(const String& actor_id, const String& target_id) {
  if (!live_ || !encounter_) {
    return fail("no encounter running");
  }
  hexcore::Intent intent;
  intent.type = hexcore::IntentType::Shove;
  intent.actor_id = std::string(actor_id.utf8().get_data());
  intent.target_id = std::string(target_id.utf8().get_data());
  return result_dict(encounter_->submit(intent));
}

Dictionary HexcoreEncounter::submit_jump(const String& actor_id, int x, int y) {
  if (!live_ || !encounter_) {
    return fail("no encounter running");
  }
  hexcore::Intent intent;
  intent.type = hexcore::IntentType::Jump;
  intent.actor_id = std::string(actor_id.utf8().get_data());
  intent.destination = hexcore::GridPos{x, y};
  return result_dict(encounter_->submit(intent));
}

void HexcoreEncounter::add_elevation_cells(const Array& cells) {
  if (!live_ || !encounter_) {
    return;
  }
  std::vector<std::tuple<int, int, int>> parsed;
  parsed.reserve(static_cast<std::size_t>(cells.size()));
  for (int i = 0; i < cells.size(); ++i) {
    Variant v = cells[i];
    if (v.get_type() == Variant::ARRAY) {
      Array row = v;
      if (row.size() >= 3) {
        parsed.emplace_back(int(row[0]), int(row[1]), int(row[2]));
      }
    } else if (v.get_type() == Variant::DICTIONARY) {
      Dictionary row = v;
      parsed.emplace_back(int(row.get("x", 0)), int(row.get("y", 0)), int(row.get("feet", 0)));
    }
  }
  encounter_->add_elevation_cells(parsed);
}

Dictionary HexcoreEncounter::dev_enter_room(const String& room_id) {
  if (!live_ || !campaign_) {
    return fail("no campaign running");
  }
  try {
    campaign_->dev_enter_room(std::string(room_id.utf8().get_data()));
  } catch (const std::exception& ex) {
    return fail(String(ex.what()));
  }
  Dictionary result;
  result["ok"] = true;
  result["state"] = get_state();
  return result;
}

Dictionary HexcoreEncounter::advance_time(int64_t hours) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  encounter_->advance_time(static_cast<int>(hours));
  Dictionary result;
  result["ok"] = true;
  result["hours_since_long_rest"] = encounter_->hours_since_long_rest();
  result["state"] = get_state();
  return result;
}

void HexcoreEncounter::register_sub_area(const Dictionary& area) {
  if (!live_ || !encounter_) {
    return;
  }
  hexcore::SubAreaDef sa;
  sa.id = std::string(String(area.get("id", "")).utf8().get_data());
  sa.name = std::string(String(area.get("name", sa.id.c_str())).utf8().get_data());
  sa.min_x = static_cast<float>(double(area.get("min_x", 0.0)));
  sa.min_z = static_cast<float>(double(area.get("min_z", 0.0)));
  sa.max_x = static_cast<float>(double(area.get("max_x", 0.0)));
  sa.max_z = static_cast<float>(double(area.get("max_z", 0.0)));
  if (sa.max_x < sa.min_x) std::swap(sa.min_x, sa.max_x);
  if (sa.max_z < sa.min_z) std::swap(sa.min_z, sa.max_z);
  sa.interior = bool(area.get("interior", false));
  sa.roof_group = std::string(
      String(area.get("roof_group", sa.interior ? sa.id.c_str() : "")).utf8().get_data());
  sa.ambient = std::string(String(area.get("ambient", "")).utf8().get_data());
  if (!sa.id.empty()) {
    encounter_->register_sub_area(sa);
    emit_live_signals();
  }
}

Dictionary HexcoreEncounter::get_location() const {
  Dictionary out;
  if (!encounter_) {
    return out;
  }
  const std::string region =
      !encounter_->region_name().empty()
          ? encounter_->region_name()
          : (campaign_ && campaign_->active() ? campaign_->current_room_name()
                                              : encounter_->encounter_name());
  out["region_name"] = String(region.c_str());
  out["sub_area_id"] = String(encounter_->current_sub_area_id().c_str());
  out["sub_area_name"] = String(encounter_->current_sub_area_name().c_str());
  out["in_interior"] = encounter_->in_interior();
  Array roofs;
  for (const std::string& rg : encounter_->active_roof_groups()) {
    roofs.push_back(String(rg.c_str()));
  }
  out["active_roof_groups"] = roofs;
  return out;
}

Array HexcoreEncounter::get_active_chunks(double chunk_size_feet, int radius_chunks) const {
  Array out;
  if (!encounter_) {
    return out;
  }
  float lx = 0.0f;
  float lz = 0.0f;
  if (const hexcore::Actor* leader = encounter_->find_actor(encounter_->leader_id())) {
    lx = leader->world.x;
    lz = leader->world.y;
  }
  for (const hexcore::ChunkCoord& c : hexcore::active_chunks_around(
           lx, lz, static_cast<float>(chunk_size_feet), radius_chunks)) {
    Dictionary row;
    row["cx"] = c.cx;
    row["cz"] = c.cz;
    row["min_x"] = c.min_x;
    row["min_z"] = c.min_z;
    row["max_x"] = c.max_x;
    row["max_z"] = c.max_z;
    out.push_back(row);
  }
  return out;
}

void HexcoreEncounter::set_formation(const String& formation) {
  if (!live_ || !encounter_) {
    return;
  }
  encounter_->set_formation(std::string(formation.utf8().get_data()));
}

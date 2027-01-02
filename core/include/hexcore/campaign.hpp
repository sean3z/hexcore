// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/immersion.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/narrative.hpp"
#include "hexcore/shop.hpp"

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace hexcore {

inline constexpr int kCampaignSaveVersion = 7;
inline constexpr int kCampaignSaveVersionMin = 1;

struct CampaignEntry {
  std::string id;
  int x = 0;
  int y = 0;
};

struct CampaignRoom {
  std::string id;
  std::string name;
  std::string encounter;
  std::vector<CampaignEntry> entries;
  ImmersionDef immersion;
  std::string rest;
  RestInterrupt rest_interrupt;
};

struct CampaignDoor {
  std::string id;
  std::string from_room;
  std::string to_room;
  std::string to_entry;
  bool closed = false;
  bool locked = false;
  bool hidden = false;
  int perception_dc = 15;
  std::string name;
  std::vector<std::pair<int, int>> cells;
  int travel_hours = 0;
  bool return_to_origin = false;
  std::string return_entry;
};

struct CampaignTravelOrigin {
  std::string room;
  std::string door;
};

struct CampaignDoorDestination {
  std::string room;
  std::string entry;
};

struct CampaignEndingVariant {
  std::string flag;
  std::string title;
  std::string epilogue;
  std::string outcome;
};

struct CampaignEnding {
  std::string room;
  std::string boss;
  std::string title;
  std::string epilogue;
  std::string victory_flag = "manor_cleansed";
  std::vector<CampaignEndingVariant> variants;
};

struct CampaignDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string start_room;
  std::vector<CampaignRoom> rooms;
  std::vector<CampaignDoor> doors;
  CampaignEnding ending;
  int starting_copper = 0;
};

struct DoorState {
  bool closed = false;
  bool locked = false;
  bool revealed = true;
};

struct PartySaveRecord {
  std::string id;
  std::string name;
  int hp = 1;
  int max_hp = 1;
  int xp = 0;
  int level = 1;
  std::vector<int> slots_remaining;
  bool second_wind_available = false;
  bool action_surge_available = false;
  bool arcane_recovery_available = false;
  int channel_divinity_remaining = 0;
  int hit_dice_remaining = 1;
  std::string sheet_json;
  std::string inventory_json;
  int copper = 0;
};

struct TrapSaveState {
  std::string id;
  bool detected = false;
  bool disarmed = false;
  bool triggered = false;
};

struct CampaignSave {
  int version = kCampaignSaveVersion;
  std::string campaign_id;
  std::string current_room;
  std::vector<std::string> cleared_encounters;
  std::unordered_map<std::string, DoorState> doors;
  std::vector<PartySaveRecord> party;
  std::unordered_map<std::string, std::unordered_map<std::string, int>> room_enemy_hp;
  std::unordered_map<std::string, std::vector<ContainerState>> room_containers;
  std::unordered_map<std::string, std::vector<WorldDrop>> room_drops;
  std::unordered_map<std::string, std::string> flags;
  std::vector<QuestProgress> quests;
  std::vector<NpcRuntime> npcs;
  std::unordered_map<std::string, std::vector<TrapSaveState>> room_traps;
  std::unordered_map<std::string, std::vector<AreaDoorSaveState>> room_area_doors;
  bool ending_complete = false;
  std::string ending_outcome;
  std::unordered_map<std::string, std::vector<ShopStockRuntime>> shop_stock;
  int hours_since_long_rest = 24;
  bool modded = false;
  std::uint64_t world_seed = 0;
  std::unordered_map<std::string, std::uint64_t> procedural_seeds;
  CampaignTravelOrigin travel_origin;
};

CampaignDef load_campaign_file(const std::string& path, const std::string& schema_path);
CampaignDef load_campaign_yaml(const std::string& yaml, const std::string& schema_yaml);

std::string campaign_save_to_json(const CampaignSave& save);
CampaignSave campaign_save_from_json(const std::string& json);
void save_campaign_file(const CampaignSave& save, const std::string& path);
CampaignSave load_campaign_save_file(const std::string& path);

class CampaignSession {
 public:
  CampaignSession(DiceEngine& dice, Encounter& encounter);

  void start(const std::string& data_root, const std::string& campaign_relative);
  void continue_from_save(const std::string& data_root, const std::string& campaign_relative,
                          const std::string& save_path);
  void start_single_encounter(const std::string& data_root,
                              const std::string& encounter_relative);
  void setup_single_player(const std::string& player_id, const std::string& leader_id);

  IntentResult submit(const Intent& intent);
  IntentResult force_door(const std::string& door_id, const std::string& method,
                          const std::string& actor_id);
  void advance_exploration(float seconds);
  bool run_ai_if_needed();

  CampaignSave capture_save() const;
  void apply_save(const CampaignSave& save);
  void save_to_file(const std::string& path) const;
  void load_from_file(const std::string& path);

  bool active() const { return campaign_active_; }
  const std::string& current_room() const { return current_room_; }
  std::string current_room_name() const;
  void add_blocked_cells(const std::vector<GridPos>& cells);
  CampaignDoorDestination door_destination(const CampaignDoor& door) const;
  const CampaignTravelOrigin& travel_origin() const { return travel_origin_; }
  const std::string& campaign_id() const { return campaign_.id; }
  std::uint64_t world_seed() const { return world_seed_; }
  const std::unordered_map<std::string, std::uint64_t>& procedural_seeds() const { return procedural_seeds_; }
  const CampaignDef& campaign() const { return campaign_; }
  ImmersionDef current_immersion() const;
  const std::unordered_map<std::string, DoorState>& door_states() const { return doors_; }
  bool ending_complete() const { return ending_complete_; }
  const std::string& ending_outcome() const { return ending_outcome_; }
  const CampaignEnding& ending() const { return campaign_.ending; }
  const std::string& ending_title() const { return ending_title_; }
  const std::string& ending_epilogue() const { return ending_epilogue_; }
  std::vector<std::string> revealed_hidden_doors() const;
  const std::unordered_set<std::string>& cleared_encounters() const { return cleared_; }
  Encounter& encounter() { return encounter_; }
  const Encounter& encounter() const { return encounter_; }

  void remember_party_sheet(const std::string& actor_id, const std::string& sheet_json);
  void apply_party_progress_from_actors();
  // Development helper: jump straight to a room's start entry.
  void dev_enter_room(const std::string& room_id);
  // Advances the rest clock of the live encounter.
  void advance_time(int hours) { encounter_.advance_time(hours); }

 private:
  const CampaignRoom* find_room(const std::string& id) const;
  const CampaignEntry* find_entry(const CampaignRoom& room, const std::string& entry_id) const;
  CampaignDoor* find_door_mut(const std::string& id);
  const CampaignDoor* door_at(const std::string& room_id, int x, int y) const;
  void load_room(const std::string& room_id, const std::string& entry_id,
                 const std::vector<Actor>& carried_party);
  void carry_party_to_entry(const std::vector<Actor>& party, GridPos anchor);
  void snapshot_current_room();
  void restore_room_enemies();
  void restore_room_loot();
  void mark_cleared_if_needed();
  bool try_door_transition();
  void reveal_hidden_doors(bool active_search, Actor* searcher);
  void maybe_complete_ending();
  void snapshot_room_traps() const;
  void restore_room_traps();
  void snapshot_room_area_doors() const;
  void restore_room_area_doors();
  bool in_initiative() const;
  std::vector<Actor> copy_party() const;
  PartySaveRecord record_from_actor(const Actor& actor) const;
  void apply_record_to_actor(Actor& actor, const PartySaveRecord& record);
  void apply_party_records(const std::vector<PartySaveRecord>& party);

  DiceEngine& dice_;
  Encounter& encounter_;
  std::string data_root_;
  CampaignDef campaign_;
  bool campaign_active_ = false;
  std::string current_room_;
  std::unordered_map<std::string, DoorState> doors_;
  std::unordered_set<std::string> cleared_;
  std::unordered_map<std::string, std::unordered_map<std::string, int>> room_enemy_hp_;
  std::unordered_map<std::string, std::vector<ContainerState>> room_containers_;
  std::unordered_map<std::string, std::vector<WorldDrop>> room_drops_;
  std::unordered_map<std::string, std::string> party_sheets_;
  std::string player_id_ = "player-1";
  std::string leader_id_ = "fighter";
  mutable std::unordered_map<std::string, std::vector<TrapSaveState>> room_traps_;
  mutable std::unordered_map<std::string, std::vector<AreaDoorSaveState>> room_area_doors_;
  bool ending_complete_ = false;
  std::string ending_outcome_;
  std::string ending_title_;
  std::string ending_epilogue_;
  float door_rearm_cooldown_ = 0.0f;
  std::string arrival_door_id_;
  CampaignTravelOrigin travel_origin_;
  std::uint64_t world_seed_ = 0;
  std::unordered_map<std::string, std::uint64_t> procedural_seeds_;
};

}  // namespace hexcore

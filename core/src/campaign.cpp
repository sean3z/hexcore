// SPDX-License-Identifier: Apache-2.0
#include "hexcore/campaign.hpp"
#include "hexcore/files.hpp"

#include "hexcore/assets.hpp"
#include "hexcore/check.hpp"
#include "hexcore/content.hpp"
#include "hexcore/error.hpp"
#include "hexcore/grid.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/lint.hpp"
#include "hexcore/hxpak.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/save.hpp"
#include "hexcore/vision.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <unordered_set>

namespace hexcore {
namespace {

std::string json_escape(const std::string& text) {
  std::string out = "\"";
  for (char ch : text) {
    switch (ch) {
      case '\\':
        out += "\\\\";
        break;
      case '"':
        out += "\\\"";
        break;
      case '\n':
        out += "\\n";
        break;
      default:
        out += ch;
        break;
    }
  }
  out += "\"";
  return out;
}

std::string join_path(const std::string& root, const std::string& relative) {
  return (std::filesystem::path(root) / relative).string();
}

std::vector<std::pair<int, int>> read_cells(ryml::ConstNodeRef node) {
  if (!node.is_seq()) {
    throw Error("door cells must be a sequence");
  }
  std::vector<std::pair<int, int>> cells;
  for (ryml::ConstNodeRef child : node.children()) {
    if (!child.is_seq() || child.num_children() < 2) {
      throw Error("door cell must be [x, y]");
    }
    const int x = yaml_io::parse_int_text(yaml_io::as_string(child[0].val()), "x");
    const int y = yaml_io::parse_int_text(yaml_io::as_string(child[1].val()), "y");
    cells.emplace_back(x, y);
  }
  return cells;
}

CampaignDef campaign_from_tree(ryml::ConstNodeRef root) {
  CampaignDef campaign;
  campaign.schema_version = yaml_io::require_int(root, "schema_version");
  campaign.id = yaml_io::require_string(root, "id");
  campaign.name = yaml_io::require_string(root, "name");
  campaign.start_room = yaml_io::require_string(root, "start_room");

  const auto rooms = yaml_io::require_child(root, "rooms");
  if (!rooms.is_seq() || rooms.num_children() == 0) {
    throw Error("campaign needs at least one room");
  }
  std::unordered_set<std::string> room_ids;
  for (ryml::ConstNodeRef child : rooms.children()) {
    CampaignRoom room;
    room.id = yaml_io::require_string(child, "id");
    if (!room_ids.insert(room.id).second) {
      yaml_io::fail(child, "rooms.id", "duplicate room id: " + room.id);
    }
    room.name = yaml_io::optional_string(child, "name", room.id);
    room.encounter = yaml_io::require_string(child, "encounter");
    if (yaml_io::has_child(child, "entries")) {
      const auto entries = child["entries"];
      if (!entries.is_seq()) {
        throw Error("room entries must be a sequence");
      }
      std::unordered_set<std::string> entry_ids;
      for (ryml::ConstNodeRef entry_node : entries.children()) {
        CampaignEntry entry;
        entry.id = yaml_io::require_string(entry_node, "id");
        if (!entry_ids.insert(entry.id).second) {
          yaml_io::fail(entry_node, "entries.id", "duplicate entry id: " + entry.id);
        }
        entry.x = yaml_io::require_int(entry_node, "x");
        entry.y = yaml_io::require_int(entry_node, "y");
        room.entries.push_back(std::move(entry));
      }
    }
    if (yaml_io::has_child(child, "immersion")) {
      room.immersion = parse_immersion(child["immersion"]);
    }
    if (yaml_io::has_child(child, "rest")) {
      room.rest = yaml_io::require_string(child, "rest");
      if (room.rest != "none" && room.rest != "short" && room.rest != "long") {
        yaml_io::fail(child["rest"], "rooms.rest", "rest must be none, short, or long");
      }
    }
    if (yaml_io::has_child(child, "rest_interrupt")) {
      const auto interrupt = child["rest_interrupt"];
      if (!interrupt.is_map()) {
        yaml_io::fail(interrupt, "rooms.rest_interrupt", "rest_interrupt must be a map");
      }
      room.rest_interrupt.encounter = yaml_io::require_string(interrupt, "encounter");
      room.rest_interrupt.chance = yaml_io::require_int(interrupt, "chance");
      if (room.rest_interrupt.chance < 0 || room.rest_interrupt.chance > 100) {
        yaml_io::fail(interrupt["chance"], "rooms.rest_interrupt.chance",
                      "rest_interrupt chance must be between 0 and 100");
      }
    }
    campaign.rooms.push_back(std::move(room));
  }

  const auto doors = yaml_io::require_child(root, "doors");
  if (!doors.is_seq()) {
    throw Error("campaign doors must be a sequence");
  }
  std::unordered_set<std::string> door_ids;
  for (ryml::ConstNodeRef child : doors.children()) {
    CampaignDoor door;
    door.id = yaml_io::require_string(child, "id");
    if (!door_ids.insert(door.id).second) {
      yaml_io::fail(child["id"], "doors.id", "duplicate door id: " + door.id);
    }
    door.from_room = yaml_io::require_string(child, "from_room");
    door.to_room = yaml_io::require_string(child, "to_room");
    door.to_entry = yaml_io::require_string(child, "to_entry");
    door.closed = yaml_io::optional_bool(child, "closed", false);
    door.locked = yaml_io::optional_bool(child, "locked", false);
    door.hidden = yaml_io::optional_bool(child, "hidden", false);
    door.name = yaml_io::optional_string(child, "name", door.id);
    if (door.hidden && !yaml_io::has_child(child, "perception_dc")) {
      yaml_io::fail(child, "doors.perception_dc", "hidden doors require perception_dc");
    }
    door.perception_dc = yaml_io::optional_int(child, "perception_dc", 15);
    if (door.perception_dc < 1 || door.perception_dc > 40) {
      yaml_io::fail(child, "doors.perception_dc", "perception_dc must be between 1 and 40");
    }
    if (!yaml_io::has_child(child, "cells")) {
      throw Error("door needs cells");
    }
    door.cells = read_cells(child["cells"]);
    if (door.cells.empty()) {
      throw Error("door needs at least one cell");
    }
    door.return_to_origin = yaml_io::optional_bool(child, "return_to_origin", false);
    door.return_entry = yaml_io::optional_string(child, "return_entry");
    door.travel_hours = yaml_io::optional_int(child, "travel_hours", 0);
    if (door.travel_hours < 0) {
      yaml_io::fail(child, "doors.travel_hours", "travel_hours must not be negative");
    }
    campaign.doors.push_back(std::move(door));
  }

  bool start_found = false;
  for (const CampaignRoom& room : campaign.rooms) {
    if (room.id == campaign.start_room) {
      start_found = true;
      break;
    }
  }
  if (!start_found) {
    throw Error("start_room is not in rooms");
  }
  if (yaml_io::has_child(root, "starting_gold")) {
    const auto gold = root["starting_gold"];
    if (!gold.is_map()) {
      throw Error("starting_gold must be a map of gp/sp/cp");
    }
    const int gp = yaml_io::optional_int(gold, "gp", 0);
    const int sp = yaml_io::optional_int(gold, "sp", 0);
    const int cp = yaml_io::optional_int(gold, "cp", 0);
    if (gp < 0 || sp < 0 || cp < 0) {
      throw Error("starting_gold amounts must be >= 0");
    }
    campaign.starting_copper = gp * 100 + sp * 10 + cp;
  }
  if (yaml_io::has_child(root, "ending")) {
    const auto ending = root["ending"];
    if (!ending.is_map()) {
      throw Error("ending must be a map");
    }
    campaign.ending.room = yaml_io::require_string(ending, "room");
    campaign.ending.boss = yaml_io::require_string(ending, "boss");
    campaign.ending.title = yaml_io::optional_string(ending, "title", "Victory");
    campaign.ending.epilogue = yaml_io::optional_string(ending, "epilogue");
    campaign.ending.victory_flag =
        yaml_io::optional_string(ending, "victory_flag", "manor_cleansed");
    if (yaml_io::has_child(ending, "variants")) {
      const auto variants = ending["variants"];
      if (!variants.is_seq()) {
        throw Error("ending variants must be a sequence");
      }
      for (ryml::ConstNodeRef child : variants.children()) {
        CampaignEndingVariant variant;
        variant.flag = yaml_io::require_string(child, "flag");
        variant.title = yaml_io::optional_string(child, "title");
        variant.epilogue = yaml_io::optional_string(child, "epilogue");
        variant.outcome = yaml_io::optional_string(child, "outcome");
        campaign.ending.variants.push_back(std::move(variant));
      }
    }
    bool ending_room = false;
    for (const CampaignRoom& room : campaign.rooms) {
      if (room.id == campaign.ending.room) {
        ending_room = true;
        break;
      }
    }
    if (!ending_room) {
      throw Error("ending room is not in rooms");
    }
  }
  for (const CampaignDoor& door : campaign.doors) {
    bool from_ok = false;
    bool to_ok = false;
    const CampaignRoom* dest = nullptr;
    for (const CampaignRoom& room : campaign.rooms) {
      if (room.id == door.from_room) {
        from_ok = true;
      }
      if (room.id == door.to_room) {
        to_ok = true;
        dest = &room;
      }
    }
    if (!from_ok || !to_ok) {
      throw Error("door links an unknown room");
    }
    bool entry_ok = false;
    if (dest != nullptr) {
      for (const CampaignEntry& entry : dest->entries) {
        if (entry.id == door.to_entry) {
          entry_ok = true;
          break;
        }
      }
    }
    if (!entry_ok) {
      throw Error("door to_entry is missing from the destination room");
    }
    if (!door.return_entry.empty()) {
      bool return_entry_ok = false;
      for (const CampaignRoom& room : campaign.rooms) {
        if (room.id != door.from_room) continue;
        for (const CampaignEntry& entry : room.entries) {
          if (entry.id == door.return_entry) return_entry_ok = true;
        }
      }
      if (!return_entry_ok) {
        throw Error("door return_entry is missing from the source room");
      }
    }
  }
  return campaign;
}

std::vector<int> read_int_seq(ryml::ConstNodeRef node) {
  std::vector<int> values;
  if (!node.readable() || !node.is_seq()) {
    return values;
  }
  for (ryml::ConstNodeRef child : node.children()) {
    values.push_back(yaml_io::parse_int_text(yaml_io::as_string(child.val()), "slot"));
  }
  return values;
}

}  // namespace

CampaignDef load_campaign_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return campaign_from_tree(document.tree.rootref());
}

CampaignDef load_campaign_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_campaign_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

std::string campaign_save_to_json(const CampaignSave& save) {
  std::string out = "{";
  out += "\"version\":" + std::to_string(save.version) + ",";
  out += "\"modded\":";
  out += save.modded ? "true," : "false,";
  out += "\"campaign_id\":" + json_escape(save.campaign_id) + ",";
  out += "\"world_seed\":" + json_escape(std::to_string(save.world_seed)) + ",";
  out += "\"procedural_seeds\":{";
  {
    std::vector<std::pair<std::string, std::uint64_t>> sorted_seeds(
        save.procedural_seeds.begin(), save.procedural_seeds.end());
    std::sort(sorted_seeds.begin(), sorted_seeds.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    for (std::size_t i = 0; i < sorted_seeds.size(); ++i) {
      if (i != 0) {
        out += ",";
      }
      out += json_escape(sorted_seeds[i].first) + ":" +
             json_escape(std::to_string(sorted_seeds[i].second));
    }
  }
  out += "},";
  out += "\"current_room\":" + json_escape(save.current_room) + ",";
  out += "\"cleared_encounters\":[";
  for (std::size_t i = 0; i < save.cleared_encounters.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    out += json_escape(save.cleared_encounters[i]);
  }
  out += "],\"doors\":[";
  bool first_door = true;
  for (const auto& door : save.doors) {
    if (!first_door) {
      out += ",";
    }
    first_door = false;
    out += "{\"id\":" + json_escape(door.first) + ",\"closed\":";
    out += door.second.closed ? "true" : "false";
    out += ",\"locked\":";
    out += door.second.locked ? "true" : "false";
    out += ",\"revealed\":";
    out += door.second.revealed ? "true" : "false";
    out += "}";
  }
  out += "],\"party\":[";
  for (std::size_t i = 0; i < save.party.size(); ++i) {
    const PartySaveRecord& member = save.party[i];
    if (i != 0) {
      out += ",";
    }
    out += "{\"id\":" + json_escape(member.id) + ",\"name\":" + json_escape(member.name);
    out += ",\"hp\":" + std::to_string(member.hp);
    out += ",\"max_hp\":" + std::to_string(member.max_hp);
    out += ",\"xp\":" + std::to_string(member.xp);
    out += ",\"level\":" + std::to_string(member.level);
    out += ",\"slots_remaining\":[";
    for (std::size_t s = 0; s < member.slots_remaining.size(); ++s) {
      if (s != 0) {
        out += ",";
      }
      out += std::to_string(member.slots_remaining[s]);
    }
    out += "],\"second_wind_available\":";
    out += member.second_wind_available ? "true" : "false";
    out += ",\"action_surge_available\":";
    out += member.action_surge_available ? "true" : "false";
    out += ",\"arcane_recovery_available\":";
    out += member.arcane_recovery_available ? "true" : "false";
    out += ",\"channel_divinity_remaining\":" + std::to_string(member.channel_divinity_remaining);
    out += ",\"hit_dice_remaining\":" + std::to_string(member.hit_dice_remaining);
    if (!member.sheet_json.empty()) {
      out += ",\"sheet\":" + member.sheet_json;
    }
    if (!member.inventory_json.empty()) {
      out += ",\"inventory\":" + member.inventory_json;
    }
    out += ",\"copper\":" + std::to_string(member.copper);
    out += "}";
  }
  out += "],\"room_containers\":{";
  bool first_container_room = true;
  for (const auto& room : save.room_containers) {
    if (!first_container_room) {
      out += ",";
    }
    first_container_room = false;
    out += json_escape(room.first) + ":[";
    for (std::size_t i = 0; i < room.second.size(); ++i) {
      if (i != 0) {
        out += ",";
      }
      const ContainerState& container = room.second[i];
      out += "{\"id\":" + json_escape(container.id);
      out += ",\"name\":" + json_escape(container.name);
      out += ",\"loot_table\":" + json_escape(container.loot_table);
      out += ",\"scene_node\":" + json_escape(container.scene_node);
      out += ",\"x\":" + std::to_string(container.x);
      out += ",\"y\":" + std::to_string(container.y);
      out += ",\"opened\":";
      out += container.opened ? "true" : "false";
      out += ",\"throwable\":";
      out += container.throwable ? "true" : "false";
      out += ",\"item\":" + json_escape(container.item);
      out += ",\"contents\":" + inventory_to_json(Inventory{container.contents, {}, 1});
      out += "}";
    }
    out += "]";
  }
  out += "},\"room_drops\":{";
  bool first_drop_room = true;
  for (const auto& room : save.room_drops) {
    if (!first_drop_room) {
      out += ",";
    }
    first_drop_room = false;
    out += json_escape(room.first) + ":[";
    for (std::size_t i = 0; i < room.second.size(); ++i) {
      if (i != 0) {
        out += ",";
      }
      const WorldDrop& drop = room.second[i];
      out += "{\"id\":" + json_escape(drop.id);
      out += ",\"source_id\":" + json_escape(drop.source_id);
      out += ",\"x\":" + std::to_string(drop.x);
      out += ",\"y\":" + std::to_string(drop.y);
      out += ",\"items\":" + inventory_to_json(Inventory{drop.items, {}, 1});
      out += "}";
    }
    out += "]";
  }
  out += "},\"flags\":{";
  bool first_flag = true;
  for (const auto& flag : save.flags) {
    if (!first_flag) {
      out += ",";
    }
    first_flag = false;
    out += json_escape(flag.first) + ":" + json_escape(flag.second);
  }
  out += "},\"quests\":[";
  for (std::size_t i = 0; i < save.quests.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    const QuestProgress& quest = save.quests[i];
    out += "{\"id\":" + json_escape(quest.quest_id) + ",\"status\":" + json_escape(quest.status);
    out += ",\"stage\":" + json_escape(quest.stage_id) + ",\"objectives\":{";
    bool first_objective = true;
    for (const auto& objective : quest.objectives) {
      if (!first_objective) {
        out += ",";
      }
      first_objective = false;
      out += json_escape(objective.first) + ":" + std::to_string(objective.second);
    }
    out += "}}";
  }
  out += "],\"npcs\":[";
  for (std::size_t i = 0; i < save.npcs.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    const NpcRuntime& npc = save.npcs[i];
    out += "{\"id\":" + json_escape(npc.id) + ",\"disposition\":" + json_escape(npc.disposition);
    out += ",\"hp\":" + std::to_string(npc.hp) + ",\"talked\":";
    out += npc.talked ? "true" : "false";
    out += ",\"alive\":";
    out += npc.alive ? "true" : "false";
    out += "}";
  }
  out += "],\"room_enemy_hp\":{";
  bool first_room = true;
  for (const auto& room : save.room_enemy_hp) {
    if (!first_room) {
      out += ",";
    }
    first_room = false;
    out += json_escape(room.first) + ":{";
    bool first_enemy = true;
    for (const auto& enemy : room.second) {
      if (!first_enemy) {
        out += ",";
      }
      first_enemy = false;
      out += json_escape(enemy.first) + ":" + std::to_string(enemy.second);
    }
    out += "}";
  }
  out += "},\"room_traps\":{";
  bool first_trap_room = true;
  for (const auto& room : save.room_traps) {
    if (!first_trap_room) {
      out += ",";
    }
    first_trap_room = false;
    out += json_escape(room.first) + ":[";
    for (std::size_t i = 0; i < room.second.size(); ++i) {
      if (i != 0) {
        out += ",";
      }
      const TrapSaveState& trap = room.second[i];
      out += "{\"id\":" + json_escape(trap.id);
      out += ",\"detected\":";
      out += trap.detected ? "true" : "false";
      out += ",\"disarmed\":";
      out += trap.disarmed ? "true" : "false";
      out += ",\"triggered\":";
      out += trap.triggered ? "true" : "false";
      out += "}";
    }
    out += "]";
  }
  out += "},\"ending_complete\":";
  out += save.ending_complete ? "true" : "false";
  out += ",\"ending_outcome\":" + json_escape(save.ending_outcome);
  out += ",\"shop_stock\":{";
  bool first_shop = true;
  for (const auto& shop : save.shop_stock) {
    if (!first_shop) {
      out += ",";
    }
    first_shop = false;
    out += json_escape(shop.first) + ":[";
    for (std::size_t i = 0; i < shop.second.size(); ++i) {
      if (i != 0) {
        out += ",";
      }
      const ShopStockRuntime& row = shop.second[i];
      out += "{\"item\":" + json_escape(row.item_id);
      out += ",\"remaining\":" + std::to_string(row.remaining);
      out += ",\"infinite\":";
      out += row.infinite ? "true" : "false";
      out += "}";
    }
    out += "]";
  }
  out += "},\"hours_since_long_rest\":" + std::to_string(save.hours_since_long_rest);
  if (!save.travel_origin.room.empty()) {
    out += ",\"travel_origin\":{\"room\":" + json_escape(save.travel_origin.room) +
           ",\"door\":" + json_escape(save.travel_origin.door) + "}";
  }
  out += ",\"room_area_doors\":{";
  bool first_area_room = true;
  for (const auto& room : save.room_area_doors) {
    if (!first_area_room) {
      out += ",";
    }
    first_area_room = false;
    out += json_escape(room.first) + ":[";
    for (std::size_t i = 0; i < room.second.size(); ++i) {
      if (i != 0) {
        out += ",";
      }
      const AreaDoorSaveState& door = room.second[i];
      out += "{\"id\":" + json_escape(door.id);
      out += ",\"closed\":";
      out += door.closed ? "true" : "false";
      out += ",\"locked\":";
      out += door.locked ? "true" : "false";
      out += ",\"revealed\":";
      out += door.revealed ? "true" : "false";
      out += "}";
    }
    out += "]";
  }
  out += "}}";
  return out;
}

CampaignSave campaign_save_from_json(const std::string& json) {
  auto document = yaml_io::parse_yaml(json);
  const auto root = document.tree.rootref();
  CampaignSave save;
  save.version = yaml_io::require_int(root, "version");
  if (save.version < kCampaignSaveVersionMin || save.version > kCampaignSaveVersion) {
    throw Error("unsupported campaign save version");
  }
  save.campaign_id = yaml_io::optional_string(root, "campaign_id");
  save.current_room = yaml_io::require_string(root, "current_room");
  if (yaml_io::has_child(root, "cleared_encounters")) {
    const auto cleared = root["cleared_encounters"];
    if (!cleared.is_seq()) {
      throw Error("cleared_encounters must be a sequence");
    }
    for (ryml::ConstNodeRef child : cleared.children()) {
      save.cleared_encounters.push_back(yaml_io::as_string(child.val()));
    }
  }
  if (yaml_io::has_child(root, "doors")) {
    const auto doors = root["doors"];
    if (!doors.is_seq()) {
      throw Error("doors must be a sequence");
    }
    for (ryml::ConstNodeRef child : doors.children()) {
      DoorState state;
      state.closed = yaml_io::optional_bool(child, "closed", false);
      state.locked = yaml_io::optional_bool(child, "locked", false);
      state.revealed = yaml_io::optional_bool(child, "revealed", true);
      save.doors[yaml_io::require_string(child, "id")] = state;
    }
  }
  if (yaml_io::has_child(root, "party")) {
    const auto party = root["party"];
    if (!party.is_seq()) {
      throw Error("party must be a sequence");
    }
    for (ryml::ConstNodeRef child : party.children()) {
      PartySaveRecord member;
      member.id = yaml_io::require_string(child, "id");
      member.name = yaml_io::optional_string(child, "name", member.id);
      member.hp = yaml_io::optional_int(child, "hp", 1);
      member.max_hp = yaml_io::optional_int(child, "max_hp", member.hp);
      member.xp = yaml_io::optional_int(child, "xp", 0);
      member.level = yaml_io::optional_int(child, "level", 1);
      if (yaml_io::has_child(child, "slots_remaining")) {
        member.slots_remaining = read_int_seq(child["slots_remaining"]);
        if (member.slots_remaining.size() > 10) {
          throw Error("save slots_remaining length does not match the character");
        }
        for (int slot : member.slots_remaining) {
          if (slot < 0) {
            throw Error("save slots_remaining values must be >= 0");
          }
        }
      }
      member.second_wind_available = yaml_io::optional_bool(child, "second_wind_available", false);
      member.action_surge_available = yaml_io::optional_bool(child, "action_surge_available", false);
      member.arcane_recovery_available =
          yaml_io::optional_bool(child, "arcane_recovery_available", false);
      member.channel_divinity_remaining =
          yaml_io::optional_int(child, "channel_divinity_remaining", 0);
      member.hit_dice_remaining = yaml_io::optional_int(child, "hit_dice_remaining", 1);
      member.copper = yaml_io::optional_int(child, "copper", 0);
      if (member.copper < 0) {
        throw Error("save copper must be >= 0");
      }
      if (yaml_io::has_child(child, "inventory")) {
        std::string dumped;
        // Inventory is stored as a nested JSON object.
        const auto inv = child["inventory"];
        if (inv.is_map()) {
          Inventory parsed;
          parsed.next_instance = yaml_io::optional_int(inv, "next_instance", 1);
          if (parsed.next_instance < 1 || parsed.next_instance > kMaxInventoryInstance) {
            throw Error("save inventory next_instance is out of range");
          }
          if (yaml_io::has_child(inv, "equipped")) {
            parsed.equipped.main_hand = yaml_io::optional_string(inv["equipped"], "main_hand");
            parsed.equipped.off_hand = yaml_io::optional_string(inv["equipped"], "off_hand");
            parsed.equipped.armor = yaml_io::optional_string(inv["equipped"], "armor");
          }
          if (yaml_io::has_child(inv, "items") && inv["items"].is_seq()) {
            for (ryml::ConstNodeRef item : inv["items"].children()) {
              ItemStack stack;
              stack.instance_id = yaml_io::require_string(item, "instance_id");
              stack.item_id = yaml_io::require_string(item, "item_id");
              stack.quantity = yaml_io::optional_int(item, "quantity", 1);
              if (stack.quantity < 0) {
                throw Error("save item quantity must be >= 0");
              }
              parsed.items.push_back(std::move(stack));
            }
          }
          auto require_equipped = [&](const std::string& instance) {
            if (instance.empty()) {
              return;
            }
            for (const ItemStack& stack : parsed.items) {
              if (stack.instance_id == instance) {
                return;
              }
            }
            throw Error("save equipped slot points at missing instance: " + instance);
          };
          require_equipped(parsed.equipped.main_hand);
          require_equipped(parsed.equipped.off_hand);
          require_equipped(parsed.equipped.armor);
          member.inventory_json = inventory_to_json(parsed);
        }
        (void)dumped;
      }
      if (yaml_io::has_child(child, "sheet")) {
        const auto sheet_node = child["sheet"];
        if (!sheet_node.is_map()) {
          throw Error("save party sheet is malformed");
        }
        try {
          member.sheet_json = sheet_to_json(sheet_from_tree(sheet_node));
        } catch (const std::exception&) {
          throw Error("save party sheet is malformed");
        }
      }
      if (member.max_hp < 1) {
        throw Error("save max_hp must be >= 1");
      }
      if (member.hp < 0 || member.hp > member.max_hp) {
        throw Error("save hp must be between 0 and max_hp");
      }
      if (member.level < 1 || member.level > 20) {
        throw Error("save level must be between 1 and 20");
      }
      save.party.push_back(std::move(member));
    }
  }
  {
    std::unordered_set<std::string> party_ids;
    for (const PartySaveRecord& member : save.party) {
      if (!party_ids.insert(member.id).second) {
        throw Error("duplicate party id in save: " + member.id);
      }
    }
  }
  if (yaml_io::has_child(root, "room_enemy_hp") && root["room_enemy_hp"].is_map()) {
    for (ryml::ConstNodeRef room : root["room_enemy_hp"].children()) {
      std::unordered_map<std::string, int> hp;
      if (room.is_map()) {
        for (ryml::ConstNodeRef enemy : room.children()) {
          const int value = yaml_io::parse_int_text(yaml_io::as_string(enemy.val()), "hp");
          if (value < 0) {
            throw Error("save enemy hp must be >= 0");
          }
          hp[yaml_io::as_string(enemy.key())] = value;
        }
      }
      save.room_enemy_hp[yaml_io::as_string(room.key())] = std::move(hp);
    }
  }
  auto read_contents = [](ryml::ConstNodeRef node) {
    Inventory parsed;
    if (node.readable() && node.is_map() && yaml_io::has_child(node, "items") &&
        node["items"].is_seq()) {
      for (ryml::ConstNodeRef item : node["items"].children()) {
        ItemStack stack;
        stack.instance_id = yaml_io::optional_string(item, "instance_id");
        stack.item_id = yaml_io::require_string(item, "item_id");
        stack.quantity = yaml_io::optional_int(item, "quantity", 1);
        if (stack.quantity < 0) {
          throw Error("save item quantity must be >= 0");
        }
        parsed.items.push_back(std::move(stack));
      }
    }
    return parsed.items;
  };
  if (yaml_io::has_child(root, "room_containers") && root["room_containers"].is_map()) {
    for (ryml::ConstNodeRef room : root["room_containers"].children()) {
      std::vector<ContainerState> containers;
      if (room.is_seq()) {
        for (ryml::ConstNodeRef child : room.children()) {
          ContainerState container;
          container.id = yaml_io::require_string(child, "id");
          container.name = yaml_io::optional_string(child, "name", container.id);
          container.loot_table = yaml_io::optional_string(child, "loot_table");
          container.scene_node = yaml_io::optional_string(child, "scene_node");
          container.x = yaml_io::optional_int(child, "x", 0);
          container.y = yaml_io::optional_int(child, "y", 0);
          container.opened = yaml_io::optional_bool(child, "opened", false);
          container.throwable = yaml_io::optional_bool(child, "throwable", false);
          container.item = yaml_io::optional_string(child, "item");
          if (yaml_io::has_child(child, "contents")) {
            container.contents = read_contents(child["contents"]);
          }
          containers.push_back(std::move(container));
        }
      }
      save.room_containers[yaml_io::as_string(room.key())] = std::move(containers);
    }
  }
  if (yaml_io::has_child(root, "room_drops") && root["room_drops"].is_map()) {
    for (ryml::ConstNodeRef room : root["room_drops"].children()) {
      std::vector<WorldDrop> drops;
      if (room.is_seq()) {
        for (ryml::ConstNodeRef child : room.children()) {
          WorldDrop drop;
          drop.id = yaml_io::require_string(child, "id");
          drop.source_id = yaml_io::optional_string(child, "source_id");
          drop.x = yaml_io::optional_int(child, "x", 0);
          drop.y = yaml_io::optional_int(child, "y", 0);
          if (yaml_io::has_child(child, "items")) {
            drop.items = read_contents(child["items"]);
          }
          drops.push_back(std::move(drop));
        }
      }
      save.room_drops[yaml_io::as_string(room.key())] = std::move(drops);
    }
  }
  if (yaml_io::has_child(root, "flags") && root["flags"].is_map()) {
    for (ryml::ConstNodeRef flag : root["flags"].children()) {
      save.flags[yaml_io::as_string(flag.key())] = yaml_io::as_string(flag.val());
    }
  }
  if (yaml_io::has_child(root, "quests") && root["quests"].is_seq()) {
    for (ryml::ConstNodeRef child : root["quests"].children()) {
      QuestProgress quest;
      quest.quest_id = yaml_io::require_string(child, "id");
      quest.status = yaml_io::optional_string(child, "status", "inactive");
      if (quest.status != "inactive" && quest.status != "active" && quest.status != "complete") {
        throw Error("save quest status must be inactive, active, or complete");
      }
      quest.stage_id = yaml_io::optional_string(child, "stage");
      if (yaml_io::has_child(child, "objectives") && child["objectives"].is_map()) {
        for (ryml::ConstNodeRef objective : child["objectives"].children()) {
          quest.objectives[yaml_io::as_string(objective.key())] =
              yaml_io::parse_int_text(yaml_io::as_string(objective.val()), "objective");
        }
      }
      save.quests.push_back(std::move(quest));
    }
  }
  if (yaml_io::has_child(root, "npcs") && root["npcs"].is_seq()) {
    for (ryml::ConstNodeRef child : root["npcs"].children()) {
      NpcRuntime npc;
      npc.id = yaml_io::require_string(child, "id");
      npc.disposition = yaml_io::optional_string(child, "disposition", "neutral");
      if (npc.disposition.empty()) {
        npc.disposition = "neutral";
      }
      npc.hp = yaml_io::optional_int(child, "hp", 1);
      if (npc.hp < 0) {
        throw Error("save NPC hp must be >= 0");
      }
      if (npc.disposition != "friendly" && npc.disposition != "neutral" &&
          npc.disposition != "hostile") {
        throw Error("save NPC disposition must be friendly, neutral, or hostile");
      }
      npc.talked = yaml_io::optional_bool(child, "talked", false);
      npc.alive = yaml_io::optional_bool(child, "alive", true);
      save.npcs.push_back(std::move(npc));
    }
  }
  if (yaml_io::has_child(root, "room_traps")) {
    const auto rooms = root["room_traps"];
    if (!rooms.is_map()) {
      throw Error("room_traps must be a map");
    }
    for (ryml::ConstNodeRef room : rooms.children()) {
      const std::string room_id = yaml_io::as_string(room.key());
      if (!room.is_seq()) {
        throw Error("room_traps entries must be sequences");
      }
      for (ryml::ConstNodeRef child : room.children()) {
        TrapSaveState trap;
        trap.id = yaml_io::require_string(child, "id");
        trap.detected = yaml_io::optional_bool(child, "detected", false);
        trap.disarmed = yaml_io::optional_bool(child, "disarmed", false);
        trap.triggered = yaml_io::optional_bool(child, "triggered", false);
        save.room_traps[room_id].push_back(std::move(trap));
      }
    }
  }
  save.ending_complete = yaml_io::optional_bool(root, "ending_complete", false);
  save.ending_outcome = yaml_io::optional_string(root, "ending_outcome");
  save.hours_since_long_rest = yaml_io::optional_int(root, "hours_since_long_rest", 24);
  save.modded = yaml_io::optional_bool(root, "modded", false);
  if (yaml_io::has_child(root, "shop_stock")) {
    const auto shops = root["shop_stock"];
    if (!shops.is_map()) {
      throw Error("shop_stock must be a map");
    }
    for (ryml::ConstNodeRef shop : shops.children()) {
      const std::string shop_id = yaml_io::as_string(shop.key());
      if (!shop.is_seq()) {
        throw Error("shop_stock entries must be sequences");
      }
      for (ryml::ConstNodeRef child : shop.children()) {
        ShopStockRuntime row;
        row.item_id = yaml_io::require_string(child, "item");
        row.remaining = yaml_io::optional_int(child, "remaining", 0);
        row.infinite = yaml_io::optional_bool(child, "infinite", false);
        save.shop_stock[shop_id].push_back(std::move(row));
      }
    }
  }
  if (yaml_io::has_child(root, "room_area_doors")) {
    const auto rooms = root["room_area_doors"];
    if (!rooms.is_map()) {
      throw Error("room_area_doors must be a map");
    }
    for (ryml::ConstNodeRef room : rooms.children()) {
      const std::string room_id = yaml_io::as_string(room.key());
      if (!room.is_seq()) {
        throw Error("room_area_doors entries must be sequences");
      }
      for (ryml::ConstNodeRef child : room.children()) {
        AreaDoorSaveState state;
        state.id = yaml_io::require_string(child, "id");
        state.closed = yaml_io::optional_bool(child, "closed", true);
        state.locked = yaml_io::optional_bool(child, "locked", false);
        state.revealed = yaml_io::optional_bool(child, "revealed", !state.closed);
        save.room_area_doors[room_id].push_back(std::move(state));
      }
    }
  }
  if (yaml_io::has_child(root, "world_seed")) {
    const std::string ws = yaml_io::optional_string(root, "world_seed", "0");
    try {
      save.world_seed = std::stoull(ws);
    } catch (...) {
      save.world_seed = 0;
    }
  }
  if (yaml_io::has_child(root, "travel_origin")) {
    const auto origin = root["travel_origin"];
    if (!origin.is_map()) {
      throw Error("travel_origin must be a map");
    }
    save.travel_origin.room = yaml_io::optional_string(origin, "room");
    save.travel_origin.door = yaml_io::optional_string(origin, "door");
  }
  if (yaml_io::has_child(root, "procedural_seeds")) {
    const auto pseeds = root["procedural_seeds"];
    if (pseeds.is_map()) {
      for (ryml::ConstNodeRef entry : pseeds.children()) {
        const std::string rid = yaml_io::as_string(entry.key());
        const std::string sval = entry.has_val() ? yaml_io::as_string(entry.val()) : "0";
        try {
          save.procedural_seeds[rid] = std::stoull(sval);
        } catch (...) {
        }
      }
    }
  }
  if (save.version < kCampaignSaveVersion) {
    save.version = kCampaignSaveVersion;
  }
  return save;
}

void save_campaign_file(const CampaignSave& save, const std::string& path) {
  const std::filesystem::path parent = std::filesystem::path(path).parent_path();
  if (!parent.empty()) {
    std::error_code ec;
    std::filesystem::create_directories(parent, ec);
  }
  std::ofstream out(path);
  if (!out) {
    throw Error("failed to write campaign save: " + path);
  }
  out << campaign_save_to_json(save);
}

CampaignSave load_campaign_save_file(const std::string& path) {
  yaml_io::SourceScope scope(path, {});
  return campaign_save_from_json(yaml_io::read_file(path));
}

CampaignSession::CampaignSession(DiceEngine& dice, Encounter& encounter)
    : dice_(dice), encounter_(encounter) {}

ImmersionDef CampaignSession::current_immersion() const {
  ImmersionDef immersion = encounter_.immersion();
  const CampaignRoom* room = find_room(current_room_);
  if (room != nullptr) {
    immersion = merge_immersion(immersion, room->immersion);
  }
  return immersion;
}

const CampaignRoom* CampaignSession::find_room(const std::string& id) const {
  for (const CampaignRoom& room : campaign_.rooms) {
    if (room.id == id) {
      return &room;
    }
  }
  return nullptr;
}

const CampaignEntry* CampaignSession::find_entry(const CampaignRoom& room,
                                                 const std::string& entry_id) const {
  for (const CampaignEntry& entry : room.entries) {
    if (entry.id == entry_id) {
      return &entry;
    }
  }
  return nullptr;
}

CampaignDoor* CampaignSession::find_door_mut(const std::string& id) {
  for (CampaignDoor& door : campaign_.doors) {
    if (door.id == id) {
      return &door;
    }
  }
  return nullptr;
}

const CampaignDoor* CampaignSession::door_at(const std::string& room_id, int x, int y) const {
  for (const CampaignDoor& door : campaign_.doors) {
    if (door.from_room != room_id) {
      continue;
    }
    for (const auto& cell : door.cells) {
      if (cell.first == x && cell.second == y) {
        return &door;
      }
    }
  }
  return nullptr;
}

bool CampaignSession::in_initiative() const {
  return encounter_.combat_active() || encounter_.mode() == PlayMode::Combat;
}

std::vector<Actor> CampaignSession::copy_party() const { return encounter_.party_members(); }

PartySaveRecord CampaignSession::record_from_actor(const Actor& actor) const {
  PartySaveRecord record;
  record.id = actor.id;
  record.name = actor.name;
  record.hp = actor.hp;
  record.max_hp = actor.max_hp;
  record.xp = actor.xp;
  record.level = actor.level;
  record.slots_remaining = actor.slots_remaining;
  record.second_wind_available = actor.second_wind_available;
  record.action_surge_available = actor.action_surge_available;
  record.arcane_recovery_available = actor.arcane_recovery_available;
  record.channel_divinity_remaining = actor.channel_divinity_remaining;
  record.hit_dice_remaining = actor.hit_dice_remaining;
  record.inventory_json = inventory_to_json(actor.inventory);
  record.copper = actor.copper;
  auto sheet = party_sheets_.find(actor.id);
  if (sheet != party_sheets_.end()) {
    record.sheet_json = sheet->second;
    try {
      CharacterSheet parsed = sheet_from_json(sheet->second);
      record.xp = parsed.xp;
      record.level = parsed.level;
      record.max_hp = parsed.max_hp;
    } catch (...) {
    }
  }
  return record;
}

void CampaignSession::apply_record_to_actor(Actor& actor, const PartySaveRecord& record) {
  actor.hp = record.hp;
  actor.max_hp = record.max_hp > 0 ? record.max_hp : actor.max_hp;
  actor.xp = record.xp;
  actor.level = record.level;
  if (!record.slots_remaining.empty()) {
    actor.slots_remaining = record.slots_remaining;
  }
  actor.second_wind_available = record.second_wind_available;
  actor.action_surge_available = record.action_surge_available;
  actor.arcane_recovery_available = record.arcane_recovery_available;
  actor.channel_divinity_remaining = record.channel_divinity_remaining;
  actor.hit_dice_remaining = record.hit_dice_remaining;
  if (!record.inventory_json.empty()) {
    encounter_.apply_inventory(actor, inventory_from_json(record.inventory_json));
  }
  actor.copper = record.copper;
}

void CampaignSession::apply_party_records(const std::vector<PartySaveRecord>& party) {
  for (const PartySaveRecord& record : party) {
    Actor* actor = encounter_.find_actor(record.id);
    if (actor == nullptr || actor->side != Side::Party) {
      continue;
    }
    apply_record_to_actor(*actor, record);
  }
}

void CampaignSession::remember_party_sheet(const std::string& actor_id,
                                           const std::string& sheet_json) {
  party_sheets_[actor_id] = sheet_json;
}

void CampaignSession::apply_party_progress_from_actors() {
  for (Actor& actor : encounter_.party_members()) {
    (void)actor;
  }
}

void CampaignSession::snapshot_current_room() {
  if (current_room_.empty()) {
    return;
  }
  std::unordered_map<std::string, int> hp;
  for (const Actor& actor : encounter_.actors()) {
    if (actor.side == Side::Enemy) {
      hp[actor.id] = actor.hp;
    }
  }
  room_enemy_hp_[current_room_] = std::move(hp);
  room_containers_[current_room_] = encounter_.containers();
  room_drops_[current_room_] = encounter_.drops();
  snapshot_room_traps();
  snapshot_room_area_doors();
  mark_cleared_if_needed();
}

void CampaignSession::restore_room_loot() {
  auto containers = room_containers_.find(current_room_);
  if (containers != room_containers_.end()) {
    encounter_.restore_containers(containers->second);
  }
  auto drops = room_drops_.find(current_room_);
  if (drops != room_drops_.end()) {
    encounter_.restore_drops(drops->second);
  }
}

void CampaignSession::mark_cleared_if_needed() {
  if (encounter_.encounter_cleared()) {
    cleared_.insert(encounter_.encounter_id());
  }
}

void CampaignSession::restore_room_enemies() {
  auto found = room_enemy_hp_.find(current_room_);
  if (found == room_enemy_hp_.end()) {
    if (cleared_.count(encounter_.encounter_id()) != 0) {
      for (const Actor& actor : encounter_.actors()) {
        if (actor.side == Side::Enemy) {
          encounter_.set_actor_hp(actor.id, 0);
        }
      }
    }
    return;
  }
  for (const auto& enemy : found->second) {
    if (encounter_.find_actor(enemy.first) != nullptr) {
      encounter_.set_actor_hp(enemy.first, enemy.second);
    }
  }
}

void CampaignSession::carry_party_to_entry(const std::vector<Actor>& party, GridPos anchor) {
  encounter_.install_carried_party(party, anchor);
}

void CampaignSession::dev_enter_room(const std::string& room_id) {
  travel_origin_ = {};
  load_room(room_id, "start", {});
}

void CampaignSession::load_room(const std::string& room_id, const std::string& entry_id,
                                const std::vector<Actor>& carried_party) {
  const CampaignRoom* room = find_room(room_id);
  if (room == nullptr) {
    throw Error("unknown campaign room: " + room_id);
  }
  const int hours = encounter_.hours_since_long_rest();
  std::uint64_t room_seed = world_seed_ != 0 ? world_seed_ : dice_.seed();
  if (auto it = procedural_seeds_.find(room_id); it != procedural_seeds_.end() && it->second != 0) {
    room_seed = it->second;
  }
  encounter_.load_from_data_root(data_root_, room->encounter, room_seed);
  if (encounter_.generated_dungeon().has_value()) {
    const GeneratedDungeon& gen = *encounter_.generated_dungeon();
    procedural_seeds_[room_id] = gen.seed;
    if (!gen.return_door_cells.empty()) {
      for (CampaignDoor& door : campaign_.doors) {
        if (door.from_room == room_id) {
          door.cells = gen.return_door_cells;
        }
      }
    }
  }
  encounter_.set_hours_since_long_rest(hours);
  encounter_.apply_immersion_overlay(room->immersion);
  encounter_.apply_rest_overlay(room->rest, room->rest_interrupt);
  current_room_ = room_id;
  if (!carried_party.empty()) {
    GridPos anchor{1, 1};
    if (encounter_.generated_dungeon().has_value()) {
      anchor = encounter_.generated_dungeon()->entrance;
    } else if (!entry_id.empty()) {
      const CampaignEntry* entry = find_entry(*room, entry_id);
      if (entry == nullptr) {
        throw Error("unknown room entry: " + entry_id);
      }
      anchor = GridPos{entry->x, entry->y};
    } else if (!room->entries.empty()) {
      anchor = GridPos{room->entries.front().x, room->entries.front().y};
    }
    carry_party_to_entry(carried_party, anchor);
  }
  restore_room_enemies();
  restore_room_loot();
  restore_room_traps();
  restore_room_area_doors();
  encounter_.restore_npc_runtime();
  encounter_.refresh_npc_hostility();
  encounter_.start_exploration();
  encounter_.note_room_entered(room_id);
  encounter_.setup_single_player(player_id_, leader_id_);
  encounter_.set_prompt_reactions(true);
  door_rearm_cooldown_ = 1.0f;
  arrival_door_id_.clear();
  if (const Actor* leader = encounter_.find_actor(encounter_.leader_id())) {
    const GridPos cell = feet_to_cell(leader->world);
    if (const CampaignDoor* door = door_at(current_room_, cell.x, cell.y)) {
      arrival_door_id_ = door->id;
    }
  }
  GameplayEvent entered;
  entered.key = "room_entered";
  entered.source_id = room->id;
  entered.target_id = room->name.empty() ? room->id : room->name;
  encounter_.emit_gameplay(std::move(entered));
}

std::string CampaignSession::current_room_name() const {
  if (const CampaignRoom* room = find_room(current_room_)) {
    return room->name.empty() ? room->id : room->name;
  }
  return current_room_;
}

void CampaignSession::add_blocked_cells(const std::vector<GridPos>& cells) {
  std::vector<GridPos> filtered;
  filtered.reserve(cells.size());
  const CampaignRoom* room = find_room(current_room_);
  for (const GridPos& cell : cells) {
    bool protect = false;
    if (door_at(current_room_, cell.x, cell.y) != nullptr) {
      protect = true;
    }
    if (!protect && room != nullptr) {
      for (const CampaignEntry& entry : room->entries) {
        if (std::abs(entry.x - cell.x) <= 1 && std::abs(entry.y - cell.y) <= 1) {
          protect = true;
          break;
        }
      }
    }
    if (!protect) {
      filtered.push_back(cell);
    }
  }
  encounter_.add_blocked_cells(filtered);
}

void CampaignSession::continue_from_save(const std::string& data_root,
                                         const std::string& campaign_relative,
                                         const std::string& save_path) {
  const std::string play_root = play_data_root(data_root);
  const DiagnosticBag lint = validate_campaign_pack(play_root, campaign_relative);
  if (lint.has_errors()) {
    throw Error(lint.format_all());
  }
  const CampaignSave save = load_campaign_save_file(save_path);
  data_root_ = play_root;
  const std::string schema_root =
      resolve_runtime_schema_root(play_root);
  std::string campaign_path = join_path(play_root, campaign_relative);
  if (!std::filesystem::exists(campaign_path)) {
    const MountedPack mount = active_mount();
    if (!mount.data_root.empty() && !mount.campaign_relative.empty()) {
      campaign_path = join_path(mount.data_root, campaign_relative.empty() ? mount.campaign_relative
                                                                          : campaign_relative);
      if (std::filesystem::exists(campaign_path)) {
        data_root_ = mount.data_root;
      }
    }
  }
  campaign_ = load_campaign_file(
      campaign_path,
      join_path(resolve_runtime_schema_root(data_root_),
                "campaign.schema.yaml"));
  campaign_active_ = true;
  doors_.clear();
  for (const CampaignDoor& door : campaign_.doors) {
    doors_[door.id] = DoorState{door.closed, door.locked, !door.hidden};
  }
  cleared_.clear();
  room_enemy_hp_.clear();
  room_containers_.clear();
  room_drops_.clear();
  room_traps_.clear();
  room_area_doors_.clear();
  ending_complete_ = false;
  ending_outcome_.clear();
  encounter_.narrative() = NarrativeState{};
  apply_save(save);
}

void CampaignSession::start(const std::string& data_root, const std::string& campaign_relative) {
  const std::string play_root = play_data_root(data_root);
  const DiagnosticBag lint = validate_campaign_pack(play_root, campaign_relative);
  if (lint.has_errors()) {
    throw Error(lint.format_all());
  }
  data_root_ = play_root;
  const std::string schema_root =
      resolve_runtime_schema_root(play_root);
  std::string campaign_path = join_path(play_root, campaign_relative);
  if (!std::filesystem::exists(campaign_path)) {
    const MountedPack mount = active_mount();
    if (!mount.data_root.empty()) {
      const std::string relative =
          campaign_relative.empty() ? mount.campaign_relative : campaign_relative;
      const std::string mounted_path = join_path(mount.data_root, relative);
      if (std::filesystem::exists(mounted_path)) {
        data_root_ = mount.data_root;
        campaign_path = mounted_path;
      }
    }
  }
  campaign_ = load_campaign_file(campaign_path,
                                 join_path(resolve_runtime_schema_root(data_root_),
                                           "campaign.schema.yaml"));
  campaign_active_ = true;
  doors_.clear();
  for (const CampaignDoor& door : campaign_.doors) {
    doors_[door.id] = DoorState{door.closed, door.locked, !door.hidden};
  }
  cleared_.clear();
  room_enemy_hp_.clear();
  room_containers_.clear();
  room_drops_.clear();
  room_traps_.clear();
  room_area_doors_.clear();
  world_seed_ = dice_.seed() != 0 ? dice_.seed() : 42ULL;
  procedural_seeds_.clear();
  travel_origin_ = {};
  ending_complete_ = false;
  ending_outcome_.clear();
  encounter_.narrative() = NarrativeState{};
  load_room(campaign_.start_room, {}, {});
  if (campaign_.starting_copper > 0) {
    for (const Actor& member : encounter_.party_members()) {
      Actor* actor = encounter_.find_actor(member.id);
      if (actor != nullptr) {
        actor->copper += campaign_.starting_copper;
      }
    }
  }
}

void CampaignSession::start_single_encounter(const std::string& data_root,
                                             const std::string& encounter_relative) {
  const std::string play_root = play_data_root(data_root);
  const DiagnosticBag lint = validate_campaign_pack(play_root, encounter_relative);
  if (lint.has_errors()) {
    throw Error(lint.format_all());
  }
  data_root_ = play_root;
  campaign_ = CampaignDef{};
  campaign_active_ = false;
  current_room_ = encounter_relative;
  doors_.clear();
  cleared_.clear();
  room_enemy_hp_.clear();
  encounter_.load_from_data_root(play_root, encounter_relative);
  encounter_.start_exploration();
  encounter_.setup_single_player(player_id_, leader_id_);
  encounter_.set_prompt_reactions(true);
}

void CampaignSession::setup_single_player(const std::string& player_id,
                                          const std::string& leader_id) {
  player_id_ = player_id;
  leader_id_ = leader_id;
  encounter_.setup_single_player(player_id, leader_id);
}

IntentResult CampaignSession::submit(const Intent& intent) {
  IntentResult result = encounter_.submit(intent);
  if (result.ok && intent.type == IntentType::Search) {
    Actor* searcher = encounter_.find_actor(intent.actor_id);
    reveal_hidden_doors(true, searcher);
  }
  for (const std::string& door_id : encounter_.take_pending_door_unlocks()) {
    doors_[door_id] = DoorState{false, false, true};
    for (const CampaignDoor& door : campaign_.doors) {
      if (door.id != door_id) {
        continue;
      }
      for (const CampaignDoor& other : campaign_.doors) {
        if (other.from_room == door.to_room && other.to_room == door.from_room) {
          doors_[other.id] = DoorState{false, false, true};
        }
      }
    }
  }
  encounter_.refresh_npc_hostility();
  maybe_complete_ending();
  return result;
}

CampaignDoorDestination CampaignSession::door_destination(const CampaignDoor& door) const {
  CampaignDoorDestination result{door.to_room, door.to_entry};
  if (!door.return_to_origin || travel_origin_.room.empty()) return result;
  const CampaignRoom* room = find_room(travel_origin_.room);
  const CampaignDoor* origin = nullptr;
  for (const CampaignDoor& candidate : campaign_.doors) {
    if (candidate.id == travel_origin_.door && candidate.from_room == travel_origin_.room) {
      origin = &candidate;
      break;
    }
  }
  if (room == nullptr || origin == nullptr) return result;
  if (!origin->return_entry.empty() && find_entry(*room, origin->return_entry) != nullptr) {
    return {room->id, origin->return_entry};
  }

  // Prefer a named arrival point near the door used to enter. Do not arrive on
  // another travel door when a safe entry is available.
  const CampaignEntry* best = nullptr;
  int best_score = 0;
  for (const CampaignEntry& entry : room->entries) {
    if (door_at(room->id, entry.x, entry.y) != nullptr) continue;
    int distance = -1;
    for (const auto& cell : origin->cells) {
      const int d = std::max(std::abs(entry.x - cell.first), std::abs(entry.y - cell.second));
      if (distance < 0 || d < distance) distance = d;
    }
    if (distance < 0) continue;
    int score = distance * 4;
    const bool reverse_entry = std::any_of(campaign_.doors.begin(), campaign_.doors.end(),
        [&](const CampaignDoor& other) {
          return other.to_room == room->id && other.to_entry == entry.id &&
                 other.from_room == origin->to_room;
        });
    if (!reverse_entry) score += 1;
    if (best == nullptr || score < best_score) {
      best = &entry;
      best_score = score;
    }
  }
  if (best != nullptr) return {room->id, best->id};
  return result;
}

namespace {
// Rooms inside a building are connected by doors that do not return to an origin.
// Only rooms containing a return exit, and rooms reachable from them, form such a building.
bool internal_return_transition(const CampaignDef& campaign, const std::string& from,
                                const std::string& to) {
  for (const CampaignDoor& exit : campaign.doors) {
    if (!exit.return_to_origin) continue;
    std::unordered_set<std::string> seen{exit.from_room};
    std::vector<std::string> pending{exit.from_room};
    while (!pending.empty()) {
      const std::string room = std::move(pending.back());
      pending.pop_back();
      for (const CampaignDoor& door : campaign.doors) {
        if (!door.return_to_origin && door.from_room == room && seen.insert(door.to_room).second) {
          pending.push_back(door.to_room);
        }
      }
    }
    if (seen.count(from) != 0) {
      return seen.count(to) != 0;
    }
  }
  return false;
}
}  // namespace

bool CampaignSession::try_door_transition() {
  if (!campaign_active_ || in_initiative()) {
    return false;
  }
  const Actor* leader = encounter_.find_actor(encounter_.leader_id());
  if (leader == nullptr || !leader->conscious()) {
    return false;
  }
  const GridPos cell = feet_to_cell(leader->world);
  const CampaignDoor* door = door_at(current_room_, cell.x, cell.y);
  if (door == nullptr) {
    arrival_door_id_.clear();
    return false;
  }
  if (!arrival_door_id_.empty() && door->id == arrival_door_id_) {
    return false;
  }
  if (door_rearm_cooldown_ > 0.0f) {
    return false;
  }
  const DoorState state = doors_[door->id];
  if (!state.revealed) {
    return false;
  }
  if (state.locked) {
    return false;
  }
  if (state.closed) {
    return false;
  }
  snapshot_current_room();
  const std::vector<Actor> party = copy_party();
  const CampaignDoorDestination destination = door_destination(*door);
  CampaignTravelOrigin next_origin = travel_origin_;
  if (door->return_to_origin) {
    next_origin = {};
  } else if (!internal_return_transition(campaign_, current_room_, door->to_room)) {
    next_origin = {current_room_, door->id};
  }
  load_room(destination.room, destination.entry, party);
  travel_origin_ = std::move(next_origin);
  if (door->travel_hours > 0) {
    encounter_.advance_time(door->travel_hours);
  }
  GameplayEvent event;
  event.key = "door_open";
  event.source_id = door->id;
  encounter_.emit_gameplay(std::move(event));
  return true;
}

void CampaignSession::advance_exploration(float seconds) {
  if (door_rearm_cooldown_ > 0.0f && seconds > 0.0f) {
    door_rearm_cooldown_ = std::max(0.0f, door_rearm_cooldown_ - seconds);
  }
  encounter_.advance_exploration(seconds);
  reveal_hidden_doors(false, nullptr);
  maybe_complete_ending();
  try_door_transition();
}

void CampaignSession::reveal_hidden_doors(bool active_search, Actor* searcher) {
  if (!campaign_active_) {
    return;
  }
  for (const CampaignDoor& door : campaign_.doors) {
    if (door.from_room != current_room_ || !door.hidden) {
      continue;
    }
    DoorState& state = doors_[door.id];
    if (state.revealed) {
      continue;
    }
    std::vector<Actor*> searchers;
    if (searcher != nullptr) {
      searchers.push_back(searcher);
    } else {
      for (const Actor& member : encounter_.party_members()) {
        Actor* actor = encounter_.find_actor(member.id);
        if (actor != nullptr) {
          searchers.push_back(actor);
        }
      }
    }
    for (Actor* actor : searchers) {
      if (actor == nullptr || !actor->conscious()) {
        continue;
      }
      bool near = false;
      for (const auto& cell : door.cells) {
        const int dx = std::abs(actor->position.x - cell.first);
        const int dy = std::abs(actor->position.y - cell.second);
        if (std::max(dx, dy) * 5 <= 15) {
          near = true;
        }
      }
      if (!near) {
        continue;
      }
      if (!active_search && actor->passive_perception >= door.perception_dc) {
        state.revealed = true;
        state.closed = false;
        state.locked = false;
        break;
      }
      if (active_search) {
        CheckRequest request;
        request.scores = actor->abilities;
        request.ability = Ability::Wisdom;
        request.dc = door.perception_dc;
        request.level = actor->level;
        request.proficient = actor->perception_bonus > actor->abilities.modifier(Ability::Wisdom);
        request.source_id = actor->id;
        CheckResult rolled = ability_check(dice_, request, nullptr);
        rolled.total = rolled.natural + actor->perception_bonus;
        rolled.success = rolled.total >= door.perception_dc;
        encounter_.note(actor->name + " Perception check: d20=" + std::to_string(rolled.natural) +
                        " total=" + std::to_string(rolled.total) + " vs DC " +
                        std::to_string(door.perception_dc));
        if (rolled.success) {
          state.revealed = true;
          state.closed = false;
          state.locked = false;
          break;
        }
      }
    }
    if (state.revealed) {
      const std::string door_name = door.name.empty() ? door.id : door.name;
      encounter_.note("Hidden door found: " + door_name);
      for (const CampaignDoor& other : campaign_.doors) {
        if (other.from_room == door.to_room && other.to_room == door.from_room) {
          doors_[other.id].revealed = true;
          doors_[other.id].closed = false;
          doors_[other.id].locked = false;
        }
      }
    }
  }
}

void CampaignSession::maybe_complete_ending() {
  if (!campaign_active_ || ending_complete_ || campaign_.ending.boss.empty()) {
    return;
  }
  if (current_room_ != campaign_.ending.room) {
    return;
  }
  const Actor* boss = encounter_.find_actor(campaign_.ending.boss);
  if (boss == nullptr || (boss->hp > 0 && boss->alive())) {
    return;
  }
  ending_complete_ = true;
  ending_outcome_ = "victory";
  ending_title_ = campaign_.ending.title;
  ending_epilogue_ = campaign_.ending.epilogue;
  for (const CampaignEndingVariant& variant : campaign_.ending.variants) {
    auto found = encounter_.narrative().flags.find(variant.flag);
    if (found != encounter_.narrative().flags.end() && found->second != "false" &&
        found->second != "0" && !found->second.empty()) {
      if (!variant.title.empty()) {
        ending_title_ = variant.title;
      }
      if (!variant.epilogue.empty()) {
        ending_epilogue_ = variant.epilogue;
      }
      if (!variant.outcome.empty()) {
        ending_outcome_ = variant.outcome;
      }
      break;
    }
  }
  encounter_.narrative().flags[campaign_.ending.victory_flag] = "true";
}

std::vector<std::string> CampaignSession::revealed_hidden_doors() const {
  std::vector<std::string> ids;
  for (const CampaignDoor& door : campaign_.doors) {
    if (!door.hidden) {
      continue;
    }
    auto found = doors_.find(door.id);
    if (found != doors_.end() && found->second.revealed) {
      ids.push_back(door.id);
    }
  }
  return ids;
}

void CampaignSession::snapshot_room_traps() const {
  if (current_room_.empty()) {
    return;
  }
  std::vector<TrapSaveState> saved;
  for (const TrapRuntime& trap : encounter_.traps()) {
    TrapSaveState state;
    state.id = trap.def.id;
    state.detected = trap.detected;
    state.disarmed = trap.disarmed;
    state.triggered = trap.triggered;
    saved.push_back(std::move(state));
  }
  room_traps_[current_room_] = std::move(saved);
}

void CampaignSession::snapshot_room_area_doors() const {
  if (current_room_.empty()) {
    return;
  }
  room_area_doors_[current_room_] = encounter_.capture_area_doors();
}

void CampaignSession::restore_room_area_doors() {
  auto found = room_area_doors_.find(current_room_);
  if (found == room_area_doors_.end()) {
    return;
  }
  encounter_.restore_area_doors(found->second);
}

void CampaignSession::restore_room_traps() {
  auto found = room_traps_.find(current_room_);
  if (found == room_traps_.end()) {
    return;
  }
  std::vector<TrapRuntime> restored;
  for (const TrapSaveState& saved : found->second) {
    TrapRuntime runtime;
    runtime.def.id = saved.id;
    runtime.detected = saved.detected;
    runtime.disarmed = saved.disarmed;
    runtime.triggered = saved.triggered;
    restored.push_back(std::move(runtime));
  }
  encounter_.restore_traps(restored);
}

bool CampaignSession::run_ai_if_needed() {
  const bool ran = encounter_.run_ai_if_needed();
  maybe_complete_ending();
  return ran;
}

CampaignSave CampaignSession::capture_save() const {
  CampaignSave save;
  save.version = kCampaignSaveVersion;
  save.modded = active_content_modded();
  save.campaign_id = campaign_active_ ? campaign_.id : encounter_.encounter_id();
  save.current_room = current_room_.empty() ? encounter_.encounter_id() : current_room_;
  save.cleared_encounters.assign(cleared_.begin(), cleared_.end());
  save.doors = doors_;
  for (const Actor& actor : encounter_.actors()) {
    if (actor.side == Side::Party) {
      save.party.push_back(record_from_actor(actor));
    }
  }
  save.room_enemy_hp = room_enemy_hp_;
  save.room_containers = room_containers_;
  save.room_drops = room_drops_;
  save.flags = encounter_.narrative().flags;
  for (const auto& quest : encounter_.narrative().quests) {
    save.quests.push_back(quest.second);
  }
  std::unordered_map<std::string, NpcRuntime> npc_state = encounter_.narrative().npcs;
  for (const Actor& actor : encounter_.actors()) {
    if (!actor.is_npc) {
      continue;
    }
    NpcRuntime runtime = npc_state[actor.id];
    runtime.id = actor.id;
    if (!actor.disposition.empty()) {
      runtime.disposition = actor.disposition;
    } else if (runtime.disposition.empty()) {
      runtime.disposition = "neutral";
    }
    runtime.hp = actor.hp;
    runtime.alive = actor.alive() && actor.hp > 0;
    npc_state[actor.id] = runtime;
  }
  for (auto& npc : npc_state) {
    if (npc.second.disposition.empty()) {
      npc.second.disposition = "neutral";
    }
    save.npcs.push_back(npc.second);
  }
  if (!current_room_.empty()) {
    std::unordered_map<std::string, int> hp;
    for (const Actor& actor : encounter_.actors()) {
      if (actor.side == Side::Enemy) {
        hp[actor.id] = actor.hp;
      }
    }
    save.room_enemy_hp[current_room_] = std::move(hp);
    save.room_containers[current_room_] = encounter_.containers();
    save.room_drops[current_room_] = encounter_.drops();
    snapshot_room_traps();
  }
  save.room_traps = room_traps_;
  snapshot_room_area_doors();
  save.room_area_doors = room_area_doors_;
  save.ending_complete = ending_complete_;
  save.ending_outcome = ending_outcome_;
  save.shop_stock = encounter_.shop_stock();
  save.hours_since_long_rest = encounter_.hours_since_long_rest();
  save.world_seed = world_seed_;
  save.procedural_seeds = procedural_seeds_;
  save.travel_origin = travel_origin_;
  return save;
}

void CampaignSession::apply_save(const CampaignSave& save) {
  if (save.version < kCampaignSaveVersionMin || save.version > kCampaignSaveVersion) {
    throw Error("unsupported campaign save version");
  }
  std::unordered_set<std::string> party_ids;
  for (const PartySaveRecord& member : save.party) {
    if (!party_ids.insert(member.id).second) {
      throw Error("duplicate party id in save: " + member.id);
    }
    if (member.max_hp < 1 || member.hp < 0 || member.hp > member.max_hp) {
      throw Error("save hp must be between 0 and max_hp");
    }
    if (member.level < 1 || member.level > 20) {
      throw Error("save level must be between 1 and 20");
    }
    if (!member.inventory_json.empty()) {
      const Inventory inventory = inventory_from_json(member.inventory_json);
      if (inventory.next_instance < 1 || inventory.next_instance > kMaxInventoryInstance) {
        throw Error("save inventory next_instance is out of range");
      }
      for (const ItemStack& stack : inventory.items) {
        if (stack.quantity < 0) {
          throw Error("save item quantity must be >= 0");
        }
      }
    }
    if (!member.sheet_json.empty()) {
      try {
        (void)sheet_from_json(member.sheet_json);
      } catch (const std::exception&) {
        throw Error("save party sheet is malformed");
      }
    }
    if (member.slots_remaining.size() > 10) {
      throw Error("save slots_remaining length does not match the character");
    }
  }
  if (campaign_active_) {
    if (!save.campaign_id.empty() && save.campaign_id != campaign_.id) {
      throw Error("save campaign_id is unknown: " + save.campaign_id);
    }
    if (find_room(save.current_room) == nullptr) {
      throw Error("save current_room is unknown: " + save.current_room);
    }
    for (const auto& door : save.doors) {
      if (find_door_mut(door.first) == nullptr) {
        throw Error("save door id is unknown: " + door.first);
      }
    }
  }
  doors_ = save.doors;
  if (campaign_active_) {
    for (const CampaignDoor& door : campaign_.doors) {
      if (doors_.count(door.id) == 0) {
        doors_[door.id] = DoorState{door.closed, door.locked, !door.hidden};
      }
    }
  }
  room_containers_ = save.room_containers;
  room_drops_ = save.room_drops;
  room_traps_ = save.room_traps;
  room_area_doors_ = save.room_area_doors;
  world_seed_ = save.world_seed != 0 ? save.world_seed : (dice_.seed() != 0 ? dice_.seed() : 42ULL);
  procedural_seeds_ = save.procedural_seeds;
  travel_origin_ = save.travel_origin;
  ending_complete_ = save.ending_complete;
  ending_outcome_ = save.ending_outcome;
  ending_title_ = campaign_.ending.title;
  ending_epilogue_ = campaign_.ending.epilogue;
  encounter_.restore_shop_stock(save.shop_stock);
  encounter_.set_hours_since_long_rest(save.hours_since_long_rest);
  cleared_.clear();
  for (const std::string& id : save.cleared_encounters) {
    cleared_.insert(id);
  }
  room_enemy_hp_ = save.room_enemy_hp;
  NarrativeState narrative;
  narrative.flags = save.flags;
  for (const QuestProgress& quest : save.quests) {
    narrative.quests[quest.quest_id] = quest;
  }
  for (const NpcRuntime& npc : save.npcs) {
    narrative.npcs[npc.id] = npc;
  }
  encounter_.narrative() = narrative;
  for (const PartySaveRecord& member : save.party) {
    if (!member.sheet_json.empty()) {
      party_sheets_[member.id] = member.sheet_json;
    }
  }
  if (campaign_active_) {
    load_room(save.current_room, {}, {});
  }
  for (const PartySaveRecord& member : save.party) {
    const Actor* actor = encounter_.find_actor(member.id);
    if (actor == nullptr || actor->side != Side::Party) {
      throw Error("save party id is unknown: " + member.id);
    }
    if (!member.slots_remaining.empty()) {
      const std::size_t n = member.slots_remaining.size();
      const std::size_t current = actor->slots_remaining.size();
      const std::size_t maximum = actor->slots_max.size();
      const bool caster = current > 1 || maximum > 1;
      const bool length_ok =
          n <= 10 && (n == current || n == maximum || (caster && n >= 1 && n <= 10) ||
                      (!caster && n <= 1));
      if (!length_ok) {
        throw Error("save slots_remaining length does not match the character");
      }
    }
  }
  if (campaign_active_) {
    apply_party_records(save.party);
  } else {
    apply_party_records(save.party);
    restore_room_enemies();
  }
  for (const auto& room : save.room_enemy_hp) {
    for (const auto& enemy : room.second) {
      if (enemy.second < 0) {
        throw Error("save enemy hp must be >= 0");
      }
    }
  }
  if (campaign_active_ || true) {
    for (const auto& room : save.room_enemy_hp) {
      if (room.first != current_room_ && room.first != encounter_.encounter_id()) {
        continue;
      }
      for (const auto& enemy : room.second) {
        const Actor* actor = encounter_.find_actor(enemy.first);
        if (actor == nullptr || actor->side != Side::Enemy) {
          throw Error("save enemy id is unknown: " + enemy.first);
        }
      }
    }
  }
  for (const NpcRuntime& npc : save.npcs) {
    if (npc.hp < 0) {
      throw Error("save NPC hp must be >= 0");
    }
    if (npc.disposition.empty()) {
      continue;
    }
    if (npc.disposition != "friendly" && npc.disposition != "neutral" &&
        npc.disposition != "hostile") {
      throw Error("save NPC disposition must be friendly, neutral, or hostile");
    }
  }
  for (const PartySaveRecord& member : save.party) {
    if (member.inventory_json.empty()) {
      continue;
    }
    const Inventory inventory = inventory_from_json(member.inventory_json);
    for (const ItemStack& stack : inventory.items) {
      if (find_item(encounter_.items(), stack.item_id) == nullptr) {
        throw Error("save item id is unknown: " + stack.item_id);
      }
    }
  }
  for (const QuestProgress& quest : save.quests) {
    const auto& quests = encounter_.quests();
    auto found = quests.find(quest.quest_id);
    if (found == quests.end()) {
      throw Error("save quest id is unknown: " + quest.quest_id);
    }
    if (!quest.stage_id.empty()) {
      bool stage_ok = false;
      for (const QuestStage& stage : found->second.stages) {
        if (stage.id == quest.stage_id) {
          stage_ok = true;
          break;
        }
      }
      if (!stage_ok) {
        throw Error("save stage id is unknown: " + quest.stage_id);
      }
    }
  }
}

void CampaignSession::save_to_file(const std::string& path) const {
  save_campaign_file(capture_save(), path);
}

void CampaignSession::load_from_file(const std::string& path) {
  apply_save(load_campaign_save_file(path));
}

CampaignSave capture_encounter_save(const Encounter& encounter, const std::string& current_room) {
  CampaignSave save;
  save.version = kCampaignSaveVersion;
  save.campaign_id = encounter.encounter_id();
  save.current_room = current_room.empty() ? encounter.encounter_id() : current_room;
  if (encounter.encounter_cleared()) {
    save.cleared_encounters.push_back(encounter.encounter_id());
  }
  for (const Actor& actor : encounter.actors()) {
    if (actor.side != Side::Party) {
      continue;
    }
    PartySaveRecord record;
    record.id = actor.id;
    record.name = actor.name;
    record.hp = actor.hp;
    record.max_hp = actor.max_hp;
    record.xp = actor.xp;
    record.level = actor.level;
    record.slots_remaining = actor.slots_remaining;
    record.second_wind_available = actor.second_wind_available;
    record.action_surge_available = actor.action_surge_available;
    record.arcane_recovery_available = actor.arcane_recovery_available;
    record.channel_divinity_remaining = actor.channel_divinity_remaining;
    record.hit_dice_remaining = actor.hit_dice_remaining;
    record.inventory_json = inventory_to_json(actor.inventory);
    record.copper = actor.copper;
    save.party.push_back(std::move(record));
  }
  save.room_area_doors[save.current_room] = encounter.capture_area_doors();
  return save;
}

void apply_encounter_save(Encounter& encounter, const CampaignSave& save) {
  for (const PartySaveRecord& record : save.party) {
    Actor* actor = encounter.find_actor(record.id);
    if (actor == nullptr) {
      continue;
    }
    actor->hp = record.hp;
    actor->max_hp = record.max_hp;
    actor->xp = record.xp;
    actor->level = record.level;
    if (!record.slots_remaining.empty()) {
      actor->slots_remaining = record.slots_remaining;
    }
    actor->second_wind_available = record.second_wind_available;
    actor->action_surge_available = record.action_surge_available;
    actor->arcane_recovery_available = record.arcane_recovery_available;
    actor->channel_divinity_remaining = record.channel_divinity_remaining;
    actor->hit_dice_remaining = record.hit_dice_remaining;
    if (!record.inventory_json.empty()) {
      encounter.apply_inventory(*actor, inventory_from_json(record.inventory_json));
    }
    actor->copper = record.copper;
  }
  encounter.restore_shop_stock(save.shop_stock);
  encounter.set_hours_since_long_rest(save.hours_since_long_rest);
  auto area = save.room_area_doors.find(save.current_room);
  if (area != save.room_area_doors.end()) {
    encounter.restore_area_doors(area->second);
  } else if (!save.room_area_doors.empty()) {
    encounter.restore_area_doors(save.room_area_doors.begin()->second);
  }
  if (!save.cleared_encounters.empty()) {
    for (const Actor& actor : encounter.actors()) {
      if (actor.side == Side::Enemy) {
        encounter.set_actor_hp(actor.id, 0);
      }
    }
  }
}

IntentResult CampaignSession::force_door(const std::string& door_id, const std::string& method,
                                         const std::string& actor_id) {
  Actor* actor = encounter_.find_actor(actor_id);
  if (actor == nullptr) {
    IntentResult missing;
    missing.ok = false;
    missing.error = "unknown actor";
    return missing;
  }
  auto found = doors_.find(door_id);
  if (found == doors_.end()) {
    return encounter_.force_area_door(*actor, door_id, method);
  }
  DoorState& state = found->second;
  if (method == "knock") {
    encounter_.note(actor->name + " knocks.");
    if (state.locked) {
      IntentResult result;
      result.ok = true;
      return result;
    }
  } else if (method == "pick" || method == "break") {
    CheckRequest request;
    request.scores = actor->abilities;
    request.ability = method == "pick" ? Ability::Dexterity : Ability::Strength;
    request.dc = method == "pick" ? 12 : 14;
    request.level = actor->level;
    request.source_id = actor->id;
    request.proficient = false;
    if (method == "break") {
      for (const std::string& skill : actor->skills) {
        if (skill == "athletics") {
          request.proficient = true;
        }
      }
    }
    const CheckResult check = ability_check(dice_, request);
    encounter_.note(actor->name + (method == "pick" ? " tries the lock with thieves' tools: " : " tries an Athletics check to force the door: ") +
                    std::to_string(check.total) + " vs DC " + std::to_string(check.dc));
    if (!check.success) {
      IntentResult failed;
      failed.ok = false;
      failed.error = method == "pick" ? "the lock holds" : "the door holds";
      return failed;
    }
  } else {
    IntentResult unknown;
    unknown.ok = false;
    unknown.error = "unknown door action";
    return unknown;
  }
  state.locked = false;
  state.closed = false;
  state.revealed = true;
  encounter_.note(actor->name + " opens the door.");
  IntentResult result;
  result.ok = true;
  return result;
}

}  // namespace hexcore

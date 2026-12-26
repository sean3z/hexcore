// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"
#include "hexcore/signals.hpp"

#include "hexcore/content.hpp"
#include "hexcore/error.hpp"
#include "hexcore/models.hpp"
#include "hexcore/narrative.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/sounds.hpp"
#include "hexcore/vision.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string join_path(const std::string& root, const std::string& relative) {
  return (std::filesystem::path(root) / relative).string();
}

bool cell_in_list(const std::vector<std::pair<int, int>>& cells, GridPos pos) {
  for (const auto& cell : cells) {
    if (cell.first == pos.x && cell.second == pos.y) {
      return true;
    }
  }
  return false;
}

}  // namespace

void Encounter::load_area_doors(const EncounterDef& def) {
  area_doors_.clear();
  for (const EncounterDoor& door : def.doors) {
    AreaDoorRuntime runtime;
    runtime.def = door;
    runtime.closed = door.closed;
    runtime.locked = door.locked;
    runtime.revealed = !door.closed;
    area_doors_.push_back(std::move(runtime));
  }
  apply_area_door_blocks();
}

void Encounter::apply_area_door_blocks() {
  for (const AreaDoorRuntime& door : area_doors_) {
    for (const auto& cell : door.def.cells) {
      map_.set_blocked(GridPos{cell.first, cell.second}, door.closed);
    }
  }
}

bool Encounter::cell_hidden_by_closed_door(GridPos cell) const {
  for (const AreaDoorRuntime& door : area_doors_) {
    if (door.revealed || !door.closed) {
      continue;
    }
    if (cell_in_list(door.def.area, cell)) {
      return true;
    }
  }
  return false;
}

bool Encounter::actor_hidden_by_closed_door(const Actor& actor) const {
  return cell_hidden_by_closed_door(actor.position);
}

const AreaDoorRuntime* Encounter::area_door_at(GridPos cell) const {
  for (const AreaDoorRuntime& door : area_doors_) {
    if (cell_in_list(door.def.cells, cell)) {
      return &door;
    }
  }
  return nullptr;
}

std::vector<AreaDoorSaveState> Encounter::capture_area_doors() const {
  std::vector<AreaDoorSaveState> saved;
  for (const AreaDoorRuntime& door : area_doors_) {
    AreaDoorSaveState state;
    state.id = door.def.id;
    state.closed = door.closed;
    state.locked = door.locked;
    state.revealed = door.revealed;
    saved.push_back(std::move(state));
  }
  return saved;
}

void Encounter::restore_area_doors(const std::vector<AreaDoorSaveState>& doors) {
  for (const AreaDoorSaveState& saved : doors) {
    for (AreaDoorRuntime& door : area_doors_) {
      if (door.def.id != saved.id) {
        continue;
      }
      door.closed = saved.closed;
      door.locked = saved.locked;
      door.revealed = saved.revealed || !saved.closed;
      break;
    }
  }
  apply_area_door_blocks();
}

void Encounter::begin_dialogue_with(Actor& actor, const std::string& npc_id, bool ignore_range) {
  if (mode_ == PlayMode::Combat || actor.in_combat) {
    return;
  }
  if (narrative_.dialogue.active) {
    return;
  }
  Actor* npc = find_actor(npc_id);
  if (npc == nullptr || !npc->is_npc) {
    throw Error("on_door_open dialogue target is not an NPC: " + npc_id);
  }
  if (npc->side == Side::Enemy || lower_copy(npc->disposition) == "hostile") {
    return;
  }
  if (!npc->alive() || npc->hp <= 0 || npc->dialogue_id.empty()) {
    return;
  }
  if (!ignore_range && grid_distance_feet(actor.position, npc->position) > 15) {
    return;
  }
  const DialogueDef* graph = find_dialogue(npc->dialogue_id);
  if (graph == nullptr) {
    throw Error("unknown dialogue");
  }
  narrative_.dialogue = DialogueView{};
  narrative_.dialogue.active = true;
  narrative_.dialogue.npc_id = npc->id;
  narrative_.dialogue.initiator_actor_id = actor.id;
  narrative_.dialogue.initiator_player_id = actor.control.player_id;
  narrative_.npcs[npc->id].talked = true;
  narrative_.npcs[npc->id].id = npc->id;
  log_line(actor.name + " talks with " + npc->name);
  emit_runtime_signal("areas.dialogue_started", npc->id, actor.id);
  enter_dialogue_node(actor, graph->start);
  bump_objective("talk", npc->id);
  bump_objective("talk", npc->content_id);
}

void Encounter::spawn_encounter_enemies(const std::string& encounter_ref) {
  if (data_root_.empty() || encounter_ref.empty()) {
    throw Error("start_encounter needs an encounter path");
  }
  std::string relative = encounter_ref;
  if (!std::filesystem::exists(join_path(data_root_, relative))) {
    if (std::filesystem::exists(join_path(data_root_, "srd51/" + relative))) {
      relative = "srd51/" + relative;
    }
  }
  const std::string schema_root =
      (std::filesystem::path(data_root_).parent_path() / "schemas" / "v1").string();
  const EncounterDef extra =
      load_encounter_file(join_path(data_root_, relative), join_path(schema_root, "encounter.schema.yaml"));
  const std::string creature_schema = join_path(schema_root, "creature.schema.yaml");
  for (const EncounterSpawn& spawn : extra.enemies) {
    if (find_actor(spawn.instance_id) != nullptr) {
      continue;
    }
    Creature creature =
        load_creature_file(join_path(data_root_, "srd51/" + spawn.file), creature_schema);
    resolve_creature_model(creature, models_);
    actors_.push_back(actor_from_creature(creature, spawn.instance_id, GridPos{spawn.x, spawn.y}));
    if (!creature.loot_table.empty()) {
      creature_loot_[spawn.instance_id] = creature.loot_table;
    } else {
      creature_loot_[spawn.instance_id] = creature.id;
    }
  }
}

void Encounter::fire_door_open_hooks(Actor& actor, const AreaDoorRuntime& door) {
  for (const DoorOpenEffect& effect : door.def.on_open) {
    const std::string type = lower_copy(effect.type);
    if (type == "set_flag") {
      narrative_.flags[effect.key] = effect.value.empty() ? "true" : effect.value;
      log_line("Flag " + effect.key + " = " + narrative_.flags[effect.key]);
      refresh_flag_objectives();
      refresh_npc_hostility();
    } else if (type == "start_dialogue") {
      begin_dialogue_with(actor, effect.key, true);
    } else if (type == "set_hostile") {
      Actor* npc = find_actor(effect.key);
      if (npc != nullptr) {
        make_npc_hostile(*npc, "door");
      }
    } else if (type == "start_combat") {
      close_dialogue();
      if (mode_ != PlayMode::Combat) {
        enter_combat("door");
      }
    } else if (type == "start_encounter") {
      spawn_encounter_enemies(effect.key);
      close_dialogue();
      if (mode_ != PlayMode::Combat) {
        enter_combat("door");
      }
    }
  }
}

bool Encounter::open_area_door(const std::string& door_id, Actor* opener) {
  for (AreaDoorRuntime& door : area_doors_) {
    if (door.def.id != door_id) {
      continue;
    }
    if (door.locked) {
      return false;
    }
    if (!door.closed && door.revealed) {
      return true;
    }
    door.closed = false;
    door.locked = false;
    door.revealed = true;
    apply_area_door_blocks();
    const std::string door_name = door.def.name.empty() ? door.def.id : door.def.name;
    log_line((opener == nullptr ? std::string("The party") : opener->name) + " opens " + door_name);
    GameplayEvent sound;
    sound.key = "door_open";
    sound.source_id = door.def.id;
    if (opener != nullptr) {
      sound.target_id = opener->id;
    }
    if (!door.def.cells.empty()) {
      const WorldPos at = cell_center_feet(GridPos{door.def.cells.front().first, door.def.cells.front().second});
      sound.x_feet = at.x;
      sound.y_feet = at.y;
    }
    emit_gameplay(std::move(sound));
    emit_runtime_signal("areas.door_opened", door.def.id);
    if (opener != nullptr) {
      fire_door_open_hooks(*opener, door);
    }
    update_party_fog();
    return true;
  }
  return false;
}

bool Encounter::close_area_door(const std::string& door_id, Actor* closer) {
  for (AreaDoorRuntime& door : area_doors_) {
    if (door.def.id != door_id) {
      continue;
    }
    if (door.closed) {
      return true;
    }
    door.closed = true;
    apply_area_door_blocks();
    const std::string door_name = door.def.name.empty() ? door.def.id : door.def.name;
    log_line((closer == nullptr ? std::string("The party") : closer->name) + " closes " + door_name);
    GameplayEvent sound;
    sound.key = "door_close";
    sound.source_id = door.def.id;
    if (closer != nullptr) {
      sound.target_id = closer->id;
    }
    if (!door.def.cells.empty()) {
      const WorldPos at = cell_center_feet(GridPos{door.def.cells.front().first, door.def.cells.front().second});
      sound.x_feet = at.x;
      sound.y_feet = at.y;
    }
    emit_gameplay(std::move(sound));
    emit_runtime_signal("areas.door_closed", door.def.id);
    return true;
  }
  return false;
}

IntentResult Encounter::resolve_open_door(Actor& actor, const Intent& intent) {
  const std::string door_id = intent.action_id.empty() ? intent.target_id : intent.action_id;
  AreaDoorRuntime* found = nullptr;
  for (AreaDoorRuntime& door : area_doors_) {
    if (door.def.id == door_id) {
      found = &door;
      break;
    }
  }
  if (found == nullptr) {
    return reject("unknown door");
  }
  if (found->locked) {
    return reject("the door is locked");
  }
  bool adjacent = false;
  for (const auto& cell : found->def.cells) {
    if (grid_distance_feet(actor.position, GridPos{cell.first, cell.second}) <= 10) {
      adjacent = true;
      break;
    }
  }
  if (!adjacent) {
    return reject("the door is too far away");
  }
  if (!open_area_door(door_id, &actor)) {
    return reject("the door will not open");
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_close_door(Actor& actor, const Intent& intent) {
  const std::string door_id = intent.action_id.empty() ? intent.target_id : intent.action_id;
  AreaDoorRuntime* found = nullptr;
  for (AreaDoorRuntime& door : area_doors_) {
    if (door.def.id == door_id) {
      found = &door;
      break;
    }
  }
  if (found == nullptr) {
    return reject("unknown door");
  }
  bool adjacent = false;
  for (const auto& cell : found->def.cells) {
    if (grid_distance_feet(actor.position, GridPos{cell.first, cell.second}) <= 10) {
      adjacent = true;
      break;
    }
  }
  if (!adjacent) {
    return reject("the door is too far away");
  }
  if (!close_area_door(door_id, &actor)) {
    return reject("the door will not close");
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::force_area_door(Actor& actor, const std::string& door_id,
                                        const std::string& method) {
  AreaDoorRuntime* found = nullptr;
  for (AreaDoorRuntime& door : area_doors_) {
    if (door.def.id == door_id) {
      found = &door;
      break;
    }
  }
  if (found == nullptr) {
    return reject("unknown door");
  }
  if (method == "knock") {
    log_line(actor.name + " knocks.");
    if (found->locked) {
      IntentResult result;
      result.ok = true;
      return result;
    }
    found->locked = false;
  } else if (method == "pick" || method == "break") {
    CheckRequest request;
    request.scores = actor.abilities;
    if (method == "pick") {
      bool tools = false;
      for (const ItemStack& stack : actor.inventory.items) {
        if (stack.item_id == "thieves_tools" && stack.quantity > 0) {
          tools = true;
        }
      }
      if (!tools) {
        return reject("lockpicking needs thieves' tools");
      }
    }
    request.ability = method == "pick" ? Ability::Dexterity : Ability::Strength;
    request.dc = method == "pick" ? 12 : 14;
    request.level = actor.level;
    request.source_id = actor.id;
    request.proficient = method == "break" && actor_proficient_in_skill(actor, "athletics");
    const CheckResult check = ability_check(dice_, request, bus_);
    log_line(actor.name + (method == "pick" ? " tries the lock with thieves' tools: " : " makes an Athletics check to force the door: ") +
             std::to_string(check.total) + " vs DC " + std::to_string(check.dc));
    if (!check.success) {
      return reject(method == "pick" ? "the lock holds" : "the door holds");
    }
    found->locked = false;
  } else {
    return reject("unknown door action");
  }
  if (!open_area_door(door_id, &actor)) {
    found->locked = false;
    if (!open_area_door(door_id, &actor)) {
      return reject("the door will not open");
    }
  }
  IntentResult result;
  result.ok = true;
  return result;
}

}  // namespace hexcore

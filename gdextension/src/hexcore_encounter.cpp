// SPDX-License-Identifier: Apache-2.0
#include "hexcore_encounter.h"

#include "hexcore/actor.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/error.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void HexcoreEncounter::_bind_methods() {
  ClassDB::bind_method(D_METHOD("start_sample", "data_root", "seed"),
                       &HexcoreEncounter::start_sample);
  ClassDB::bind_method(D_METHOD("get_state"), &HexcoreEncounter::get_state);
  ClassDB::bind_method(D_METHOD("get_reachable", "actor_id"),
                       &HexcoreEncounter::get_reachable);
  ClassDB::bind_method(D_METHOD("submit_move", "actor_id", "x", "y"),
                       &HexcoreEncounter::submit_move);
  ClassDB::bind_method(D_METHOD("submit_attack", "actor_id", "target_id", "attack_name"),
                       &HexcoreEncounter::submit_attack);
  ClassDB::bind_method(
      D_METHOD("submit_cast", "actor_id", "spell_id", "target_id", "aim_x", "aim_y"),
      &HexcoreEncounter::submit_cast);
  ClassDB::bind_method(D_METHOD("submit_simple", "actor_id", "action"),
                       &HexcoreEncounter::submit_simple);
  ClassDB::bind_method(D_METHOD("run_ai"), &HexcoreEncounter::run_ai);
  ClassDB::bind_method(D_METHOD("get_combat_log"), &HexcoreEncounter::get_combat_log);
  ClassDB::bind_method(D_METHOD("get_dice_log"), &HexcoreEncounter::get_dice_log);
}

HexcoreEncounter::HexcoreEncounter() = default;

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

Dictionary HexcoreEncounter::start_sample(const String& data_root, int64_t seed) {
  try {
    dice_ = std::make_unique<hexcore::DiceEngine>(static_cast<std::uint64_t>(seed));
    encounter_ = std::make_unique<hexcore::Encounter>(*dice_);
    encounter_->load_from_data_root(std::string(data_root.utf8().get_data()));
    encounter_->start();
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
  state["ok"] = true;
  state["round"] = encounter_->round();
  state["finished"] = encounter_->finished();
  state["winner"] = String(encounter_->winner().c_str());
  state["width"] = encounter_->map().width;
  state["height"] = encounter_->map().height;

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

  Array actors;
  for (const hexcore::Actor& actor : encounter_->actors()) {
    Dictionary entry;
    entry["id"] = String(actor.id.c_str());
    entry["name"] = String(actor.name.c_str());
    entry["side"] = actor.side == hexcore::Side::Party ? "party" : "enemy";
    entry["hp"] = actor.hp;
    entry["max_hp"] = actor.max_hp;
    entry["ac"] = actor.armor_class;
    entry["x"] = actor.position.x;
    entry["y"] = actor.position.y;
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
    actors.push_back(entry);
  }
  state["actors"] = actors;

  Array order;
  for (const std::string& id : encounter_->turn_order()) {
    order.push_back(String(id.c_str()));
  }
  state["turn_order"] = order;
  const hexcore::Actor* current = encounter_->current_actor();
  state["current"] = current ? String(current->id.c_str()) : String();
  state["current_side"] =
      current ? (current->side == hexcore::Side::Party ? "party" : "enemy") : "";
  return state;
}

Array HexcoreEncounter::get_reachable(const String& actor_id) const {
  Array cells;
  if (!encounter_) {
    return cells;
  }
  for (const auto& cell : encounter_->reachable(std::string(actor_id.utf8().get_data()))) {
    Dictionary entry;
    entry["x"] = cell.first.x;
    entry["y"] = cell.first.y;
    entry["cost"] = cell.second;
    cells.push_back(entry);
  }
  return cells;
}

Dictionary HexcoreEncounter::submit_move(const String& actor_id, int x, int y) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  hexcore::Intent intent;
  intent.type = hexcore::IntentType::Move;
  intent.actor_id = std::string(actor_id.utf8().get_data());
  intent.destination = hexcore::GridPos{x, y};
  return result_dict(encounter_->submit(intent));
}

Dictionary HexcoreEncounter::submit_attack(const String& actor_id, const String& target_id,
                                           const String& attack_name) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  hexcore::Intent intent;
  intent.type = hexcore::IntentType::Attack;
  intent.actor_id = std::string(actor_id.utf8().get_data());
  intent.target_id = std::string(target_id.utf8().get_data());
  intent.action_id = std::string(attack_name.utf8().get_data());
  return result_dict(encounter_->submit(intent));
}

Dictionary HexcoreEncounter::submit_cast(const String& actor_id, const String& spell_id,
                                         const String& target_id, int aim_x, int aim_y) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  hexcore::Intent intent;
  intent.type = hexcore::IntentType::CastSpell;
  intent.actor_id = std::string(actor_id.utf8().get_data());
  intent.action_id = std::string(spell_id.utf8().get_data());
  intent.target_id = std::string(target_id.utf8().get_data());
  intent.aim = hexcore::GridPos{aim_x, aim_y};
  return result_dict(encounter_->submit(intent));
}

Dictionary HexcoreEncounter::submit_simple(const String& actor_id, const String& action) {
  if (!encounter_) {
    return fail("encounter not started");
  }
  try {
    hexcore::Intent intent;
    intent.type = hexcore::parse_intent_type(std::string(action.utf8().get_data()));
    intent.actor_id = std::string(actor_id.utf8().get_data());
    return result_dict(encounter_->submit(intent));
  } catch (const std::exception& ex) {
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreEncounter::run_ai() {
  if (!encounter_) {
    return fail("encounter not started");
  }
  Dictionary result;
  result["ok"] = encounter_->run_ai_if_needed();
  result["state"] = get_state();
  return result;
}

Array HexcoreEncounter::get_combat_log() const {
  Array lines;
  if (!encounter_) {
    return lines;
  }
  for (const hexcore::CombatLogLine& line : encounter_->combat_log()) {
    lines.push_back(String(line.text.c_str()));
  }
  return lines;
}

Array HexcoreEncounter::get_dice_log() const {
  Array lines;
  if (!dice_) {
    return lines;
  }
  for (const hexcore::RollLogEntry& entry : dice_->log()) {
    Dictionary row;
    row["sequence"] = static_cast<int64_t>(entry.sequence);
    row["notation"] = String(entry.notation.c_str());
    row["total"] = entry.total;
    Array faces;
    for (int face : entry.dice) {
      faces.push_back(face);
    }
    row["dice"] = faces;
    lines.push_back(row);
  }
  return lines;
}

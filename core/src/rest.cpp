// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"
#include "hexcore/files.hpp"
#include "hexcore/signals.hpp"

#include "hexcore/content.hpp"
#include "hexcore/error.hpp"
#include "hexcore/models.hpp"
#include "hexcore/world.hpp"
#include "hexcore/vision.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace hexcore {

bool rest_allows(const std::string& permission, const std::string& kind) {
  if (permission == "none") {
    return false;
  }
  if (kind == "short") {
    return permission == "short" || permission == "long";
  }
  if (kind == "long") {
    return permission == "long";
  }
  return false;
}

std::string normalize_rest_permission(const std::string& value) {
  if (value == "none" || value == "short" || value == "long") {
    return value;
  }
  return "short";
}

void Encounter::apply_rest_overlay(const std::string& rest, const RestInterrupt& interrupt) {
  if (!rest.empty()) {
    rest_permission_ = normalize_rest_permission(rest);
  }
  if (!interrupt.encounter.empty()) {
    rest_interrupt_ = interrupt;
  }
}

void Encounter::set_connected_players(const std::vector<std::string>& players,
                                      const std::string& host_player_id) {
  connected_players_ = players;
  host_player_id_ = host_player_id;
}

bool Encounter::rest_ready_needed() const { return connected_players_.size() > 1; }

bool Encounter::all_rest_ready() const {
  if (!rest_ready_needed()) {
    return true;
  }
  for (const std::string& player : connected_players_) {
    auto found = rest_.ready.find(player);
    if (found == rest_.ready.end() || !found->second) {
      return false;
    }
  }
  return true;
}

bool Encounter::all_hit_dice_submitted() const {
  for (const Actor& member : actors_) {
    if (member.side != Side::Party || !member.alive() || member.hp < 1) {
      continue;
    }
    auto found = rest_.hit_dice.find(member.id);
    if (found == rest_.hit_dice.end()) {
      return false;
    }
  }
  return true;
}

IntentResult Encounter::cancel_rest(const std::string& reason) {
  rest_ = RestState{};
  rest_.last_event = "cancelled";
  rest_.event_seq += 1;
  log_line(reason);
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::propose_rest(Actor& actor, const Intent& intent, const std::string& kind) {
  if (mode_ != PlayMode::Exploration) {
    return reject(kind + " rests happen in exploration");
  }
  if (rest_.active) {
    return reject("a rest is already pending");
  }
  if (!rest_allows(rest_permission_, kind)) {
    return reject("this area does not allow a " + kind + " rest");
  }
  if (kind == "long") {
    if (actor.hp < 1) {
      return reject("a long rest requires at least 1 hit point");
    }
    if (hours_since_long_rest_ < 24) {
      return reject("a long rest can be taken only once every 24 hours");
    }
  }
  rest_ = RestState{};
  rest_.active = true;
  rest_.kind = kind;
  rest_.proposer_id = actor.id;
  rest_.proposer_player = intent.player_id;
  rest_.last_event = "proposed";
  rest_.event_seq += 1;
  log_line(actor.name + " proposes a " + kind + " rest");
  if (!rest_ready_needed()) {
    return begin_rest();
  }
  rest_.phase = "ready";
  if (!intent.player_id.empty()) {
    rest_.ready[intent.player_id] = true;
  }
  if (all_rest_ready()) {
    return begin_rest();
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::begin_rest() {
  rest_.active = true;
  rest_.last_event = "started";
  rest_.event_seq += 1;
  log_line("The party begins a " + rest_.kind + " rest");
  emit_runtime_signal("party.rest_started", rest_.kind);
  GameplayEvent event;
  event.key = "rest";
  emit_gameplay(std::move(event));
  if (rest_.kind == "short") {
    rest_.phase = "hit_dice";
    rest_.hit_dice.clear();
    IntentResult result;
    result.ok = true;
    return result;
  }
  return finish_long_rest();
}

void Encounter::advance_time(int hours) {
  if (hours <= 0) {
    return;
  }
  hours_since_long_rest_ += hours;
  emit_runtime_signal("party.time_advanced", std::to_string(hours),
                      std::to_string(hours_since_long_rest_));
}

IntentResult Encounter::finish_short_rest() {
  for (Actor& member : actors_) {
    if (member.side != Side::Party || !member.alive() || member.hp < 1) {
      continue;
    }
    const int dice = rest_.hit_dice.count(member.id) ? rest_.hit_dice[member.id] : 0;
    const int spend = std::min(std::max(0, dice), member.hit_dice_remaining);
    for (int i = 0; i < spend; ++i) {
      DiceExpr expr;
      expr.count = 1;
      expr.sides = member.hit_die_sides;
      expr.modifier = member.abilities.modifier(Ability::Constitution);
      const int healing = std::max(0, dice_.roll(expr).total);
      member.hit_dice_remaining -= 1;
      apply_healing(member, healing, member.id);
    }
    if (spend > 0) {
      log_line(member.name + " spends " + std::to_string(spend) + " hit dice during the short rest");
    }
    recharge_short_rest(member);
  }
  hours_since_long_rest_ += 1;
  log_line("The party finishes a short rest");
  emit_runtime_signal("party.rest_completed", "short");
  maybe_interrupt_rest();
  rest_ = RestState{};
  rest_.last_event = "completed";
  rest_.event_seq += 1;
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::finish_long_rest() {
  for (Actor& member : actors_) {
    if (member.side != Side::Party || !member.alive() || member.hp < 1) {
      continue;
    }
    recharge_long_rest(member);
  }
  // The gate counts from the start of the last long rest, and a long rest takes
  // 8 hours, so the clock reads 8 when the rest ends.
  hours_since_long_rest_ = 8;
  log_line("The party finishes a long rest");
  emit_runtime_signal("party.rest_completed", "long");
  maybe_interrupt_rest();
  rest_ = RestState{};
  rest_.last_event = "completed";
  rest_.event_seq += 1;
  IntentResult result;
  result.ok = true;
  return result;
}

void Encounter::spawn_interrupt_encounter(const std::string& encounter_ref) {
  if (data_root_.empty() || encounter_ref.empty()) {
    return;
  }
  std::string relative = encounter_ref;
  if (relative.find('/') == std::string::npos) {
    relative = "srd51/encounters/" + relative + ".yaml";
  }
  const std::filesystem::path path = std::filesystem::path(data_root_) / relative;
  if (!std::filesystem::exists(path)) {
    log_line("Rest interrupt encounter is missing: " + encounter_ref);
    return;
  }
  const std::string schema_root =
      resolve_runtime_schema_root(data_root_);
  const EncounterDef def =
      load_encounter_file(path.string(),
                          (std::filesystem::path(schema_root) / "encounter.schema.yaml").string());
  const std::string creature_schema =
      (std::filesystem::path(schema_root) / "creature.schema.yaml").string();
  // An interrupt encounter can be authored for a smaller map than the one the
  // party is resting on (the Mothwick campsite was merged into the 52x36 Vale
  // Outskirts). In that case its coordinates are laid out around the resting
  // party instead of being used as absolute cells, and kept inside the join
  // radius so the ambushers start inside the combat zone.
  const bool remap = def.width > 0 && def.height > 0 &&
                     (def.width != map_.width || def.height != map_.height);
  float anchor_x = static_cast<float>(def.width) * 0.5f;
  float anchor_y = static_cast<float>(def.height) * 0.5f;
  if (!def.party.empty()) {
    anchor_x = 0.0f;
    anchor_y = 0.0f;
    for (const EncounterSpawn& member : def.party) {
      anchor_x += static_cast<float>(member.x);
      anchor_y += static_cast<float>(member.y);
    }
    anchor_x /= static_cast<float>(def.party.size());
    anchor_y /= static_cast<float>(def.party.size());
  }
  float party_x = 0.0f;
  float party_y = 0.0f;
  int party_n = 0;
  std::vector<GridPos> occupied;
  for (const Actor& actor : actors_) {
    occupied.push_back(actor.position);
    if (actor.side == Side::Party && actor.conscious()) {
      party_x += static_cast<float>(actor.position.x);
      party_y += static_cast<float>(actor.position.y);
      ++party_n;
    }
  }
  if (party_n > 0) {
    party_x /= static_cast<float>(party_n);
    party_y /= static_cast<float>(party_n);
  }
  const bool place_near_party = remap && party_n > 0;
  const float max_feet = std::max(10.0f, static_cast<float>(join_radius_feet_) - 5.0f);

  int spawned = 0;
  std::vector<std::string> interrupt_ids;
  for (const EncounterSpawn& spawn : def.enemies) {
    if (find_actor(spawn.instance_id) != nullptr) {
      continue;
    }
    Creature creature = load_creature_file(
        (std::filesystem::path(data_root_) / "srd51" / spawn.file).string(), creature_schema);
    resolve_creature_model(creature, models_);
    float fx = static_cast<float>(spawn.x);
    float fy = static_cast<float>(spawn.y);
    if (place_near_party) {
      float dx = fx - anchor_x;
      float dy = fy - anchor_y;
      const float dist_feet = std::sqrt(dx * dx + dy * dy) * 5.0f;
      if (dist_feet > max_feet) {
        dx *= max_feet / dist_feet;
        dy *= max_feet / dist_feet;
      }
      fx = party_x + dx;
      fy = party_y + dy;
    }
    const int x = std::clamp(static_cast<int>(std::lround(fx)), 0, std::max(0, map_.width - 1));
    const int y = std::clamp(static_cast<int>(std::lround(fy)), 0, std::max(0, map_.height - 1));
    GridPos cell = nearest_open_cell(map_, GridPos{x, y}, occupied);
    if (place_near_party) {
      // Trees and fences around a campsite can block sight to the authored
      // side, which left an ambusher in initiative but unseen until it moved.
      // Pick the open cell inside the join radius, seen by a party member,
      // closest to the authored spot.
      const WorldPos want = cell_center_feet(GridPos{x, y});
      auto seen_by_party = [&](GridPos candidate) {
        const WorldPos point = cell_center_feet(candidate);
        for (const Actor& member : actors_) {
          if (member.side == Side::Party && member.conscious() &&
              line_of_sight(map_, member.world, point)) {
            return true;
          }
        }
        return false;
      };
      auto taken = [&](GridPos candidate) {
        for (GridPos other : occupied) {
          if (other == candidate) {
            return true;
          }
        }
        return false;
      };
      const GridPos center{static_cast<int>(std::lround(party_x)),
                           static_cast<int>(std::lround(party_y))};
      const int reach = std::max(1, join_radius_feet_ / 5);
      bool found = false;
      float best = 0.0f;
      GridPos best_cell = cell;
      for (int dy = -reach; dy <= reach; ++dy) {
        for (int dx = -reach; dx <= reach; ++dx) {
          const GridPos candidate{center.x + dx, center.y + dy};
          if (!map_.in_bounds(candidate) || map_.is_blocked(candidate) || taken(candidate)) {
            continue;
          }
          const WorldPos point = cell_center_feet(candidate);
          const float from_party =
              std::sqrt((static_cast<float>(candidate.x) - party_x) *
                            (static_cast<float>(candidate.x) - party_x) +
                        (static_cast<float>(candidate.y) - party_y) *
                            (static_cast<float>(candidate.y) - party_y)) *
              5.0f;
          if (from_party > static_cast<float>(join_radius_feet_) - 5.0f || from_party < 9.9f) {
            continue;
          }
          if (!seen_by_party(candidate)) {
            continue;
          }
          const float score = distance_feet(point, want);
          if (!found || score < best) {
            found = true;
            best = score;
            best_cell = candidate;
          }
        }
      }
      if (found) {
        cell = best_cell;
      }
    }
    occupied.push_back(cell);
    actors_.push_back(actor_from_creature(creature, spawn.instance_id, cell));
    interrupt_ids.push_back(actors_.back().id);
    ++spawned;
  }
  if (spawned > 0) {
    log_line("The rest is interrupted");
    enter_combat("rest interrupt");
    if (place_near_party) {
      // Combat start snaps combatants onto the grid and can shift the party,
      // which can leave an ambusher behind trees or fences, in initiative but
      // unseen. Move any ambusher the party cannot see to the nearest open
      // cell inside the join radius that a party member can see.
      for (const std::string& id : interrupt_ids) {
        Actor* wolf = find_actor(id);
        if (wolf == nullptr) {
          continue;
        }
        std::vector<GridPos> taken;
        for (const Actor& other : actors_) {
          if (other.id != id && other.alive()) {
            taken.push_back(other.position);
          }
        }
        float cx = 0.0f;
        float cy = 0.0f;
        int cn = 0;
        for (const Actor& member : actors_) {
          if (member.side == Side::Party && member.conscious()) {
            cx += static_cast<float>(member.position.x);
            cy += static_cast<float>(member.position.y);
            ++cn;
          }
        }
        if (cn == 0) {
          continue;
        }
        cx /= static_cast<float>(cn);
        cy /= static_cast<float>(cn);
        // North of the party is the tree line and sits under the initiative
        // bar, so an ambusher there is easy to miss. Keep ambushers level with
        // the party or south of it, on open ground the party can see.
        if (party_can_see_actor(*wolf) &&
            static_cast<float>(wolf->position.y) >= cy - 1.0f) {
          continue;
        }
        const GridPos center{static_cast<int>(std::lround(cx)), static_cast<int>(std::lround(cy))};
        const int reach = std::max(1, join_radius_feet_ / 5);
        bool found = false;
        float best = 0.0f;
        GridPos best_cell = wolf->position;
        for (int dy = -reach; dy <= reach; ++dy) {
          for (int dx = -reach; dx <= reach; ++dx) {
            const GridPos candidate{center.x + dx, center.y + dy};
            if (!map_.in_bounds(candidate) || map_.is_blocked(candidate)) {
              continue;
            }
            bool occupied_cell = false;
            for (GridPos other : taken) {
              occupied_cell = occupied_cell || other == candidate;
            }
            if (occupied_cell) {
              continue;
            }
            const float from_party =
                std::sqrt((static_cast<float>(candidate.x) - cx) * (static_cast<float>(candidate.x) - cx) +
                          (static_cast<float>(candidate.y) - cy) * (static_cast<float>(candidate.y) - cy)) *
                5.0f;
            if (from_party > static_cast<float>(join_radius_feet_) + 0.01f || from_party < 9.9f) {
              continue;
            }
            if (static_cast<float>(candidate.y) < cy - 1.0f) {
              continue;
            }
            const WorldPos point = cell_center_feet(candidate);
            bool seen = false;
            for (const Actor& member : actors_) {
              if (member.side == Side::Party && member.conscious() &&
                  line_of_sight(map_, member.world, point)) {
                seen = true;
                break;
              }
            }
            if (!seen) {
              continue;
            }
            const float score = distance_feet(point, wolf->world);
            if (!found || score < best) {
              found = true;
              best = score;
              best_cell = candidate;
            }
          }
        }
        if (found) {
          wolf->position = best_cell;
          sync_world_from_grid(*wolf);
        }
      }
    }
  }
}

void Encounter::maybe_interrupt_rest() {
  if (rest_interrupt_.encounter.empty() || rest_interrupt_.chance <= 0) {
    return;
  }
  const int roll = dice_.roll_die(100);
  log_line("Rest interrupt roll " + std::to_string(roll) + " vs " +
           std::to_string(rest_interrupt_.chance));
  if (roll <= rest_interrupt_.chance) {
    spawn_interrupt_encounter(rest_interrupt_.encounter);
  }
}

IntentResult Encounter::resolve_short_rest(Actor& actor, const Intent& intent) {
  return propose_rest(actor, intent, "short");
}

IntentResult Encounter::resolve_long_rest(Actor& actor, const Intent& intent) {
  return propose_rest(actor, intent, "long");
}

IntentResult Encounter::resolve_rest_ready(Actor& actor, const Intent& intent) {
  (void)actor;
  if (!rest_.active || rest_.phase != "ready") {
    return reject("no rest ready-check is pending");
  }
  const std::string player = intent.player_id.empty() ? actor.control.player_id : intent.player_id;
  if (player.empty()) {
    return reject("rest ready requires a player id");
  }
  rest_.ready[player] = true;
  log_line(player + " is ready to rest");
  if (all_rest_ready()) {
    return begin_rest();
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_rest_decline(Actor& actor, const Intent& intent) {
  (void)actor;
  (void)intent;
  if (!rest_.active) {
    return reject("no rest is pending");
  }
  return cancel_rest("A player declined the rest");
}

IntentResult Encounter::resolve_rest_cancel(Actor& actor, const Intent& intent) {
  (void)actor;
  if (!rest_.active) {
    return reject("no rest is pending");
  }
  if (!host_player_id_.empty() && !intent.player_id.empty() &&
      intent.player_id != host_player_id_) {
    return reject("only the host can cancel a rest");
  }
  return cancel_rest("The host cancelled the rest");
}

IntentResult Encounter::resolve_rest_hit_dice(Actor& actor, const Intent& intent) {
  if (!rest_.active || rest_.phase != "hit_dice") {
    return reject("hit dice are chosen during a short rest");
  }
  if (actor.side != Side::Party) {
    return reject("only party members spend hit dice during a rest");
  }
  const int dice = std::max(0, intent.hit_dice);
  if (dice > actor.hit_dice_remaining) {
    return reject("not enough hit dice remaining");
  }
  rest_.hit_dice[actor.id] = dice;
  log_line(actor.name + " will spend " + std::to_string(dice) + " hit dice");
  if (all_hit_dice_submitted()) {
    return finish_short_rest();
  }
  IntentResult result;
  result.ok = true;
  return result;
}

}  // namespace hexcore

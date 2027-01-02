// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"
#include "enemy_names.hpp"
#include "hexcore/signals.hpp"

#include "hexcore/error.hpp"
#include "hexcore/initiative.hpp"
#include "hexcore/world.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <unordered_set>

namespace hexcore {
namespace {

WorldPos actor_world(const Actor& actor) {
  if (actor.in_combat) {
    return cell_center_feet(actor.position);
  }
  return actor.world;
}

}  // namespace

const char* play_mode_name(PlayMode mode) {
  return mode == PlayMode::Combat ? "combat" : "exploration";
}

const char* control_kind_name(ControlKind kind) {
  switch (kind) {
    case ControlKind::Player:
      return "player";
    case ControlKind::Ai:
      return "ai";
    case ControlKind::Unclaimed:
      return "unclaimed";
  }
  return "unclaimed";
}

void Encounter::sync_all_world_from_grid() {
  for (Actor& actor : actors_) {
    sync_world_from_grid(actor);
  }
}

void Encounter::snap_all_to_grid() {
  std::vector<GridPos> occupied;
  for (Actor& actor : actors_) {
    if (!actor.alive()) {
      continue;
    }
    GridPos preferred = feet_to_cell(actor.world);
    if (!map_.in_bounds(preferred) || map_.is_blocked(preferred)) {
      preferred = actor.position;
    }
    actor.position = nearest_open_cell(map_, preferred, occupied);
    occupied.push_back(actor.position);
    sync_world_from_grid(actor);
    actor.explore_path.clear();
  }
}

void separate_party_for_exploration(std::vector<Actor>& actors, const GridMap& map,
                                    const std::string& leader_id) {
  std::vector<GridPos> occupied;
  for (const Actor& actor : actors) {
    if (actor.alive() && actor.side != Side::Party) occupied.push_back(feet_to_cell(actor.world));
  }
  for (const Actor& actor : actors) {
    if (actor.id == leader_id && actor.side == Side::Party && actor.alive()) {
      occupied.push_back(feet_to_cell(actor.world));
    }
  }
  for (Actor& actor : actors) {
    if (actor.side != Side::Party || !actor.alive() || actor.id == leader_id) continue;
    const GridPos current = feet_to_cell(actor.world);
    bool overlap = false;
    for (const Actor& other : actors) {
      if (other.id == actor.id || other.side != Side::Party || !other.alive()) continue;
      if ((other.id == leader_id || &other < &actor) && feet_to_cell(other.world) == current) {
        overlap = true;
        break;
      }
    }
    if (overlap) {
      actor.position = nearest_open_cell(map, current, occupied);
      sync_world_from_grid(actor);
      actor.explore_path.clear();
    }
    occupied.push_back(feet_to_cell(actor.world));
  }
}

void separate_combatants(std::vector<Actor>& actors, const GridMap& map,
                         const std::string& leader_id) {
  std::vector<Actor*> order;
  for (Actor& actor : actors) {
    if (actor.in_combat && actor.alive() && actor.id == leader_id) order.push_back(&actor);
  }
  for (Actor& actor : actors) {
    if (actor.in_combat && actor.alive() && actor.id != leader_id) order.push_back(&actor);
  }
  std::vector<GridPos> occupied;
  for (Actor* actor : order) {
    if (std::find(occupied.begin(), occupied.end(), actor->position) != occupied.end()) {
      std::vector<GridPos> blocked = occupied;
      for (const Actor& other : actors) {
        if (&other != actor && other.alive()) blocked.push_back(other.position);
      }
      actor->position = nearest_open_cell(map, actor->position, blocked);
      sync_world_from_grid(*actor);
      actor->explore_path.clear();
    }
    occupied.push_back(actor->position);
  }
}

void Encounter::start_exploration() {
  number_duplicate_enemies(actors_);
  if (actors_.empty()) {
    throw Error("encounter has no actors");
  }
  mode_ = PlayMode::Exploration;
  combat_from_exploration_ = true;
  started_ = true;
  finished_ = false;
  winner_.clear();
  round_ = 0;
  turn_index_ = 0;
  turn_order_.clear();
  deferred_join_ids_.clear();
  initiative_totals_.clear();
  initiative_dex_.clear();
  for (Actor& actor : actors_) {
    actor.in_combat = false;
    actor.explore_path.clear();
    actor.hidden = false;
    sync_world_from_grid(actor);
  }
  if (leader_id_.empty()) {
    for (const Actor& actor : actors_) {
      if (actor.side == Side::Party) {
        leader_id_ = actor.id;
        break;
      }
    }
  }
  separate_party_for_exploration(actors_, map_, leader_id_);
  refresh_follow_targets();
  update_party_fog();
  detect_traps_passive();
  if (combat_log_.empty() || combat_log_.back().text != "Exploration begins") {
    log_line("Exploration begins");
  }
}

void Encounter::setup_single_player(const std::string& player_id,
                                    const std::string& leader_id) {
  leader_id_ = leader_id;
  for (Actor& actor : actors_) {
    if (actor.side != Side::Party) {
      actor.control = ai_owner();
      actor.follow_target_id.clear();
      continue;
    }
    if (actor.id == leader_id) {
      actor.control = player_owner(player_id);
      actor.follow_target_id.clear();
    } else {
      actor.control = ai_owner();
      actor.follow_target_id = leader_id;
    }
  }
}

bool Encounter::player_controls(const Actor& actor, const std::string& player_id) const {
  if (actor.control.kind != ControlKind::Player) {
    return false;
  }
  return player_id.empty() || actor.control.player_id == player_id;
}

IntentResult Encounter::authorize_intent(const Actor& actor, const Intent& intent) const {
  if (intent.type == IntentType::ClaimControl || intent.type == IntentType::SelectLeader) {
    IntentResult ok;
    ok.ok = true;
    return ok;
  }
  if (actor.control.kind == ControlKind::Player && !intent.player_id.empty() &&
      actor.control.player_id != intent.player_id) {
    return reject("player does not control that character");
  }
  if (actor.follows() && (intent.type == IntentType::ExploreMove ||
                          intent.type == IntentType::Move) &&
      mode_ == PlayMode::Exploration) {
    return reject("followers move with their follow target");
  }
  if (actor.follows() && actor.in_combat == false && mode_ == PlayMode::Combat &&
      intent.type == IntentType::ExploreMove) {
    return reject("followers move with their follow target");
  }
  IntentResult ok;
  ok.ok = true;
  return ok;
}

IntentResult Encounter::resolve_claim_control(const Intent& intent) {
  Actor* actor = find_actor(intent.actor_id);
  if (actor == nullptr) {
    return reject("unknown actor");
  }
  if (intent.player_id.empty()) {
    return reject("claim requires a player id");
  }
  actor->control = player_owner(intent.player_id);
  actor->follow_target_id.clear();
  log_line(actor->name + " is controlled by " + intent.player_id);
  refresh_follow_targets();
  IntentResult result;
  result.ok = true;
  return result;
}

namespace {

// Single player means at most one connected player and no two party members
// claimed by different players.
bool single_player_party(const std::vector<Actor>& actors,
                         const std::vector<std::string>& connected) {
  if (connected.size() > 1) {
    return false;
  }
  std::string owner;
  for (const Actor& actor : actors) {
    if (actor.side != Side::Party || !actor.control.is_player() ||
        actor.control.player_id.empty()) {
      continue;
    }
    if (owner.empty()) {
      owner = actor.control.player_id;
    } else if (owner != actor.control.player_id) {
      return false;
    }
  }
  return true;
}

}  // namespace

IntentResult Encounter::resolve_select_leader(const Intent& intent) {
  Actor* actor = find_actor(intent.actor_id);
  if (actor == nullptr || actor->side != Side::Party || !actor->conscious()) {
    return reject("invalid leader");
  }
  leader_id_ = actor->id;
  if (actor->control.kind != ControlKind::Player && !intent.player_id.empty()) {
    actor->control = player_owner(intent.player_id);
  }
  actor->follow_target_id.clear();
  // Single player: a member picked as leader earlier stays player-controlled.
  // Hand it back to the AI so it follows the new leader again. In co-op a
  // player-controlled member belongs to another player and keeps its control.
  const bool single_player = single_player_party(actors_, connected_players_);
  for (Actor& other : actors_) {
    if (other.side != Side::Party || other.id == actor->id) {
      continue;
    }
    if (other.control.kind == ControlKind::Player) {
      if (!single_player) {
        continue;
      }
      other.control = ai_owner();
    }
    other.follow_target_id = leader_id_;
    other.control = ai_owner();
  }
  log_line(actor->name + " is the party leader");
  refresh_explore_paths();
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_set_follow(Actor& actor, const Intent& intent) {
  if (actor.control.kind == ControlKind::Player) {
    return reject("player-controlled characters move independently");
  }
  if (intent.target_id.empty()) {
    actor.follow_target_id.clear();
    log_line(actor.name + " stops following");
  } else {
    const Actor* target = find_actor(intent.target_id);
    if (target == nullptr || target->side != actor.side) {
      return reject("invalid follow target");
    }
    actor.follow_target_id = target->id;
    log_line(actor.name + " follows " + target->name);
  }
  refresh_explore_paths();
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_hide(Actor& actor, bool hide) {
  if (!hide) {
    actor.hidden = false;
    log_line(actor.name + " stops hiding");
    evaluate_notice();
    IntentResult result;
    result.ok = true;
    return result;
  }
  const bool nimble = actor.has_trait("Nimble Escape") || actor.has_feature("cunning_action");
  const LightLevel light = light_at_actor(actor);
  const bool shadow_stealth =
      (actor.has_trait("Shadow Stealth") || actor.has_trait("shadow_stealth")) &&
      (light == LightLevel::Dim || light == LightLevel::Darkness);
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    if ((nimble || shadow_stealth) && actor.bonus_available) {
      actor.bonus_available = false;
    } else if (actor.action_available) {
      actor.action_available = false;
    } else {
      return reject("no action remaining to Hide");
    }
  }
  DiceExpr expr;
  expr.count = 1;
  expr.sides = 20;
  expr.modifier = actor.stealth_bonus;
  if (actor.stealth_disadvantage || !actor.armor_proficient) {
    expr.mode = RollMode::Disadvantage;
  }
  dice_.begin_roll_group(actor.id);
  dice_.set_roll_label("Stealth");
  const RollResult rolled = dice_.roll(expr);
  bool hidden_from_all = true;
  bool any_observer = false;
  for (Actor& observer : actors_) {
    if (!hostile(actor, observer) || !observer.conscious()) {
      continue;
    }
    if (!can_see_point(observer, actor.world) &&
        !line_of_sight(map_, actor_world(observer), actor_world(actor))) {
      continue;
    }
    any_observer = true;
    const Obscurement obscurement = obscurement_of(observer, actor);
    const int perception =
        passive_perception_for_sight(observer.passive_perception, obscurement);
    if (perception < 0) {
      continue;
    }
    if (rolled.total < perception) {
      hidden_from_all = false;
    }
    log_line(observer.name + " passive Perception " + std::to_string(perception) + " vs " +
             actor.name + " Stealth " + std::to_string(rolled.total));
  }
  actor.hidden = hidden_from_all || !any_observer;
  log_line(actor.name + (actor.hidden ? " hides" : " fails to hide") + " (Stealth " +
           std::to_string(rolled.total) + ")");
  dice_.tag_last(actor.hidden ? "Hidden" : "Not hidden");
  dice_.end_roll_group();
  IntentResult result;
  result.ok = true;
  return result;
}

void Encounter::set_formation(const std::string& formation) {
  if (formation == "wedge" || formation == "column" || formation == "spread") {
    formation_ = formation;
  }
}

void Encounter::register_sub_area(const SubAreaDef& area) {
  for (SubAreaDef& existing : sub_areas_) {
    if (existing.id == area.id) {
      existing = area;
      evaluate_sub_areas();
      return;
    }
  }
  sub_areas_.push_back(area);
  evaluate_sub_areas();
}

void Encounter::evaluate_sub_areas() {
  const Actor* leader = find_actor(leader_id_);
  if (leader == nullptr) {
    for (const Actor& a : actors_) {
      if (a.side == Side::Party && a.conscious()) {
        leader = &a;
        break;
      }
    }
  }
  auto contains = [](const SubAreaDef& sa, WorldPos p) {
    return p.x >= sa.min_x && p.x <= sa.max_x && p.y >= sa.min_z && p.y <= sa.max_z;
  };
  const SubAreaDef* best = nullptr;
  float best_area = 0.0f;
  if (leader != nullptr) {
    const WorldPos lp = actor_world(*leader);
    for (const SubAreaDef& sa : sub_areas_) {
      if (contains(sa, lp)) {
        const float area = (sa.max_x - sa.min_x) * (sa.max_z - sa.min_z);
        if (best == nullptr || area < best_area) {
          best = &sa;
          best_area = area;
        }
      }
    }
  }
  const std::string next_id = best != nullptr ? best->id : "";
  const std::string next_name = best != nullptr ? best->name : "";
  const bool next_interior = best != nullptr && best->interior;
  if (next_id != current_sub_area_id_ || next_name != current_sub_area_name_ ||
      next_interior != in_interior_) {
    current_sub_area_id_ = next_id;
    current_sub_area_name_ = next_name;
    in_interior_ = next_interior;
    emit_runtime_signal("areas.location_changed", region_name_,
                        next_name.empty() ? encounter_name_ : next_name);
  }
  // Track all roof groups for interiors containing any conscious party member.
  std::vector<std::string> next_roofs;
  for (const SubAreaDef& sa : sub_areas_) {
    if (!sa.interior || sa.roof_group.empty()) {
      continue;
    }
    bool occupied = false;
    for (const Actor& a : actors_) {
      if (a.side == Side::Party && a.conscious() && contains(sa, actor_world(a))) {
        occupied = true;
        break;
      }
    }
    if (occupied &&
        std::find(next_roofs.begin(), next_roofs.end(), sa.roof_group) == next_roofs.end()) {
      next_roofs.push_back(sa.roof_group);
    }
  }
  for (const std::string& g : next_roofs) {
    if (std::find(active_roof_groups_.begin(), active_roof_groups_.end(), g) ==
        active_roof_groups_.end()) {
      emit_runtime_signal("areas.interior_entered", current_sub_area_id_, g);
    }
  }
  for (const std::string& g : active_roof_groups_) {
    if (std::find(next_roofs.begin(), next_roofs.end(), g) == next_roofs.end()) {
      emit_runtime_signal("areas.interior_exited", current_sub_area_id_, g);
    }
  }
  active_roof_groups_ = std::move(next_roofs);
}

WorldPos Encounter::follow_slot(const Actor& follower, const Actor& target) const {
  auto formation_slot = [&](const Actor& follower) -> WorldPos {
    int index = 0;
    for (const Actor& other : actors_) {
      if (other.id == follower.id) {
        break;
      }
      if (other.follow_target_id == target.id) {
        ++index;
      }
    }
    float side = (index % 2 == 0) ? -1.0f : 1.0f;
    float back = 4.0f + static_cast<float>(index / 2) * 3.0f;
    float lateral = 3.5f;
    if (formation_ == "column") {
      back = 3.5f * static_cast<float>(index + 1);
      lateral = 0.0f;
    } else if (formation_ == "spread") {
      back = 4.5f + static_cast<float>(index / 2) * 4.0f;
      lateral = 5.5f;
    }
    const WorldPos base = actor_world(target);
    WorldPos slot = base;
    slot.x += -target.facing_x * back + -target.facing_y * side * lateral;
    slot.y += -target.facing_y * back + target.facing_x * side * lateral;
    slot = clamp_to_map(map_, slot);
    // Obstacle-safe fallback: pull toward leader if formation slot is blocked.
    if (map_.is_blocked(feet_to_cell(slot))) {
      for (float t = 0.75f; t >= 0.0f; t -= 0.25f) {
        WorldPos candidate{base.x + (slot.x - base.x) * t, base.y + (slot.y - base.y) * t};
        candidate = clamp_to_map(map_, candidate);
        if (!map_.is_blocked(feet_to_cell(candidate))) {
          return candidate;
        }
      }
    }
    return slot;
  };
  std::vector<GridPos> occupied{feet_to_cell(actor_world(target))};
  for (const TrapRuntime& trap : traps_) {
    if (trap.detected && !trap.disarmed && !trap.triggered && !trap.crossing_allowed) {
      for (const auto& cell : trap.def.cells) {
        occupied.push_back(GridPos{cell.first, cell.second});
      }
    }
  }
  WorldPos result = formation_slot(follower);
  for (const Actor& other : actors_) {
    const bool current = other.id == follower.id;
    if (!current && (other.follow_target_id != target.id || !other.conscious())) continue;
    WorldPos slot = current ? result : formation_slot(other);
    const GridPos cell = feet_to_cell(slot);
    if (!map_.in_bounds(cell) || map_.is_blocked(cell) ||
        std::find(occupied.begin(), occupied.end(), cell) != occupied.end()) {
      slot = cell_center_feet(nearest_open_cell(map_, cell, occupied));
    }
    if (current) return slot;
    occupied.push_back(feet_to_cell(slot));
    if (other.id == follower.id) break;
  }
  return result;
}

void Encounter::refresh_follow_targets() {
  std::vector<Actor*> claimed = claimed_party_actors();
  for (Actor& actor : actors_) {
    if (actor.side != Side::Party || actor.control.kind == ControlKind::Player) {
      continue;
    }
    if (!actor.follow_target_id.empty()) {
      const Actor* target = find_actor(actor.follow_target_id);
      if (target != nullptr && target->conscious()) {
        continue;
      }
    }
    const Actor* nearest = nullptr;
    float best = 0.0f;
    for (Actor* candidate : claimed) {
      const float dist = distance_feet(actor_world(actor), actor_world(*candidate));
      if (nearest == nullptr || dist < best ||
          (dist == best && candidate->id < nearest->id)) {
        nearest = candidate;
        best = dist;
      }
    }
    if (nearest != nullptr) {
      actor.follow_target_id = nearest->id;
    } else if (!leader_id_.empty() && actor.id != leader_id_) {
      actor.follow_target_id = leader_id_;
    }
  }
}

std::vector<Actor*> Encounter::claimed_party_actors() {
  std::vector<Actor*> claimed;
  for (Actor& actor : actors_) {
    if (actor.side == Side::Party && actor.control.kind == ControlKind::Player &&
        actor.conscious()) {
      claimed.push_back(&actor);
    }
  }
  return claimed;
}

void Encounter::refresh_explore_paths() {
  refresh_follow_targets();
  for (Actor& actor : actors_) {
    if (!actor.follows() || actor.in_combat || !actor.conscious()) {
      continue;
    }
    const Actor* target = find_actor(actor.follow_target_id);
    if (target == nullptr) {
      continue;
    }
    const WorldPos slot = follow_slot(actor, *target);
    if (distance_feet(actor.world, slot) < 1.0f) {
      actor.explore_path.clear();
      continue;
    }
    const ContinuousPath path = find_continuous_path(map_, actor.world, slot);
    actor.explore_path = path.ok ? path.waypoints : std::vector<WorldPos>{};
  }
}

IntentResult Encounter::resolve_explore_move(Actor& actor, const Intent& intent) {
  if (actor.in_combat) {
    return reject("actor is in combat");
  }
  if (actor.follows()) {
    return reject("followers move with their follow target");
  }
  WorldPos dest = actor.world;
  if (intent.world_destination) {
    dest = WorldPos{intent.dest_x_feet, intent.dest_y_feet};
  } else {
    dest = cell_center_feet(intent.destination);
  }
  dest = clamp_to_map(map_, dest);
  const ContinuousPath path = find_continuous_path(map_, actor.world, dest);
  if (!path.ok) {
    return reject("no walkable path to destination");
  }
  actor.explore_path = path.waypoints;
  if (!traps_.empty() && actor.side == Side::Party) {
    detect_traps_passive();
    for (TrapRuntime& trap : traps_) {
      trap.crossing_allowed = trap.warned;
      if (TrapRuntime* chosen = known_trap_at(actor, feet_to_cell(dest)); chosen == &trap) {
        trap.warned = true;
        trap.crossing_allowed = true;
      }
    }
    bool crosses = false;
    WorldPos cursor = actor.world;
    for (const WorldPos& point : actor.explore_path) {
      const float length = distance_feet(cursor, point);
      const int samples = std::max(1, static_cast<int>(std::ceil(length * 2.0f)));
      for (int i = 1; i <= samples && !crosses; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(samples);
        const WorldPos sample{cursor.x + (point.x - cursor.x) * t,
                              cursor.y + (point.y - cursor.y) * t};
        if (known_trap_at(actor, feet_to_cell(sample)) != nullptr) {
          crosses = true;
        }
      }
      cursor = point;
    }
    if (crosses && known_trap_at(actor, feet_to_cell(dest)) == nullptr) {
      GridMap safe = map_;
      for (const TrapRuntime& trap : traps_) {
        if (trap.detected && !trap.disarmed && !trap.triggered) {
          for (const auto& cell : trap.def.cells) {
            const GridPos pos{cell.first, cell.second};
            if (safe.in_bounds(pos) && pos != feet_to_cell(actor.world)) {
              safe.set_blocked(pos, true);
            }
          }
        }
      }
      const ContinuousPath detour = find_continuous_path(safe, actor.world, dest);
      if (detour.ok) {
        actor.explore_path = detour.waypoints;
      }
    }
  }
  GameplayEvent step;
  step.key = "footstep";
  step.source_id = actor.id;
  step.x_feet = actor.world.x;
  step.y_feet = actor.world.y;
  emit_gameplay(std::move(step));
  GameplayEvent move;
  move.key = "move";
  move.source_id = actor.id;
  move.x_feet = dest.x;
  move.y_feet = dest.y;
  emit_gameplay(std::move(move));
  refresh_explore_paths();
  IntentResult result;
  result.ok = true;
  return result;
}

void Encounter::add_blocked_cells(const std::vector<GridPos>& cells) {
  for (const GridPos& cell : cells) {
    if (!map_.in_bounds(cell)) {
      continue;
    }
    bool protected_cell = false;
    for (const Actor& actor : actors_) {
      if (!actor.alive()) {
        continue;
      }
      if (actor.position == cell || feet_to_cell(actor.world) == cell) {
        protected_cell = true;
        break;
      }
    }
    if (!protected_cell && area_door_at(cell) != nullptr) {
      protected_cell = true;
    }
    if (!protected_cell) {
      map_.set_blocked(cell, true);
    }
  }
}

TrapRuntime* Encounter::known_trap_at(const Actor& actor, GridPos cell) {
  if (mode_ != PlayMode::Exploration || actor.side != Side::Party || actor.in_combat) {
    return nullptr;
  }
  for (TrapRuntime& trap : traps_) {
    if (!trap.detected || trap.disarmed || trap.triggered) {
      continue;
    }
    for (const auto& entry : trap.def.cells) {
      if (entry.first == cell.x && entry.second == cell.y) {
        return &trap;
      }
    }
  }
  return nullptr;
}

void Encounter::move_along_path(Actor& actor, float feet) {
  auto hits_body = [&](WorldPos candidate, WorldPos from) {
    for (const Actor& other : actors_) {
      if (other.id == actor.id || !other.conscious()) {
        continue;
      }
      // Party members can slip past one another in narrow passages while
      // catching up. Combat still gives each character a separate cell.
      if (mode_ == PlayMode::Exploration && actor.follows() &&
          actor.side == Side::Party && other.side == Side::Party &&
          actor.follow_stuck_seconds > 0.2f) {
        continue;
      }
      const float new_d = distance_feet(candidate, other.world);
      const float old_d = distance_feet(from, other.world);
      if (new_d < 1.5f && new_d + 0.02f < old_d) {
        return true;
      }
    }
    return false;
  };

  float remaining = feet;
  int trap_detours = 0;
  while (remaining > 0.001f && !actor.explore_path.empty()) {
    WorldPos& next = actor.explore_path.front();
    const float dist = distance_feet(actor.world, next);
    if (dist <= 0.001f) {
      actor.explore_path.erase(actor.explore_path.begin());
      continue;
    }
    actor.facing_x = (next.x - actor.world.x) / dist;
    actor.facing_y = (next.y - actor.world.y) / dist;
    actor.facing_yaw = static_cast<int>(
        std::lround(std::atan2(actor.facing_x, actor.facing_y) * 180.0 / 3.141592653589793));

    const float step = std::min({remaining, dist, 0.5f});
    const WorldPos candidate =
        (step >= dist - 0.001f)
            ? next
            : WorldPos{actor.world.x + actor.facing_x * step,
                       actor.world.y + actor.facing_y * step};

    if (!walkable_feet(map_, candidate)) {
      actor.explore_path.clear();
      break;
    }
    if (!traps_.empty() && mode_ == PlayMode::Exploration && actor.side == Side::Party) {
      const GridPos from_cell = feet_to_cell(actor.world);
      const GridPos to_cell = feet_to_cell(candidate);
      if (from_cell != to_cell) {
        sync_grid_from_world(actor);
        detect_traps_passive();
        TrapRuntime* trap = known_trap_at(actor, to_cell);
        if (trap != nullptr) {
          const WorldPos goal = actor.explore_path.back();
          bool deliberate = false;
          for (const auto& cell : trap->def.cells) {
            const GridPos target{cell.first, cell.second};
            if (!actor.follows() && feet_to_cell(goal) == target) {
              deliberate = true;
            }
          }
          if (deliberate) {
            trap->warned = true;
            trap->crossing_allowed = true;
          } else {
            GridMap safe = map_;
            for (const TrapRuntime& other : traps_) {
              if (other.detected && !other.disarmed && !other.triggered) {
                for (const auto& cell : other.def.cells) {
                  const GridPos pos{cell.first, cell.second};
                  if (safe.in_bounds(pos) && pos != from_cell) {
                    safe.set_blocked(pos, true);
                  }
                }
              }
            }
            const ContinuousPath detour = find_continuous_path(safe, actor.world, goal);
            bool safe_first_step = detour.ok && !detour.waypoints.empty();
            std::vector<WorldPos> detour_path = detour.waypoints;
            if (safe_first_step) {
              WorldPos cursor = actor.world;
              bool clipped = false;
              for (const WorldPos& point : detour_path) {
                const float d = distance_feet(cursor, point);
                const int samples = std::max(1, static_cast<int>(std::ceil(d * 4.0f)));
                for (int i = 1; i <= samples && !clipped; ++i) {
                  const float t = static_cast<float>(i) / static_cast<float>(samples);
                  const WorldPos probe{cursor.x + (point.x - cursor.x) * t,
                                       cursor.y + (point.y - cursor.y) * t};
                  clipped = known_trap_at(actor, feet_to_cell(probe)) != nullptr;
                }
                cursor = point;
              }
              if (clipped) {
                // Return to the center of this cell so the detour follows cell
                // centers instead of clipping the corner of the trap.
                const WorldPos center = cell_center_feet(from_cell);
                const ContinuousPath centered = find_continuous_path(safe, center, goal);
                if (centered.ok && distance_feet(actor.world, center) > 0.001f) {
                  detour_path = centered.waypoints;
                  detour_path.insert(detour_path.begin(), center);
                } else {
                  safe_first_step = false;
                }
              }
            }
            if (safe_first_step && trap_detours < 4) {
              ++trap_detours;
              actor.explore_path = std::move(detour_path);
              continue;
            }
            if (safe_first_step) {
              actor.explore_path.clear();
              break;
            }
            if (!trap->crossing_allowed) {
              trap->warned = true;
              log_line(actor.name + " stops before " + trap->def.name +
                       ". Disarm it, or move again to cross it.");
              for (Actor& member : actors_) {
                if (member.side == Side::Party) {
                  member.explore_path.clear();
                }
              }
              break;
            }
          }
        }
      }
    }
    if (hits_body(candidate, actor.world)) {
      // Try a gentle perpendicular slide around the blocking actor.
      const WorldPos left{actor.world.x - actor.facing_y * step,
                          actor.world.y + actor.facing_x * step};
      const WorldPos right{actor.world.x + actor.facing_y * step,
                           actor.world.y - actor.facing_x * step};
      if (walkable_feet(map_, left) && !hits_body(left, actor.world) &&
          known_trap_at(actor, feet_to_cell(left)) == nullptr) {
        actor.world = left;
        remaining -= step;
        continue;
      }
      if (walkable_feet(map_, right) && !hits_body(right, actor.world) &&
          known_trap_at(actor, feet_to_cell(right)) == nullptr) {
        actor.world = right;
        remaining -= step;
        continue;
      }
      break;
    }
    actor.world = candidate;
    remaining -= step;
    if (step >= dist - 0.001f) {
      actor.explore_path.erase(actor.explore_path.begin());
    }
  }
  sync_grid_from_world(actor);
}

void Encounter::advance_exploration(float seconds) {
  if (!started_ || finished_ || seconds <= 0.0f) {
    return;
  }
  refresh_explore_paths();
  for (Actor& actor : actors_) {
    if (actor.in_combat || !actor.conscious()) {
      continue;
    }
    const float speed_fps =
        static_cast<float>(std::max(actor.speed, 20)) / kExploreWalkSecondsPerRound;
    const WorldPos before = actor.world;
    const Actor* leader = actor.follows() ? find_actor(actor.follow_target_id) : nullptr;
    float budget = speed_fps * seconds;
    if (leader != nullptr && leader->conscious() && mode_ == PlayMode::Exploration) {
      const float slot_gap = distance_feet(actor.world, follow_slot(actor, *leader));
      float multiplier = 1.0f;
      if (slot_gap > 8.0f) {
        multiplier = std::min(3.0f, 1.3f + (slot_gap - 8.0f) / 20.0f);
      }
      if (actor.follow_stuck_seconds > 0.0f) {
        GridMap safe = map_;
        for (const TrapRuntime& trap : traps_) {
          if (trap.detected && !trap.disarmed && !trap.triggered && !trap.crossing_allowed) {
            for (const auto& cell : trap.def.cells) {
              const GridPos pos{cell.first, cell.second};
              if (safe.in_bounds(pos) && pos != feet_to_cell(actor.world)) {
                safe.set_blocked(pos, true);
              }
            }
          }
        }
        const WorldPos goal = follow_slot(actor, *leader);
        const WorldPos center = cell_center_feet(feet_to_cell(actor.world));
        if (walkable_feet(map_, center)) {
          const ContinuousPath route = find_continuous_path(safe, center, goal);
          if (route.ok) {
            actor.explore_path = route.waypoints;
            bool direct = !actor.explore_path.empty() && actor.follow_stuck_seconds > 0.2f;
            if (direct) {
              const WorldPos next = actor.explore_path.front();
              const float length = distance_feet(actor.world, next);
              const int samples = std::max(1, static_cast<int>(std::ceil(length * 4.0f)));
              for (int i = 1; i <= samples && direct; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(samples);
                const WorldPos probe{actor.world.x + (next.x - actor.world.x) * t,
                                     actor.world.y + (next.y - actor.world.y) * t};
                direct = walkable_feet(safe, probe);
              }
            }
            if (!direct && distance_feet(actor.world, center) > 0.001f) {
              actor.explore_path.insert(actor.explore_path.begin(), center);
            }
          }
        }
        if (actor.explore_path.empty()) {
          const GridPos target_cell = feet_to_cell(actor_world(*leader));
          std::vector<GridPos> taken{target_cell};
          const GridPos nearby = nearest_open_cell(safe, target_cell, taken);
          const ContinuousPath route =
              find_continuous_path(safe, actor.world, cell_center_feet(nearby));
          if (route.ok) actor.explore_path = route.waypoints;
        }
        multiplier = std::max(multiplier, slot_gap > 8.0f ? 1.5f : 1.0f);
      }
      budget *= multiplier;
      if (multiplier > 1.0f) budget = std::min(budget, std::max(speed_fps * seconds, slot_gap));
    }
    move_along_path(actor, budget);
    if (!actor.follows() || mode_ == PlayMode::Combat) {
      actor.follow_stuck_seconds = 0.0f;
      continue;
    }
    const Actor* target = find_actor(actor.follow_target_id);
    if (target == nullptr || !target->conscious()) {
      actor.follow_stuck_seconds = 0.0f;
      continue;
    }
    const float gap = distance_feet(actor.world, follow_slot(actor, *target));
    const float moved = distance_feet(before, actor.world);
    if (gap > 1.5f && moved < std::min(0.05f, speed_fps * seconds * 0.25f)) {
      actor.follow_stuck_seconds += seconds;
    } else if (gap <= 1.5f) {
      actor.follow_stuck_seconds = 0.0f;
    } else if (actor.follow_stuck_seconds > 0.0f) {
      // Keep following the recovery route until the follower rejoins the party.
      actor.follow_stuck_seconds = std::max(actor.follow_stuck_seconds, 0.21f);
    }
  }
  update_party_fog();
  detect_traps_passive();
  for (Actor& actor : actors_) {
    if (actor.side == Side::Party && actor.conscious()) {
      trigger_traps_at(actor);
    }
  }
  detect_traps_passive();
  evaluate_sub_areas();
  evaluate_region_triggers();
  evaluate_notice();
  try_join_from_roam();
}

bool Encounter::can_see_point(const Actor& viewer, WorldPos point) const {
  if (!viewer.conscious()) {
    return false;
  }
  const GridPos target = feet_to_cell(point);
  if (cell_hidden_by_closed_door(target) &&
      !cell_hidden_by_closed_door(feet_to_cell(actor_world(viewer)))) {
    return false;
  }
  return hexcore::can_see_point(map_, ambient_, lights_, actor_world(viewer), viewer.senses(),
                                point);
}

bool Encounter::can_see(const Actor& viewer, const Actor& target) const {
  if (!viewer.conscious() || !target.alive()) {
    return false;
  }
  if (target.hidden && viewer.side != target.side) {
    return false;
  }
  return can_see_point(viewer, actor_world(target));
}

LightLevel Encounter::light_at_actor(const Actor& actor) const {
  return light_at(map_, ambient_, lights_, actor_world(actor));
}

LightLevel Encounter::perceived_light_of(const Actor& viewer, const Actor& target) const {
  const float dist = distance_feet(actor_world(viewer), actor_world(target));
  return perceived_light(light_at_actor(target), viewer.darkvision_feet, dist);
}

Obscurement Encounter::obscurement_of(const Actor& viewer, const Actor& target) const {
  if (!line_of_sight(map_, actor_world(viewer), actor_world(target))) {
    return Obscurement::Heavy;
  }
  const float dist = distance_feet(actor_world(viewer), actor_world(target));
  if (dist > static_cast<float>(viewer.view_distance_feet) + 0.01f) {
    return Obscurement::Heavy;
  }
  return obscurement_for(perceived_light_of(viewer, target));
}

bool Encounter::party_can_see_actor(const Actor& target) const {
  if (target.side == Side::Party) {
    return true;
  }
  if (actor_hidden_by_closed_door(target)) {
    return false;
  }
  for (const Actor& actor : actors_) {
    if (actor.side == Side::Party && actor.conscious() && can_see(actor, target)) {
      return true;
    }
  }
  return false;
}

std::string Encounter::vision_owner_of(const Actor& actor) const {
  if (actor.side != Side::Party) {
    return {};
  }
  if (actor.control.kind == ControlKind::Player) {
    return actor.control.player_id;
  }
  std::unordered_set<std::string> seen;
  const Actor* current = &actor;
  while (current != nullptr && current->follows()) {
    if (!seen.insert(current->id).second) {
      return {};
    }
    current = find_actor(current->follow_target_id);
    if (current == nullptr) {
      return {};
    }
    if (current->control.kind == ControlKind::Player) {
      return current->control.player_id;
    }
  }
  return {};
}

bool Encounter::actor_contributes_vision_to(const Actor& viewer,
                                            const std::string& player_id) const {
  if (viewer.side != Side::Party || !viewer.conscious() || player_id.empty()) {
    return false;
  }
  if (rules_.shared_party_vision) {
    return true;
  }
  return vision_owner_of(viewer) == player_id;
}

bool Encounter::player_can_see_actor(const std::string& player_id,
                                     const Actor& target) const {
  if (actor_hidden_by_closed_door(target) && target.side != Side::Party) {
    return false;
  }
  if (rules_.shared_party_vision) {
    return party_can_see_actor(target);
  }
  if (target.side == Side::Party) {
    if (vision_owner_of(target) == player_id) {
      return true;
    }
  }
  for (const Actor& actor : actors_) {
    if (actor_contributes_vision_to(actor, player_id) && can_see(actor, target)) {
      return true;
    }
  }
  return false;
}

std::uint64_t Encounter::compute_fog_key() const {
  std::uint64_t h = 14695981039346656037ULL;
  auto mix = [&](std::uint64_t v) {
    h ^= v;
    h *= 1099511628211ULL;
  };
  mix(static_cast<std::uint64_t>(map_.width));
  mix(static_cast<std::uint64_t>(map_.height));
  mix(static_cast<std::uint64_t>(ambient_));
  mix(rules_.shared_party_vision ? 1ULL : 0ULL);
  mix(party_explored_.size());
  for (char b : map_.blocked) {
    mix(static_cast<std::uint64_t>(static_cast<unsigned char>(b)));
  }
  for (const Actor& actor : actors_) {
    if (actor.side != Side::Party) {
      continue;
    }
    mix(actor.conscious() ? 1ULL : 0ULL);
    mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(std::lround(actor.world.x * 2.0f))));
    mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(std::lround(actor.world.y * 2.0f))));
    mix(static_cast<std::uint64_t>(actor.darkvision_feet));
    mix(static_cast<std::uint64_t>(actor.view_distance_feet));
  }
  for (const AreaDoorRuntime& door : area_doors_) {
    mix(door.closed ? 1ULL : 0ULL);
    mix(door.revealed ? 1ULL : 0ULL);
  }
  for (const LightSource& light : lights_) {
    mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(std::lround(light.position.x * 2.0f))));
    mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(std::lround(light.position.y * 2.0f))));
    mix(static_cast<std::uint64_t>(light.bright_feet));
    mix(static_cast<std::uint64_t>(light.dim_feet));
  }
  return h;
}

void Encounter::ensure_party_fog_cache() const {
  const std::size_t cells = static_cast<std::size_t>(std::max(0, map_.width * map_.height));
  const std::uint64_t key = compute_fog_key();
  if (party_explored_valid_ && party_explored_key_ == key && party_fog_valid_ &&
      party_fog_key_ == key && party_fog_cache_.size() == cells) {
    return;
  }
  std::vector<FogState> next(cells, FogState::Unseen);
  for (int y = 0; y < map_.height; ++y) {
    for (int x = 0; x < map_.width; ++x) {
      const GridPos cell{x, y};
      const std::size_t idx = static_cast<std::size_t>(map_.index(cell));
      if (cell_hidden_by_closed_door(cell)) {
        next[idx] = FogState::Unseen;
        continue;
      }
      const WorldPos point = cell_center_feet(cell);
      bool visible = false;
      for (const Actor& actor : actors_) {
        if (actor.side == Side::Party && actor.conscious() && can_see_point(actor, point)) {
          visible = true;
          break;
        }
      }
      if (visible) {
        next[idx] = FogState::Visible;
      } else if (idx < party_explored_.size() && party_explored_[idx] != 0) {
        next[idx] = FogState::Explored;
      }
    }
  }
  if (!party_fog_valid_ || next != party_fog_cache_) {
    ++fog_revision_;
  }
  party_fog_cache_ = std::move(next);
  party_fog_key_ = key;
  party_fog_valid_ = true;
}

std::uint64_t Encounter::fog_revision() const {
  ensure_party_fog_cache();
  return fog_revision_;
}

FogState Encounter::party_fog_at(GridPos cell) const {
  if (!map_.in_bounds(cell)) {
    return FogState::Unseen;
  }
  ensure_party_fog_cache();
  const int index = map_.index(cell);
  if (index < 0 || static_cast<std::size_t>(index) >= party_fog_cache_.size()) {
    return FogState::Unseen;
  }
  return party_fog_cache_[static_cast<std::size_t>(index)];
}

FogState Encounter::player_fog_at(const std::string& player_id, GridPos cell) const {
  if (rules_.shared_party_vision) {
    return party_fog_at(cell);
  }
  if (!map_.in_bounds(cell)) {
    return FogState::Unseen;
  }
  if (cell_hidden_by_closed_door(cell)) {
    return FogState::Unseen;
  }
  const WorldPos point = cell_center_feet(cell);
  for (const Actor& actor : actors_) {
    if (actor_contributes_vision_to(actor, player_id) && can_see_point(actor, point)) {
      return FogState::Visible;
    }
  }
  const auto found = player_explored_.find(player_id);
  const int index = map_.index(cell);
  if (found != player_explored_.end() && index >= 0 &&
      static_cast<std::size_t>(index) < found->second.size() &&
      found->second[static_cast<std::size_t>(index)] != 0) {
    return FogState::Explored;
  }
  return FogState::Unseen;
}

void Encounter::assign_control_ai(const std::string& actor_id) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr) {
    return;
  }
  actor->control = ai_owner();
  refresh_follow_targets();
}

void Encounter::restore_player_control(const std::string& actor_id,
                                       const std::string& player_id) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr || player_id.empty()) {
    return;
  }
  actor->control = player_owner(player_id);
  actor->follow_target_id.clear();
  refresh_follow_targets();
}

void Encounter::update_party_fog() {
  const std::size_t cells = static_cast<std::size_t>(std::max(0, map_.width * map_.height));
  if (party_explored_.size() != cells) {
    party_explored_.assign(cells, 0);
    party_fog_valid_ = false;
  }
  const std::uint64_t key = compute_fog_key();
  if (party_fog_valid_ && party_fog_key_ == key && party_fog_cache_.size() == cells) {
    return;
  }
  ensure_party_fog_cache();
  for (std::size_t i = 0; i < cells; ++i) {
    if (party_fog_cache_[i] == FogState::Visible) {
      party_explored_[i] = 1;
    }
  }
  std::unordered_set<std::string> owners;
  for (const Actor& actor : actors_) {
    const std::string owner = vision_owner_of(actor);
    if (!owner.empty()) {
      owners.insert(owner);
    }
  }
  for (const std::string& owner : owners) {
    std::vector<char>& explored = player_explored_[owner];
    if (explored.size() != cells) {
      explored.assign(cells, 0);
    }
    if (rules_.shared_party_vision) {
      for (std::size_t i = 0; i < cells; ++i) {
        if (party_fog_cache_[i] == FogState::Visible) {
          explored[i] = 1;
        }
      }
    } else {
      for (int y = 0; y < map_.height; ++y) {
        for (int x = 0; x < map_.width; ++x) {
          const GridPos cell{x, y};
          if (player_fog_at(owner, cell) == FogState::Visible) {
            explored[static_cast<std::size_t>(map_.index(cell))] = 1;
          }
        }
      }
    }
  }
  for (Actor& actor : actors_) {
    const LightLevel perceived =
        actor.darkvision_feet > 0
            ? perceived_light(light_at_actor(actor), actor.darkvision_feet, 0.0f)
            : light_at_actor(actor);
    actor.grayscale_sight =
        actor.darkvision_feet > 0 && light_at_actor(actor) == LightLevel::Darkness &&
        perceived != LightLevel::Darkness;
  }
  party_explored_key_ = key;
  party_explored_valid_ = true;
}

int Encounter::effective_notice_radius_feet() const {
  for (const EncounterTrigger& trigger : triggers_) {
    if (trigger.kind == "notice" && trigger.radius_feet > 0) {
      return trigger.radius_feet;
    }
  }
  return notice_radius_feet_;
}

bool Encounter::has_line_of_sight(const std::string& attacker_id,
                                  const std::string& target_id) const {
  const Actor* attacker = find_actor(attacker_id);
  const Actor* target = find_actor(target_id);
  if (attacker == nullptr || target == nullptr) {
    return false;
  }
  const WorldPos from = actor_world(*attacker);
  const WorldPos to = actor_world(*target);
  return line_of_sight(map_, from, to) &&
         cover_from_obstacles(map_, feet_to_cell(from), feet_to_cell(to)) != Cover::Total;
}

NoticeResult Encounter::notice_check(const Actor& observer, Actor& subject) {
  NoticeResult result;
  result.observer_id = observer.id;
  result.subject_id = subject.id;
  if (!observer.conscious() || !subject.conscious() || !hostile(observer, subject)) {
    return result;
  }
  const int notice_radius = effective_notice_radius_feet();
  if (notice_radius > 0 &&
      distance_feet(actor_world(observer), actor_world(subject)) >
          static_cast<float>(notice_radius) + 0.01f) {
    return result;
  }
  const WorldPos from = actor_world(observer);
  const WorldPos to = actor_world(subject);
  if (!line_of_sight(map_, from, to) ||
      cover_from_obstacles(map_, feet_to_cell(from), feet_to_cell(to)) == Cover::Total) {
    return result;
  }
  if (!can_see_point(observer, actor_world(subject))) {
    return result;
  }
  const Obscurement obscurement = obscurement_of(observer, subject);
  if (sight_perception_auto_fails(obscurement)) {
    return result;
  }
  result.perception = passive_perception_for_sight(observer.passive_perception, obscurement);
  if (!subject.hidden) {
    result.noticed = true;
    result.stealth_total = 0;
    return result;
  }
  result.rolled = true;
  DiceExpr expr;
  expr.count = 1;
  expr.sides = 20;
  expr.modifier = subject.stealth_bonus;
  if (obscurement == Obscurement::Light) {
    // Dim light penalizes the observer, not the hider.
  }
  const RollResult rolled = dice_.roll(expr);
  result.stealth_total = rolled.total;
  result.noticed = result.stealth_total < result.perception;
  log_line(observer.name + " Perception " + std::to_string(result.perception) + " vs " +
           subject.name + " Stealth " + std::to_string(result.stealth_total) +
           (result.noticed ? " — noticed" : " — unseen"));
  return result;
}

bool Encounter::evaluate_notice() {
  if (!started_ || finished_) {
    return false;
  }
  bool any = false;
  for (Actor& enemy : actors_) {
    if (enemy.side != Side::Enemy || !enemy.conscious()) {
      continue;
    }
    for (Actor& member : actors_) {
      if (member.side != Side::Party || !member.conscious()) {
        continue;
      }
      const NoticeResult enemy_sees = notice_check(enemy, member);
      const NoticeResult party_sees = notice_check(member, enemy);
      if (enemy_sees.noticed || party_sees.noticed) {
        any = true;
        if (mode_ != PlayMode::Combat) {
          if (!trigger_enabled("notice")) {
            continue;
          }
          log_line(enemy.name + " and the party notice each other");
          enter_combat("notice");
          return true;
        }
        if (!enemy.in_combat) {
          join_combatant(enemy, "noticed");
        }
        if (!member.in_combat) {
          join_combatant(member, "noticed");
        }
      }
    }
  }
  return any;
}

void Encounter::refresh_zone_center() {
  float sx = 0.0f;
  float sy = 0.0f;
  int count = 0;
  for (const Actor& actor : actors_) {
    if (!actor.in_combat || !actor.alive()) {
      continue;
    }
    const WorldPos pos = actor_world(actor);
    sx += pos.x;
    sy += pos.y;
    ++count;
  }
  if (count > 0) {
    zone_center_ = WorldPos{sx / static_cast<float>(count), sy / static_cast<float>(count)};
  }
}

std::vector<WorldPos> Encounter::combat_zone_anchors() const {
  std::vector<WorldPos> anchors;
  for (const Actor& actor : actors_) {
    if (actor.in_combat && actor.alive()) {
      anchors.push_back(actor_world(actor));
    }
  }
  return anchors;
}

bool Encounter::inside_join_radius(const Actor& actor) const {
  const WorldPos pos = actor_world(actor);
  for (const Actor& other : actors_) {
    if (!other.in_combat || !other.alive() || other.id == actor.id) {
      continue;
    }
    if (distance_feet(pos, actor_world(other)) <=
        static_cast<float>(join_radius_feet_) + 0.01f) {
      return true;
    }
  }
  return false;
}

bool Encounter::aware_of_combat(const Actor& actor) const {
  for (const Actor& other : actors_) {
    if (!other.in_combat || !other.conscious() || other.id == actor.id) {
      continue;
    }
    if (can_see(actor, other) || can_see(other, actor)) {
      return true;
    }
  }
  return false;
}

bool Encounter::should_join_combat(const Actor& actor) const {
  if (!actor.alive() || actor.in_combat || mode_ != PlayMode::Combat) {
    return false;
  }
  // Join radius plus line of sight. Notice is handled separately and can pull
  // a creature in even when it is outside the radius.
  if (inside_join_radius(actor)) {
    for (const Actor& other : actors_) {
      if (other.in_combat && other.alive() && other.id != actor.id &&
          line_of_sight(map_, actor_world(actor), actor_world(other))) {
        return true;
      }
    }
  }
  return false;
}

bool Encounter::in_encounter_awareness(const Actor& actor) const {
  return should_join_combat(actor) || actor.in_combat;
}

bool Encounter::actor_in_combat(const std::string& actor_id) const {
  const Actor* actor = find_actor(actor_id);
  return actor != nullptr && actor->in_combat;
}

void Encounter::insert_initiative(Actor& actor) {
  DiceEngine& dice = dice_;
  std::vector<Combatant> one{Combatant{actor.id, actor.abilities.dexterity}};
  const auto rolled = roll_initiative(dice, one, bus_);
  const InitiativeEntry& entry = rolled.front();
  initiative_totals_[actor.id] = entry.total;
  initiative_dex_[actor.id] = actor.abilities.dexterity;
  log_line(format_initiative_log(actor.name, entry));

  std::size_t insert_at = turn_order_.size();
  for (std::size_t i = 0; i < turn_order_.size(); ++i) {
    const std::string& other_id = turn_order_[i];
    const int other_total = initiative_totals_[other_id];
    const int other_dex = initiative_dex_[other_id];
    if (entry.total > other_total ||
        (entry.total == other_total && actor.abilities.dexterity > other_dex) ||
        (entry.total == other_total && actor.abilities.dexterity == other_dex &&
         actor.id < other_id)) {
      insert_at = i;
      break;
    }
  }
  turn_order_.insert(turn_order_.begin() + static_cast<std::ptrdiff_t>(insert_at), actor.id);
  // Late join: act this round if the slot has not passed; otherwise next round.
  if (static_cast<int>(insert_at) <= turn_index_) {
    turn_index_ += 1;
    log_line(actor.name + " joins initiative and acts next round");
  } else {
    log_line(actor.name + " joins initiative and acts this round");
  }
}


GridPos snap_cell_keep_distance(const GridMap& map, WorldPos from,
                               const std::vector<WorldPos>& opponents,
                               const std::vector<GridPos>& occupied) {
  const GridPos preferred = feet_to_cell(from);
  auto usable = [&](GridPos cell) {
    if (!map.in_bounds(cell) || map.is_blocked(cell)) {
      return false;
    }
    for (GridPos taken : occupied) {
      if (taken == cell) {
        return false;
      }
    }
    return true;
  };
  if (opponents.empty()) {
    return nearest_open_cell(map, preferred, occupied);
  }
  // A candidate keeps distance when its center is no closer than the actor's
  // current spot to any opponent. Among those, take the smallest move; on a
  // tie, the one farthest from the opponents.
  std::vector<float> old_dist;
  for (const WorldPos& opponent : opponents) {
    old_dist.push_back(distance_feet(from, opponent));
  }
  bool found = false;
  GridPos best = preferred;
  float best_move = 0.0f;
  float best_away = 0.0f;
  const int max_radius = std::max(map.width, map.height);
  for (int radius = 0; radius <= max_radius; ++radius) {
    for (int dy = -radius; dy <= radius; ++dy) {
      for (int dx = -radius; dx <= radius; ++dx) {
        if (std::max(std::abs(dx), std::abs(dy)) != radius) {
          continue;
        }
        const GridPos cell{preferred.x + dx, preferred.y + dy};
        if (!usable(cell)) {
          continue;
        }
        const WorldPos center = cell_center_feet(cell);
        bool keeps = true;
        float away = 0.0f;
        for (std::size_t i = 0; i < opponents.size(); ++i) {
          const float d = distance_feet(center, opponents[i]);
          if (d + 0.001f < old_dist[i]) {
            keeps = false;
            break;
          }
          away += d - old_dist[i];
        }
        if (!keeps) {
          continue;
        }
        const float move = distance_feet(from, center);
        const bool better = !found || move < best_move - 0.01f ||
                            (std::fabs(move - best_move) <= 0.01f && away > best_away);
        if (better) {
          found = true;
          best = cell;
          best_move = move;
          best_away = away;
        }
      }
    }
    // Candidates farther out move at least (radius - 1) cells, so once a
    // keeping cell is found, one more ring is enough.
    if (found && radius >= 1) {
      break;
    }
  }
  return found ? best : nearest_open_cell(map, preferred, occupied);
}

std::vector<WorldPos> opposing_worlds(const std::vector<Actor>& actors, const Actor& actor,
                                     const Encounter& encounter) {
  std::vector<WorldPos> out;
  for (const Actor& other : actors) {
    if (other.id == actor.id || !other.alive() || other.side == actor.side ||
        other.side == Side::Neutral || actor.side == Side::Neutral) {
      continue;
    }
    out.push_back(other.world);
  }
  return out;
}

void Encounter::join_combatant(Actor& actor, const std::string& reason) {
  if (actor.in_combat || !actor.alive()) {
    return;
  }
  std::vector<GridPos> occupied;
  for (const Actor& other : actors_) {
    if (other.in_combat && other.alive() && other.id != actor.id) {
      occupied.push_back(other.position);
    }
  }
  actor.position = snap_cell_keep_distance(map_, actor.world, opposing_worlds(actors_, actor, *this), occupied);
  sync_world_from_grid(actor);
  actor.explore_path.clear();
  actor.in_combat = true;
  deferred_join_ids_.erase(
      std::remove(deferred_join_ids_.begin(), deferred_join_ids_.end(), actor.id),
      deferred_join_ids_.end());
  if (reason == "entered join radius") {
    log_line(actor.name + " joins combat");
  } else {
    log_line(actor.name + " joins combat (" + reason + ")");
  }
  if (mode_ == PlayMode::Combat && started_ && !turn_order_.empty()) {
    if (actor.control.is_player()) {
      actor.joins_on_round = round_ + 1;
      pending_round_joins_.push_back(actor.id);
      log_line(actor.name + " joins the combat bubble at the next round");
    } else {
      insert_initiative(actor);
    }
  }
  refresh_zone_center();
}

void Encounter::try_join_from_roam() {
  if (mode_ != PlayMode::Combat) {
    return;
  }
  bool joined = true;
  int guard = 0;
  while (joined && guard < 16) {
    joined = false;
    ++guard;
    for (Actor& actor : actors_) {
      if (should_join_combat(actor) && actor.conscious()) {
        join_combatant(actor, inside_join_radius(actor) ? "entered join radius"
                                                        : "aware of combat");
        joined = true;
      }
    }
  }
}

void Encounter::enter_combat(const std::string& reason) {
  if (mode_ == PlayMode::Combat && !turn_order_.empty()) {
    try_join_from_roam();
    return;
  }
  const bool passive_trigger = (reason == "notice" || reason == "region");
  const int seed_radius = std::max(
      join_radius_feet_, reason == "notice" ? effective_notice_radius_feet() : 0);

  std::vector<Actor*> seeds;
  for (Actor& actor : actors_) {
    if (!actor.conscious()) {
      continue;
    }
    for (Actor& other : actors_) {
      if (!hostile(actor, other) || !other.conscious()) {
        continue;
      }
      const WorldPos aw = actor_world(actor);
      const WorldPos ow = actor_world(other);
      const bool in_radius =
          distance_feet(aw, ow) <= static_cast<float>(seed_radius) + 0.01f &&
          line_of_sight(map_, aw, ow);
      if (in_radius) {
        seeds.push_back(&actor);
        break;
      }
    }
  }
  if (seeds.empty()) {
    // Secondary pass: line-of-sight combatants only (never pull distant occluded packs).
    for (Actor& actor : actors_) {
      if (!actor.conscious()) {
        continue;
      }
      for (Actor& other : actors_) {
        if (!hostile(actor, other) || !other.conscious()) {
          continue;
        }
        if (line_of_sight(map_, actor_world(actor), actor_world(other))) {
          seeds.push_back(&actor);
          break;
        }
      }
    }
  }
  if (seeds.empty()) {
    if (passive_trigger) {
      return;
    }
    for (Actor& actor : actors_) {
      if (actor.conscious()) {
        seeds.push_back(&actor);
      }
    }
  }

  number_duplicate_enemies(actors_);
  mode_ = PlayMode::Combat;
  combat_from_exploration_ = true;
  for (Actor& actor : actors_) {
    actor.in_combat = false;
    actor.legendary_remaining = actor.legendary_max;
  }
  lair_used_this_round_ = false;
  legendary_window_open_ = false;
  legendary_window_ended_id_.clear();
  log_line("Combat starts");
  emit_runtime_signal("combat.started", reason);

  std::vector<GridPos> occupied;
  for (Actor* actor : seeds) {
    actor->position = snap_cell_keep_distance(map_, actor->world, opposing_worlds(actors_, *actor, *this), occupied);
    occupied.push_back(actor->position);
    sync_world_from_grid(*actor);
    actor->explore_path.clear();
    actor->in_combat = true;
  }

  // Pull anyone already inside the radius of a seed combatant.
  try_join_from_roam();

  // Single-player followers who fell behind catch up and join when the leader
  // starts combat. A co-op player outside the bubble stays in free roam.
  if (single_player_party(actors_, connected_players_)) {
    for (Actor& actor : actors_) {
      if (actor.side != Side::Party || actor.in_combat || !actor.conscious() ||
          !actor.follows() || actor.control.kind == ControlKind::Player) {
        continue;
      }
      const Actor* target = find_actor(actor.follow_target_id);
      if (target == nullptr || !target->in_combat) {
        continue;
      }
      const WorldPos slot = follow_slot(actor, *target);
      actor.world = slot;
      sync_grid_from_world(actor);
      join_combatant(actor, "caught up to the leader");
    }
  }

  separate_combatants(actors_, map_, leader_id_);
  std::vector<Combatant> combatants;
  for (const Actor& actor : actors_) {
    if (actor.in_combat && actor.alive()) {
      Combatant combatant{actor.id, actor.abilities.dexterity};
      combatant.advantage = actor.has_feature("feral_instinct");
      combatants.push_back(combatant);
    }
  }
  const auto order = roll_initiative(dice_, combatants, bus_);
  turn_order_.clear();
  initiative_totals_.clear();
  initiative_dex_.clear();
  log_line("Initiative");
  for (const InitiativeEntry& entry : order) {
    turn_order_.push_back(entry.id);
    initiative_totals_[entry.id] = entry.total;
    initiative_dex_[entry.id] = entry.dexterity;
    const Actor* named = find_actor(entry.id);
    log_line(format_initiative_log(named != nullptr ? named->name : entry.id, entry));
  }
  deferred_join_ids_.clear();
  for (const Actor& actor : actors_) {
    if (!actor.in_combat && actor.alive()) {
      deferred_join_ids_.push_back(actor.id);
    }
  }
  refresh_zone_center();
  round_ = 1;
  turn_index_ = 0;
  finished_ = false;
  winner_.clear();
  determine_surprise();
  begin_turn();
}

void Encounter::start_in_place_combat(const std::string& reason, int radius_feet) {
  if (radius_feet > 0) {
    join_radius_feet_ = radius_feet;
  }
  enter_combat(reason);
}

void Encounter::apply_combat_grid(const GridMap& grid) {
  if (grid.width <= 0 || grid.height <= 0) {
    return;
  }
  map_ = grid;
  for (Actor& actor : actors_) {
    if (actor.in_combat) {
      actor.position = nearest_open_cell(map_, actor.position, {});
      sync_world_from_grid(actor);
    }
  }
  separate_combatants(actors_, map_, leader_id_);
}

void Encounter::enter_exploration_after_combat() {
  emit_runtime_signal("combat.ended", "exploration");
  mode_ = PlayMode::Exploration;
  turn_order_.clear();
  round_ = 0;
  turn_index_ = 0;
  finished_ = false;
  winner_.clear();
  deferred_join_ids_.clear();
  for (Actor& actor : actors_) {
    actor.in_combat = false;
    actor.explore_path.clear();
    const bool can_stand =
        actor.side == Side::Party && actor.alive() && actor.conscious() && actor.hp > 0 &&
        actor.speed > 0 &&
        !has_condition(actor.conditions, Condition::Incapacitated) &&
        !has_condition(actor.conditions, Condition::Paralyzed) &&
        !has_condition(actor.conditions, Condition::Petrified) &&
        !has_condition(actor.conditions, Condition::Stunned) &&
        !has_condition(actor.conditions, Condition::Restrained);
    if (can_stand && has_condition(actor.conditions, Condition::Prone)) {
      remove_condition(actor.conditions, Condition::Prone);
      log_line(actor.name + " stands up");
    }
    sync_world_from_grid(actor);
  }
  refresh_follow_targets();
  update_party_fog();
  log_line("Combat ends; free movement resumes");
}

void Encounter::set_world_for_test(const std::string& actor_id, WorldPos world) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr) {
    throw Error("unknown actor");
  }
  actor->world = clamp_to_map(map_, world);
  sync_grid_from_world(*actor);
}

RollMode Encounter::attack_mode_for_test(const std::string& attacker_id,
                                         const std::string& target_id,
                                         const std::string& attack_name) const {
  const Actor* attacker = find_actor(attacker_id);
  const Actor* target = find_actor(target_id);
  if (attacker == nullptr || target == nullptr) {
    throw Error("unknown actor");
  }
  const WeaponAttack* attack = find_attack(*attacker, attack_name);
  WeaponAttack dummy;
  dummy.kind = "melee";
  return attack_roll_mode(*attacker, *target, attack ? *attack : dummy, false);
}

}  // namespace hexcore

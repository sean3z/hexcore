// SPDX-License-Identifier: Apache-2.0
#include "hexcore/session.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/narrative.hpp"
#include "hexcore/condition.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/error.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/save.hpp"
#include "hexcore/shop.hpp"
#include "hexcore/creation.hpp"

#include <algorithm>
#include <filesystem>

namespace hexcore {
namespace {

const char* fog_name(FogState state) {
  switch (state) {
    case FogState::Visible:
      return "visible";
    case FogState::Explored:
      return "explored";
    case FogState::Unseen:
      return "unseen";
  }
  return "unseen";
}

}  // namespace

HostSession::HostSession() = default;

void HostSession::start_exploration(const std::string& data_root, std::uint64_t seed,
                                    int max_players) {
  start_exploration(data_root, "srd51/encounters/sample_exploration.yaml", seed, max_players);
}

void HostSession::start_exploration(const std::string& data_root,
                                    const std::string& encounter_relative, std::uint64_t seed,
                                    int max_players) {
  seed_ = seed;
  data_root_ = play_data_root(data_root);
  dice_ = std::make_unique<DiceEngine>(seed);
  encounter_ = std::make_unique<Encounter>(*dice_);
  encounter_->load_from_data_root(data_root_, encounter_relative);
  const std::string schema_root =
      (std::filesystem::path(data_root_).parent_path() / "schemas" / "v1").string();
  const std::string rules_path =
      (std::filesystem::path(data_root_).parent_path() / "examples" / "rules.yaml").string();
  catalog_ = load_creation_catalog(data_root_, schema_root, rules_path);
  campaign_.reset();
  encounter_->start_exploration();
  encounter_->set_prompt_reactions(true);
  finish_lobby_setup(max_players);
}

void HostSession::start_campaign(const std::string& data_root, const std::string& campaign_relative,
                                 std::uint64_t seed, int max_players) {
  seed_ = seed;
  data_root_ = play_data_root(data_root);
  dice_ = std::make_unique<DiceEngine>(seed);
  encounter_ = std::make_unique<Encounter>(*dice_);
  campaign_ = std::make_unique<CampaignSession>(*dice_, *encounter_);
  campaign_->start(data_root_, campaign_relative);
  const std::string schema_root =
      (std::filesystem::path(data_root_).parent_path() / "schemas" / "v1").string();
  const std::string rules_path =
      (std::filesystem::path(data_root_).parent_path() / "examples" / "rules.yaml").string();
  catalog_ = load_creation_catalog(data_root_, schema_root, rules_path);
  finish_lobby_setup(max_players);
}

void HostSession::finish_lobby_setup(int max_players) {
  max_players_ = max_players > 0 ? max_players : encounter_->rules().max_players;
  if (max_players_ < 1) {
    max_players_ = 1;
  }
  if (max_players_ > kMaxPartySize) {
    max_players_ = kMaxPartySize;
  }
  reaction_timeout_ms_ = encounter_->rules().reaction_timeout_ms;
  disconnect_policy_ = encounter_->rules().disconnect_policy;
  slots_.assign(static_cast<std::size_t>(max_players_), Slot{});
  player_slots_.clear();
  for (int i = 0; i < max_players_; ++i) {
    slots_[static_cast<std::size_t>(i)].index = i;
  }
  phase_ = SessionPhase::Lobby;
  paused_ = false;
  pause_reason_.clear();
  tick_ = 0;
  reaction_elapsed_ms_ = 0.0f;
  reaction_owner_.clear();

  JoinResult host = join("Host");
  if (!host.ok) {
    throw Error(host.error);
  }
  host_player_id_ = host.player_id;
}

void HostSession::save_game(const std::string& path) const {
  if (!encounter_) {
    throw Error("session has not started");
  }
  if (campaign_) {
    campaign_->save_to_file(path);
    return;
  }
  save_campaign_file(capture_encounter_save(*encounter_, encounter_->encounter_id()), path);
}

void HostSession::load_game(const std::string& path) {
  if (!encounter_) {
    throw Error("session has not started");
  }
  if (campaign_) {
    campaign_->load_from_file(path);
    return;
  }
  apply_encounter_save(*encounter_, load_campaign_save_file(path));
}

JoinResult HostSession::join(const std::string& display_name, const std::string& rejoin_token) {
  JoinResult result;
  if (!encounter_) {
    result.error = "session has not started";
    return result;
  }
  if (!rejoin_token.empty()) {
    Slot* existing = find_token(rejoin_token);
    if (existing == nullptr) {
      result.error = "unknown rejoin token";
      return result;
    }
    existing->connected = true;
    existing->display_name = display_name.empty() ? existing->display_name : display_name;
    restore_slot_control(*existing);
    if (paused_ && disconnect_policy_ == "pause") {
      paused_ = false;
      pause_reason_.clear();
    }
    existing->has_snapshot = false;
    result.ok = true;
    result.player_id = existing->player_id;
    result.slot = existing->index;
    result.rejoin_token = existing->rejoin_token;
    result.rejoined = true;
    return result;
  }
  for (Slot& slot : slots_) {
    if (slot.occupied) {
      continue;
    }
    slot.occupied = true;
    slot.connected = true;
    slot.ready = false;
    slot.index = slot.index;
    slot.player_id = "player-" + std::to_string(slot.index + 1);
    slot.display_name = display_name.empty() ? slot.player_id : display_name;
    slot.rejoin_token = make_token(slot.index);
    slot.claimed.clear();
    slot.has_snapshot = false;
    player_slots_[slot.player_id] = slot.index;
    result.ok = true;
    result.player_id = slot.player_id;
    result.slot = slot.index;
    result.rejoin_token = slot.rejoin_token;
    return result;
  }
  result.error = "session is full";
  return result;
}

IntentResult HostSession::claim(const std::string& player_id, const std::string& actor_id) {
  Slot* slot = find_slot(player_id);
  if (slot == nullptr || !slot->connected) {
    return reject("unknown player");
  }
  Actor* actor = encounter_->find_actor(actor_id);
  if (actor == nullptr || actor->side != Side::Party) {
    return reject("can only claim a party character");
  }
  if (actor->control.kind == ControlKind::Player && actor->control.player_id != player_id) {
    const Slot* owner = find_slot(actor->control.player_id);
    if (owner != nullptr && owner->connected) {
      return reject("character is already claimed");
    }
  }
  Intent intent;
  intent.type = IntentType::ClaimControl;
  intent.actor_id = actor_id;
  intent.player_id = player_id;
  const IntentResult result = encounter_->submit(intent);
  if (result.ok) {
    refresh_claimed(*slot);
    slot->ready = false;
  }
  return result;
}

IntentResult HostSession::submit_character(const std::string& player_id, const std::string& actor_id,
                                           const std::string& draft_json) {
  Slot* slot = find_slot(player_id);
  if (slot == nullptr || !slot->connected) {
    return reject("unknown player");
  }
  if (phase_ != SessionPhase::Lobby) {
    return reject("characters can only be built in the lobby");
  }
  Actor* actor = encounter_->find_actor(actor_id);
  if (actor == nullptr || actor->side != Side::Party) {
    return reject("can only build a party character");
  }
  if (actor->control.kind != ControlKind::Player || actor->control.player_id != player_id) {
    return reject("player does not control that character");
  }
  try {
    CharacterSheet sheet;
    if (json_looks_like_sheet(draft_json)) {
      CreationResult checked = validate_sheet(sheet_from_json(draft_json), catalog_);
      if (!checked.ok) {
        std::string error = "invalid character";
        if (!checked.errors.empty()) {
          error = checked.errors.front();
        }
        return reject(error);
      }
      sheet = checked.sheet;
    } else {
      const CreationDraft draft = draft_from_json(draft_json);
      CreationResult built = build_character(draft, catalog_, dice_.get());
      if (!built.ok) {
        std::string error = "invalid character";
        if (!built.errors.empty()) {
          error = built.errors.front();
        }
        return reject(error);
      }
      sheet = built.sheet;
    }
    encounter_->replace_party_character(actor_id, character_from_sheet(sheet, catalog_));
    slot->ready = false;
    IntentResult result;
    result.ok = true;
    return result;
  } catch (const std::exception& ex) {
    return reject(ex.what());
  }
}

IntentResult HostSession::set_ready(const std::string& player_id, bool ready) {
  Slot* slot = find_slot(player_id);
  if (slot == nullptr || !slot->connected) {
    return reject("unknown player");
  }
  if (ready && slot->claimed.empty()) {
    refresh_claimed(*slot);
  }
  if (ready && slot->claimed.empty()) {
    return reject("claim a character before ready-up");
  }
  slot->ready = ready;
  try_start_play();
  IntentResult result;
  result.ok = true;
  return result;
}

bool HostSession::try_start_play() {
  if (phase_ == SessionPhase::Playing) {
    return true;
  }
  int connected = 0;
  for (const Slot& slot : slots_) {
    if (!slot.occupied || !slot.connected) {
      continue;
    }
    ++connected;
    if (!slot.ready || slot.claimed.empty()) {
      return false;
    }
  }
  if (connected < 1) {
    return false;
  }
  phase_ = SessionPhase::Playing;
  std::vector<std::string> party_ids;
  for (const Actor& actor : encounter_->actors()) {
    if (actor.side == Side::Party) {
      party_ids.push_back(actor.id);
    }
  }
  for (const std::string& id : party_ids) {
    Actor* actor = encounter_->find_actor(id);
    if (actor != nullptr && actor->control.kind != ControlKind::Player) {
      actor->control = ai_owner();
    }
  }
  return true;
}

IntentResult HostSession::submit_intent(const std::string& player_id, Intent intent) {
  if (paused_) {
    return reject("session is paused");
  }
  if (phase_ != SessionPhase::Playing && intent.type != IntentType::ClaimControl) {
    return reject("session is still in the lobby");
  }
  Slot* slot = find_slot(player_id);
  if (slot == nullptr || !slot->connected) {
    return reject("unknown player");
  }
  intent.player_id = player_id;
  const IntentResult allowed = validate_intent(player_id, intent);
  if (!allowed.ok) {
    return allowed;
  }
  std::vector<std::string> connected;
  for (const Slot& other : slots_) {
    if (other.occupied && other.connected) {
      connected.push_back(other.player_id);
    }
  }
  encounter_->set_connected_players(connected, host_player_id_);
  if (campaign_) {
    return campaign_->submit(intent);
  }
  return encounter_->submit(intent);
}

void HostSession::set_disconnect_policy(const std::string& policy) {
  if (policy != "ai" && policy != "pause") {
    throw Error("disconnect_policy must be \"ai\" or \"pause\"");
  }
  disconnect_policy_ = policy;
}

void HostSession::disconnect(const std::string& player_id) {
  Slot* slot = find_slot(player_id);
  if (slot == nullptr) {
    return;
  }
  slot->connected = false;
  slot->ready = false;
  if (encounter_ && encounter_->rest().active) {
    Intent cancel;
    cancel.type = IntentType::RestDecline;
    cancel.actor_id = slot->claimed.empty() ? encounter_->leader_id() : slot->claimed.front();
    cancel.player_id = player_id;
    if (!cancel.actor_id.empty()) {
      encounter_->submit(cancel);
    }
  }
  apply_disconnect_policy(*slot);
}

void HostSession::tick(float seconds) {
  if (!encounter_ || phase_ != SessionPhase::Playing) {
    return;
  }
  ++tick_;
  if (paused_) {
    return;
  }
  maybe_timeout_reaction(seconds);
  if (encounter_->pending_reaction().active) {
    queue_views();
    return;
  }
  if (encounter_->mode() == PlayMode::Exploration || encounter_->combat_active()) {
    if (campaign_) {
      campaign_->advance_exploration(seconds);
    } else {
      encounter_->advance_exploration(seconds);
    }
  }
  run_host_ai();
  queue_views();
}

ViewState HostSession::snapshot_for(const std::string& player_id) const {
  ViewState view;
  if (!encounter_) {
    return view;
  }
  view.tick = tick_;
  view.playing = phase_ == SessionPhase::Playing;
  view.paused = paused_;
  view.pause_reason = pause_reason_;
  view.mode = play_mode_name(encounter_->mode());
  view.round = encounter_->round();
  const Actor* current = encounter_->current_actor();
  view.current = current ? current->id : std::string();
  view.current_side =
      current ? (current->side == Side::Party ? "party"
                                              : (current->side == Side::Neutral ? "npc" : "enemy"))
              : std::string();
  view.finished = encounter_->finished();
  view.winner = encounter_->winner();
  view.width = encounter_->map().width;
  view.height = encounter_->map().height;
  view.leader = encounter_->leader_id();
  view.join_radius_feet = encounter_->join_radius_feet();
  view.combat_active = encounter_->combat_active();
  view.encounter_id = encounter_->encounter_id();
  view.map_scene = encounter_->map_scene();
  view.xp_share = encounter_->pending_xp_share();
  view.xp_ready = encounter_->xp_ready();
  const WorldPos zone = encounter_->combat_zone_center();
  view.zone_x_feet = zone.x;
  view.zone_y_feet = zone.y;
  const PendingReaction& pending = encounter_->pending_reaction();
  const Actor* reactor = pending.active ? encounter_->find_actor(pending.reactor_id) : nullptr;
  const bool owns_reaction =
      reactor != nullptr && reactor->control.kind == ControlKind::Player &&
      reactor->control.player_id == player_id;
  view.pending_reaction = pending.active && owns_reaction;
  if (view.pending_reaction) {
    view.reactor = pending.reactor_id;
    view.reaction_kind = pending.kind;
    view.reaction_trigger = pending.trigger_id;
    view.reaction_attack = pending.attack_name;
    view.reaction_timeout_ms = reaction_timeout_ms_;
  }
  view.turn_order = encounter_->turn_order();
  for (const Actor& actor : encounter_->actors()) {
    if ((actor.side == Side::Enemy || actor.side == Side::Neutral) &&
        !encounter_->player_can_see_actor(player_id, actor)) {
      continue;
    }
    if (actor.side == Side::Party && !encounter_->shared_party_vision() &&
        !encounter_->player_can_see_actor(player_id, actor) &&
        encounter_->vision_owner_of(actor) != player_id) {
      continue;
    }
    view.actors.push_back(view_actor(actor, player_id));
  }
  for (int y = 0; y < encounter_->map().height; ++y) {
    for (int x = 0; x < encounter_->map().width; ++x) {
      const GridPos pos{x, y};
      ViewFogCell cell;
      cell.x = x;
      cell.y = y;
      cell.state = fog_name(encounter_->player_fog_at(player_id, pos));
      view.fog.push_back(cell);
      if (encounter_->map().is_blocked(pos)) {
        view.blocked.push_back(ViewCell{x, y});
      }
      if (encounter_->map().is_difficult(pos)) {
        view.difficult.push_back(ViewCell{x, y});
      }
    }
  }
  for (const LightSource& light : encounter_->lights()) {
    ViewLight view_light;
    view_light.id = light.id;
    view_light.kind = light.kind;
    view_light.x_feet = light.position.x;
    view_light.y_feet = light.position.y;
    view_light.bright_feet = light.bright_feet;
    view_light.dim_feet = light.dim_feet;
    view.lights.push_back(view_light);
  }
  for (const CombatLogLine& line : encounter_->combat_log()) {
    if (log_visible_to(player_id, line.text)) {
      view.log.push_back(line.text);
    }
  }
  for (const RollLogEntry& entry : dice_->log()) {
    ViewDice roll;
    roll.sequence = entry.sequence;
    roll.notation = entry.notation;
    roll.total = entry.total;
    roll.faces = entry.dice;
    roll.dropped = entry.dropped;
    roll.modifier = entry.modifier;
    roll.sides = entry.sides;
    roll.group = entry.group;
    roll.mode = entry.mode == RollMode::Advantage
                    ? "advantage"
                    : (entry.mode == RollMode::Disadvantage ? "disadvantage" : "normal");
    roll.actor_id = entry.actor_id;
    roll.label = entry.label;
    roll.outcome = entry.outcome;
    roll.damage_type = entry.damage_type;
    roll.mitigation = entry.mitigation;
    view.dice.push_back(std::move(roll));
  }
  for (const GameplayEvent& event : encounter_->gameplay_events()) {
    ViewGameplayEvent shown;
    shown.sequence = event.sequence;
    shown.key = event.key;
    shown.source_id = event.source_id;
    shown.target_id = event.target_id;
    shown.weapon = event.weapon;
    shown.damage_type = event.damage_type;
    shown.spell_school = event.spell_school;
    shown.x_feet = event.x_feet;
    shown.y_feet = event.y_feet;
    view.gameplay_events.push_back(std::move(shown));
  }
  for (const SpellEvent& event : encounter_->spell_events()) {
    ViewSpellEvent shown;
    shown.sequence = event.sequence;
    shown.kind = event.kind;
    shown.caster_id = event.caster_id;
    shown.spell_id = event.spell_id;
    shown.school = event.school;
    shown.level = event.level;
    shown.target_ids = event.target_ids;
    shown.point_x = event.point_x;
    shown.point_y = event.point_y;
    shown.has_point = event.has_point;
    shown.area = event.area;
    shown.area_size_feet = event.area_size_feet;
    for (const GridPos& cell : event.cells) {
      shown.cells.push_back(ViewCell{cell.x, cell.y});
    }
    shown.target_id = event.target_id;
    shown.outcome = event.outcome;
    shown.damage_type = event.damage_type;
    shown.amount = event.amount;
    shown.linger_id = event.linger_id;
    shown.linger = event.linger;
    shown.concentration = event.concentration;
    view.spell_events.push_back(std::move(shown));
  }
  for (const LingerZone& zone : encounter_->linger_zones()) {
    ViewLingerZone shown;
    shown.id = zone.id;
    shown.caster_id = zone.caster_id;
    shown.spell_id = zone.spell_id;
    shown.school = zone.school;
    shown.preset = zone.preset;
    shown.area = zone.area;
    shown.area_size_feet = zone.area_size_feet;
    shown.origin_x = zone.origin.x;
    shown.origin_y = zone.origin.y;
    shown.follow_caster = zone.follow_caster;
    shown.concentration = zone.concentration;
    shown.rounds_remaining = zone.rounds_remaining;
    for (const GridPos& cell : zone.cells) {
      shown.cells.push_back(ViewCell{cell.x, cell.y});
    }
    view.linger_zones.push_back(std::move(shown));
  }
  view.lobby = lobby();
  const DialogueView& dialogue = encounter_->dialogue();
  view.dialogue.active = dialogue.active;
  view.dialogue.npc_id = dialogue.npc_id;
  view.dialogue.npc_name = dialogue.npc_name;
  view.dialogue.speaker = dialogue.speaker;
  view.dialogue.text = dialogue.text;
  view.dialogue.node_id = dialogue.node_id;
  view.dialogue.initiator_player_id = dialogue.initiator_player_id;
  view.dialogue.initiator_actor_id = dialogue.initiator_actor_id;
  view.dialogue.last_check = dialogue.last_check;
  view.dialogue.can_choose =
      dialogue.active && (dialogue.initiator_player_id.empty() ||
                          dialogue.initiator_player_id == player_id);
  for (const DialogueViewResponse& response : dialogue.responses) {
    ViewDialogueResponse shown;
    shown.id = response.id;
    shown.text = response.text;
    shown.has_check = response.has_check;
    shown.skill = response.skill;
    shown.dc = response.dc;
    view.dialogue.responses.push_back(std::move(shown));
  }
  for (const auto& entry : encounter_->narrative().quests) {
    ViewQuest quest;
    quest.id = entry.second.quest_id;
    quest.status = entry.second.status;
    quest.stage = entry.second.stage_id;
    const auto defs = encounter_->quests();
    auto found = defs.find(entry.second.quest_id);
    if (found != defs.end()) {
      quest.name = found->second.name;
      for (const QuestStage& stage : found->second.stages) {
        if (stage.id == entry.second.stage_id) {
          quest.description = stage.description;
          for (const QuestObjective& objective : stage.objectives) {
            ViewQuestObjective shown;
            shown.id = objective.id;
            shown.kind = objective.kind;
            shown.text = objective.text;
            shown.count = objective.count;
            auto have = entry.second.objectives.find(objective.id);
            shown.have = have == entry.second.objectives.end() ? 0 : have->second;
            quest.objectives.push_back(std::move(shown));
          }
        }
      }
    }
    view.quests.push_back(std::move(quest));
  }
  for (const TrapRuntime& trap : encounter_->traps()) {
    if (!trap.detected && !trap.triggered) {
      continue;
    }
    ViewTrap shown;
    shown.id = trap.def.id;
    shown.name = trap.def.name;
    if (!trap.def.cells.empty()) {
      shown.x = trap.def.cells.front().first;
      shown.y = trap.def.cells.front().second;
    }
    shown.detected = trap.detected;
    shown.disarmed = trap.disarmed;
    shown.triggered = trap.triggered;
    shown.scene_node = trap.def.scene_node;
    view.traps.push_back(std::move(shown));
  }
  if (campaign_) {
    view.current_room = campaign_->current_room();
    view.ending_complete = campaign_->ending_complete();
    view.ending_title = campaign_->ending_complete() ? campaign_->ending_title()
                                                    : campaign_->ending().title;
    view.ending_epilogue = campaign_->ending_complete() ? campaign_->ending_epilogue()
                                                       : campaign_->ending().epilogue;
    view.ending_outcome = campaign_->ending_outcome();
    view.revealed_doors = campaign_->revealed_hidden_doors();
  }
  for (const AreaDoorRuntime& door : encounter_->area_doors()) {
    ViewAreaDoor shown;
    shown.id = door.def.id;
    shown.name = door.def.name;
    shown.closed = door.closed;
    shown.locked = door.locked;
    shown.revealed = door.revealed;
    for (const auto& cell : door.def.cells) {
      shown.cells.push_back(ViewCell{cell.first, cell.second});
    }
    for (const auto& cell : door.def.area) {
      shown.area.push_back(ViewCell{cell.first, cell.second});
      if (!door.revealed && door.closed) {
        view.hidden_area_cells.push_back(ViewCell{cell.first, cell.second});
      }
    }
    view.area_doors.push_back(std::move(shown));
  }
  const ImmersionDef immersion =
      campaign_ ? campaign_->current_immersion() : encounter_->immersion();
  view.immersion_ambient = immersion.ambient;
  view.immersion_music = immersion.music;
  view.immersion_read_aloud = immersion.read_aloud;
  view.immersion_camera_enabled = immersion.camera.enabled;
  view.immersion_camera_pan = immersion.camera.pan;
  view.immersion_camera_duration = immersion.camera.duration;
  view.immersion_camera_skippable = immersion.camera.skippable;
  view.immersion_ambient_color = immersion.lighting.ambient_color;
  view.immersion_ambient_energy = immersion.lighting.ambient_energy;
  view.immersion_fog_enabled = immersion.lighting.fog_enabled;
  view.immersion_fog_color = immersion.lighting.fog_color;
  view.immersion_fog_density = immersion.lighting.fog_density;
  view.immersion_volumetric = immersion.lighting.volumetric;
  view.immersion_volumetric_density = immersion.lighting.volumetric_density;
  const ShopView& shop = encounter_->shop();
  view.shop_active = shop.active;
  view.shop_id = shop.shop_id;
  view.shop_name = shop.name;
  view.shop_buyer_id = shop.buyer_id;
  for (const ShopViewItem& item : shop.stock) {
    ViewShopItem shown;
    shown.item_id = item.item_id;
    shown.name = item.name;
    shown.remaining = item.remaining;
    shown.infinite = item.infinite;
    shown.price_copper = item.price_copper;
    shown.price_text = item.price_text;
    view.shop_stock.push_back(std::move(shown));
  }
  const RestState& rest = encounter_->rest();
  view.rest_active = rest.active;
  view.rest_phase = rest.phase;
  view.rest_kind = rest.kind;
  view.rest_proposer = rest.proposer_id;
  view.rest_permission = encounter_->rest_permission();
  view.hours_since_long_rest = encounter_->hours_since_long_rest();
  view.rest_event = rest.last_event;
  view.rest_event_seq = rest.event_seq;
  for (const auto& ready : rest.ready) {
    if (ready.second) {
      view.rest_ready_players.push_back(ready.first);
    }
  }
  for (const Slot& slot : slots_) {
    if (!slot.occupied || !slot.connected) {
      continue;
    }
    auto found = rest.ready.find(slot.player_id);
    if (found == rest.ready.end() || !found->second) {
      view.rest_waiting_players.push_back(slot.player_id);
    }
  }
  for (const Actor& member : encounter_->party_members()) {
    RestHitDiceChoice row;
    row.actor_id = member.id;
    row.remaining = member.hit_dice_remaining;
    auto found = rest.hit_dice.find(member.id);
    row.submitted = found != rest.hit_dice.end();
    row.chosen = row.submitted ? found->second : 0;
    view.rest_hit_dice.push_back(std::move(row));
  }
  return view;
}

ViewState HostSession::delta_for(const std::string& player_id) {
  ViewState full = snapshot_for(player_id);
  Slot* slot = find_slot(player_id);
  if (slot == nullptr || !slot->has_snapshot) {
    if (slot != nullptr) {
      slot->last_sent = full;
      slot->has_snapshot = true;
    }
    return full;
  }
  ViewState delta = full;
  if (slot->last_sent.log.size() <= full.log.size()) {
    delta.log.assign(full.log.begin() + static_cast<std::ptrdiff_t>(slot->last_sent.log.size()),
                     full.log.end());
  }
  if (slot->last_sent.dice.size() <= full.dice.size()) {
    delta.dice.assign(full.dice.begin() + static_cast<std::ptrdiff_t>(slot->last_sent.dice.size()),
                      full.dice.end());
  }
  slot->last_sent = full;
  return delta;
}

LobbyMsg HostSession::lobby() const {
  LobbyMsg lobby;
  lobby.playing = phase_ == SessionPhase::Playing;
  lobby.paused = paused_;
  for (const Slot& slot : slots_) {
    LobbySlot view;
    view.slot = slot.index;
    view.player_id = slot.player_id;
    view.display_name = slot.display_name;
    view.connected = slot.connected;
    view.ready = slot.ready;
    view.claimed = slot.claimed;
    lobby.slots.push_back(std::move(view));
  }
  return lobby;
}

std::vector<NetMessage> HostSession::drain_outbox(const std::string& player_id) {
  Slot* slot = find_slot(player_id);
  if (slot == nullptr) {
    return {};
  }
  std::vector<NetMessage> out = std::move(slot->outbox);
  slot->outbox.clear();
  return out;
}

NetMessage HostSession::handle_client_message(const std::string& player_id,
                                              const NetMessage& incoming) {
  NetMessage reply;
  if (incoming.type == MsgType::Claim) {
    const IntentResult result = claim(player_id, incoming.claim.actor_id);
    reply.type = MsgType::IntentAck;
    reply.ack.ok = result.ok;
    reply.ack.error = result.error;
    return reply;
  }
  if (incoming.type == MsgType::SubmitCharacter) {
    const IntentResult result = submit_character(player_id, incoming.submit_character.actor_id,
                                                 incoming.submit_character.draft_json);
    reply.type = MsgType::IntentAck;
    reply.ack.ok = result.ok;
    reply.ack.error = result.error;
    return reply;
  }
  if (incoming.type == MsgType::Ready) {
    const IntentResult result = set_ready(player_id, incoming.ready.ready);
    reply.type = MsgType::IntentAck;
    reply.ack.ok = result.ok;
    reply.ack.error = result.error;
    return reply;
  }
  if (incoming.type == MsgType::Intent) {
    const IntentResult result = submit_intent(player_id, incoming.intent);
    reply.type = MsgType::IntentAck;
    reply.ack.ok = result.ok;
    reply.ack.error = result.error;
    return reply;
  }
  reply.type = MsgType::Error;
  reply.error.message = "unsupported client message";
  return reply;
}

std::vector<std::uint8_t> HostSession::encode_snapshot_message(
    const std::string& player_id) const {
  NetMessage message;
  message.type = MsgType::Snapshot;
  message.snapshot = snapshot_for(player_id);
  return encode_message(message);
}

HostSession::Slot* HostSession::find_slot(const std::string& player_id) {
  const auto found = player_slots_.find(player_id);
  if (found == player_slots_.end()) {
    return nullptr;
  }
  return &slots_[static_cast<std::size_t>(found->second)];
}

const HostSession::Slot* HostSession::find_slot(const std::string& player_id) const {
  const auto found = player_slots_.find(player_id);
  if (found == player_slots_.end()) {
    return nullptr;
  }
  return &slots_[static_cast<std::size_t>(found->second)];
}

HostSession::Slot* HostSession::find_token(const std::string& token) {
  for (Slot& slot : slots_) {
    if (slot.occupied && slot.rejoin_token == token) {
      return &slot;
    }
  }
  return nullptr;
}

std::string HostSession::make_token(int slot) const {
  return "hx-" + std::to_string(seed_) + "-" + std::to_string(slot) + "-" +
         std::to_string(seed_ * 1103515245u + static_cast<std::uint64_t>(slot) + 12345u);
}

IntentResult HostSession::reject(const std::string& error) const {
  IntentResult result;
  result.ok = false;
  result.error = error;
  return result;
}

IntentResult HostSession::validate_intent(const std::string& player_id,
                                          const Intent& intent) const {
  if (intent.type == IntentType::React || intent.type == IntentType::DeclineReaction) {
    const PendingReaction& pending = encounter_->pending_reaction();
    if (!pending.active) {
      return reject("no reaction is pending");
    }
    if (!intent.actor_id.empty() && intent.actor_id != pending.reactor_id) {
      return reject("that actor is not the pending reactor");
    }
    const Actor* reactor = encounter_->find_actor(pending.reactor_id);
    if (reactor == nullptr || reactor->control.kind != ControlKind::Player ||
        reactor->control.player_id != player_id) {
      return reject("only the owning player can answer this reaction");
    }
    IntentResult ok;
    ok.ok = true;
    return ok;
  }

  const Actor* actor = encounter_->find_actor(intent.actor_id);
  if (actor == nullptr) {
    return reject("unknown actor");
  }
  if (actor->control.kind != ControlKind::Player || actor->control.player_id != player_id) {
    return reject("player does not control that character");
  }
  if (intent.type == IntentType::ChooseDialogue || intent.type == IntentType::EndDialogue) {
    const DialogueView& dialogue = encounter_->dialogue();
    if (!dialogue.active) {
      return reject("no conversation is open");
    }
    if (!dialogue.initiator_player_id.empty() && dialogue.initiator_player_id != player_id) {
      return reject("only the initiating player can choose");
    }
  }
  if (intent.type == IntentType::LegendaryAction) {
    if (!encounter_->legendary_window_open()) {
      return reject("legendary actions can only be used at the end of another creature's turn");
    }
    if (actor->id == encounter_->legendary_window_ended_id()) {
      return reject("a creature cannot take a legendary action at the end of its own turn");
    }
    IntentResult ok;
    ok.ok = true;
    return ok;
  }
  if (encounter_->legendary_window_open()) {
    return reject("legendary actions resolve at the end of another creature's turn");
  }
  if (encounter_->mode() == PlayMode::Combat && actor->in_combat &&
      intent.type != IntentType::ExploreMove) {
    const Actor* current = encounter_->current_actor();
    if (current == nullptr || current->id != actor->id) {
      return reject("it is not this actor's turn");
    }
  }
  IntentResult ok;
  ok.ok = true;
  return ok;
}

void HostSession::apply_disconnect_policy(Slot& slot) {
  refresh_claimed(slot);
  if (disconnect_policy_ == "pause") {
    paused_ = true;
    pause_reason_ = slot.player_id + " disconnected";
    return;
  }
  for (const std::string& actor_id : slot.claimed) {
    encounter_->assign_control_ai(actor_id);
  }
}

void HostSession::restore_slot_control(Slot& slot) {
  for (const std::string& actor_id : slot.claimed) {
    encounter_->restore_player_control(actor_id, slot.player_id);
  }
}

void HostSession::run_host_ai() {
  if (!encounter_->combat_active() || encounter_->pending_reaction().active) {
    return;
  }
  int guard = 0;
  while (guard < 12 && encounter_->combat_active() &&
         !encounter_->pending_reaction().active) {
    const Actor* current = encounter_->current_actor();
    if (current == nullptr) {
      break;
    }
    if (current->side == Side::Enemy) {
      const bool ran = campaign_ ? campaign_->run_ai_if_needed() : encounter_->run_ai_if_needed();
      if (!ran) {
        break;
      }
      ++guard;
      continue;
    }
    if (current->control.kind == ControlKind::Ai) {
      Intent end;
      end.type = IntentType::EndTurn;
      end.actor_id = current->id;
      if (campaign_) {
        campaign_->submit(end);
      } else {
        encounter_->submit(end);
      }
      ++guard;
      continue;
    }
    break;
  }
}

void HostSession::maybe_timeout_reaction(float seconds) {
  const PendingReaction& pending = encounter_->pending_reaction();
  if (!pending.active) {
    reaction_elapsed_ms_ = 0.0f;
    reaction_owner_.clear();
    return;
  }
  const Actor* reactor = encounter_->find_actor(pending.reactor_id);
  std::string owner;
  if (reactor != nullptr && reactor->control.kind == ControlKind::Player) {
    owner = reactor->control.player_id;
  }
  if (owner != reaction_owner_) {
    reaction_owner_ = owner;
    reaction_elapsed_ms_ = 0.0f;
  }
  if (owner.empty()) {
    Intent decline;
    decline.type = IntentType::DeclineReaction;
    decline.actor_id = pending.reactor_id;
    encounter_->submit(decline);
    reaction_elapsed_ms_ = 0.0f;
    return;
  }
  const Slot* slot = find_slot(owner);
  if (slot == nullptr || !slot->connected) {
    Intent decline;
    decline.type = IntentType::DeclineReaction;
    decline.actor_id = pending.reactor_id;
    encounter_->submit(decline);
    return;
  }
  reaction_elapsed_ms_ += seconds * 1000.0f;
  if (reaction_timeout_ms_ > 0 && reaction_elapsed_ms_ >= static_cast<float>(reaction_timeout_ms_)) {
    Intent decline;
    decline.type = IntentType::DeclineReaction;
    decline.actor_id = pending.reactor_id;
    decline.player_id = owner;
    encounter_->submit(decline);
    reaction_elapsed_ms_ = 0.0f;
  }
}

void HostSession::queue_views() {
  for (Slot& slot : slots_) {
    if (!slot.occupied || !slot.connected) {
      continue;
    }
    NetMessage message;
    if (!slot.has_snapshot) {
      message.type = MsgType::Snapshot;
      message.snapshot = snapshot_for(slot.player_id);
      slot.last_sent = message.snapshot;
      slot.has_snapshot = true;
    } else {
      message.type = MsgType::Delta;
      message.delta = delta_for(slot.player_id);
    }
    slot.outbox.push_back(std::move(message));
  }
}

ViewActor HostSession::view_actor(const Actor& actor, const std::string& player_id) const {
  ViewActor view;
  view.id = actor.id;
  view.name = actor.name;
  view.side = actor.side == Side::Party ? "party" : (actor.side == Side::Neutral ? "npc" : "enemy");
  view.hp = actor.hp;
  view.max_hp = actor.max_hp;
  view.ac = actor.armor_class;
  view.x = actor.position.x;
  view.y = actor.position.y;
  view.world_x_feet = actor.world.x;
  view.world_y_feet = actor.world.y;
  view.in_combat = actor.in_combat;
  view.visible = actor.side == Side::Party
                     ? encounter_->player_can_see_actor(player_id, actor) ||
                           encounter_->vision_owner_of(actor) == player_id
                     : encounter_->player_can_see_actor(player_id, actor);
  view.hidden = actor.hidden;
  view.control = control_kind_name(actor.control.kind);
  view.player_id = actor.control.player_id;
  view.follow = actor.follow_target_id;
  view.speed = actor.speed;
  view.movement = actor.movement_remaining;
  view.action = actor.action_available;
  view.bonus = actor.bonus_available;
  view.reaction = actor.reaction_available;
  view.conscious = actor.conscious();
  view.alive = actor.alive();
  view.prone = has_condition(actor.conditions, Condition::Prone);
  for (Condition condition : actor.conditions) {
    view.conditions.push_back(condition_name(condition));
  }
  for (const WeaponAttack& attack : actor.attacks) {
    view.attacks.push_back(attack.name);
  }
  view.spells = actor.spellcasting.spells;
  view.features = actor.features;
  view.class_name = actor.class_name;
  view.darkvision = actor.darkvision_feet;
  view.model = actor.model;
  view.portrait = actor.portrait;
  view.temp_hp = actor.temp_hp;
  view.model_scale = actor.model_scale;
  view.model_width = actor.model_width;
  view.model_tint = actor.model_tint;
  view.model_keep = actor.model_keep;
  view.ambient = actor.ambient;
  view.pose = actor.pose;
  view.facing = actor.facing_yaw;
  view.legendary_remaining = actor.legendary_remaining;
  view.legendary_max = actor.legendary_max;
  view.copper = actor.copper;
  view.xp = actor.xp;
  view.level = actor.level;
  view.can_level_up = actor.level < 20 && actor.xp >= xp_for_level(actor.level + 1);
  return view;
}

bool HostSession::log_visible_to(const std::string& player_id, const std::string& line) const {
  for (const Actor& actor : encounter_->actors()) {
    if (actor.side != Side::Enemy) {
      continue;
    }
    if (encounter_->player_can_see_actor(player_id, actor)) {
      continue;
    }
    if (line.find(actor.name) != std::string::npos ||
        line.find(actor.id) != std::string::npos) {
      return false;
    }
  }
  return true;
}

void HostSession::refresh_claimed(Slot& slot) {
  slot.claimed.clear();
  for (const Actor& actor : encounter_->actors()) {
    if (actor.control.kind == ControlKind::Player && actor.control.player_id == slot.player_id) {
      slot.claimed.push_back(actor.id);
    }
  }
}

void ClientReplica::apply_snapshot(const ViewState& snapshot) {
  view_ = snapshot;
  has_snapshot_ = true;
}

void ClientReplica::apply_delta(const ViewState& delta) {
  if (!has_snapshot_) {
    apply_snapshot(delta);
    return;
  }
  ViewState next = delta;
  next.log = view_.log;
  next.log.insert(next.log.end(), delta.log.begin(), delta.log.end());
  next.dice = view_.dice;
  next.dice.insert(next.dice.end(), delta.dice.begin(), delta.dice.end());
  view_ = std::move(next);
}

}  // namespace hexcore

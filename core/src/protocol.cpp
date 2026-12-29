// SPDX-License-Identifier: Apache-2.0
#include "hexcore/protocol.hpp"

#include "hexcore/error.hpp"

#include <cstring>
#include <string>

namespace hexcore {
namespace {

class Writer {
 public:
  void u8(std::uint8_t value) { bytes_.push_back(value); }
  void u16(std::uint16_t value) {
    u8(static_cast<std::uint8_t>(value & 0xff));
    u8(static_cast<std::uint8_t>((value >> 8) & 0xff));
  }
  void u32(std::uint32_t value) {
    u16(static_cast<std::uint16_t>(value & 0xffff));
    u16(static_cast<std::uint16_t>((value >> 16) & 0xffff));
  }
  void u64(std::uint64_t value) {
    u32(static_cast<std::uint32_t>(value & 0xffffffffu));
    u32(static_cast<std::uint32_t>(value >> 32));
  }
  void i32(int value) { u32(static_cast<std::uint32_t>(value)); }
  void f32(float value) {
    std::uint32_t bits = 0;
    static_assert(sizeof(float) == 4, "float must be 32-bit");
    std::memcpy(&bits, &value, 4);
    u32(bits);
  }
  void boolean(bool value) { u8(value ? 1 : 0); }
  void str(const std::string& value) {
    if (value.size() > 65535) {
      throw Error("protocol string too long");
    }
    u16(static_cast<std::uint16_t>(value.size()));
    bytes_.insert(bytes_.end(), value.begin(), value.end());
  }
  const std::vector<std::uint8_t>& bytes() const { return bytes_; }

 private:
  std::vector<std::uint8_t> bytes_;
};

class Reader {
 public:
  explicit Reader(const std::vector<std::uint8_t>& bytes) : bytes_(bytes) {}

  std::uint8_t u8() {
    need(1);
    return bytes_[index_++];
  }
  std::uint16_t u16() {
    const std::uint16_t lo = u8();
    const std::uint16_t hi = u8();
    return static_cast<std::uint16_t>(lo | (hi << 8));
  }
  std::uint32_t u32() {
    const std::uint32_t lo = u16();
    const std::uint32_t hi = u16();
    return lo | (hi << 16);
  }
  std::uint64_t u64() {
    const std::uint64_t lo = u32();
    const std::uint64_t hi = u32();
    return lo | (hi << 32);
  }
  int i32() { return static_cast<int>(u32()); }
  float f32() {
    const std::uint32_t bits = u32();
    float value = 0.0f;
    std::memcpy(&value, &bits, 4);
    return value;
  }
  bool boolean() { return u8() != 0; }
  std::string str() {
    const std::uint16_t length = u16();
    need(length);
    std::string out(reinterpret_cast<const char*>(bytes_.data() + index_), length);
    index_ += length;
    return out;
  }
  bool done() const { return index_ == bytes_.size(); }

 private:
  void need(std::size_t count) const {
    if (index_ + count > bytes_.size()) {
      throw Error("truncated protocol message");
    }
  }

  const std::vector<std::uint8_t>& bytes_;
  std::size_t index_ = 0;
};

void write_intent(Writer& out, const Intent& intent) {
  out.str(intent_type_name(intent.type));
  out.str(intent.actor_id);
  out.str(intent.target_id);
  out.str(intent.action_id);
  out.str(intent.player_id);
  out.i32(intent.destination.x);
  out.i32(intent.destination.y);
  out.i32(intent.aim.x);
  out.i32(intent.aim.y);
  out.f32(intent.dest_x_feet);
  out.f32(intent.dest_y_feet);
  out.boolean(intent.world_destination);
  out.u16(static_cast<std::uint16_t>(intent.missile_targets.size()));
  for (const std::string& id : intent.missile_targets) {
    out.str(id);
  }
  out.u16(static_cast<std::uint16_t>(intent.bless_targets.size()));
  for (const std::string& id : intent.bless_targets) {
    out.str(id);
  }
  out.i32(intent.slot_level);
  out.boolean(intent.ritual);
  out.i32(intent.hit_dice);
  out.str(intent.item_instance);
  out.str(intent.slot);
  out.i32(intent.quantity);
  out.i32(intent.copper);
}

Intent read_intent(Reader& in) {
  Intent intent;
  intent.type = parse_intent_type(in.str());
  intent.actor_id = in.str();
  intent.target_id = in.str();
  intent.action_id = in.str();
  intent.player_id = in.str();
  intent.destination = GridPos{in.i32(), in.i32()};
  intent.aim = GridPos{in.i32(), in.i32()};
  intent.dest_x_feet = in.f32();
  intent.dest_y_feet = in.f32();
  intent.world_destination = in.boolean();
  const std::uint16_t missiles = in.u16();
  for (std::uint16_t i = 0; i < missiles; ++i) {
    intent.missile_targets.push_back(in.str());
  }
  const std::uint16_t bless = in.u16();
  for (std::uint16_t i = 0; i < bless; ++i) {
    intent.bless_targets.push_back(in.str());
  }
  intent.slot_level = in.i32();
  intent.ritual = in.boolean();
  intent.hit_dice = in.i32();
  intent.item_instance = in.str();
  intent.slot = in.str();
  intent.quantity = in.i32();
  intent.copper = in.i32();
  return intent;
}

void write_lobby(Writer& out, const LobbyMsg& lobby) {
  out.boolean(lobby.playing);
  out.boolean(lobby.paused);
  out.u16(static_cast<std::uint16_t>(lobby.slots.size()));
  for (const LobbySlot& slot : lobby.slots) {
    out.i32(slot.slot);
    out.str(slot.player_id);
    out.str(slot.display_name);
    out.boolean(slot.connected);
    out.boolean(slot.ready);
    out.u16(static_cast<std::uint16_t>(slot.claimed.size()));
    for (const std::string& id : slot.claimed) {
      out.str(id);
    }
  }
}

LobbyMsg read_lobby(Reader& in) {
  LobbyMsg lobby;
  lobby.playing = in.boolean();
  lobby.paused = in.boolean();
  const std::uint16_t count = in.u16();
  for (std::uint16_t i = 0; i < count; ++i) {
    LobbySlot slot;
    slot.slot = in.i32();
    slot.player_id = in.str();
    slot.display_name = in.str();
    slot.connected = in.boolean();
    slot.ready = in.boolean();
    const std::uint16_t claimed = in.u16();
    for (std::uint16_t c = 0; c < claimed; ++c) {
      slot.claimed.push_back(in.str());
    }
    lobby.slots.push_back(std::move(slot));
  }
  return lobby;
}

void write_actor(Writer& out, const ViewActor& actor) {
  out.str(actor.id);
  out.str(actor.name);
  out.str(actor.side);
  out.i32(actor.hp);
  out.i32(actor.max_hp);
  out.i32(actor.ac);
  out.i32(actor.x);
  out.i32(actor.y);
  out.f32(actor.world_x_feet);
  out.f32(actor.world_y_feet);
  out.boolean(actor.in_combat);
  out.boolean(actor.visible);
  out.boolean(actor.hidden);
  out.str(actor.control);
  out.str(actor.player_id);
  out.str(actor.follow);
  out.i32(actor.speed);
  out.i32(actor.movement);
  out.boolean(actor.action);
  out.boolean(actor.bonus);
  out.boolean(actor.reaction);
  out.boolean(actor.conscious);
  out.boolean(actor.alive);
  out.boolean(actor.prone);
  out.u16(static_cast<std::uint16_t>(actor.conditions.size()));
  for (const std::string& condition : actor.conditions) {
    out.str(condition);
  }
  out.u16(static_cast<std::uint16_t>(actor.attacks.size()));
  for (const std::string& attack : actor.attacks) {
    out.str(attack);
  }
  out.u16(static_cast<std::uint16_t>(actor.spells.size()));
  for (const std::string& spell : actor.spells) {
    out.str(spell);
  }
  out.u16(static_cast<std::uint16_t>(actor.features.size()));
  for (const std::string& feature : actor.features) {
    out.str(feature);
  }
  out.str(actor.class_name);
  out.i32(actor.darkvision);
  out.str(actor.model);
  out.str(actor.portrait);
  out.i32(actor.temp_hp);
  out.f32(actor.model_scale);
  out.f32(actor.model_width);
  out.str(actor.model_tint);
  out.u16(static_cast<std::uint16_t>(actor.model_keep.size()));
  for (const std::string& piece : actor.model_keep) {
    out.str(piece);
  }
  out.boolean(actor.ambient);
  out.str(actor.pose);
  out.i32(actor.facing);
  out.i32(actor.legendary_remaining);
  out.i32(actor.legendary_max);
  out.i32(actor.copper);
  out.i32(actor.xp);
  out.i32(actor.level);
  out.boolean(actor.can_level_up);
}

ViewActor read_actor(Reader& in) {
  ViewActor actor;
  actor.id = in.str();
  actor.name = in.str();
  actor.side = in.str();
  actor.hp = in.i32();
  actor.max_hp = in.i32();
  actor.ac = in.i32();
  actor.x = in.i32();
  actor.y = in.i32();
  actor.world_x_feet = in.f32();
  actor.world_y_feet = in.f32();
  actor.in_combat = in.boolean();
  actor.visible = in.boolean();
  actor.hidden = in.boolean();
  actor.control = in.str();
  actor.player_id = in.str();
  actor.follow = in.str();
  actor.speed = in.i32();
  actor.movement = in.i32();
  actor.action = in.boolean();
  actor.bonus = in.boolean();
  actor.reaction = in.boolean();
  actor.conscious = in.boolean();
  actor.alive = in.boolean();
  actor.prone = in.boolean();
  const std::uint16_t conditions = in.u16();
  for (std::uint16_t i = 0; i < conditions; ++i) {
    actor.conditions.push_back(in.str());
  }
  const std::uint16_t attacks = in.u16();
  for (std::uint16_t i = 0; i < attacks; ++i) {
    actor.attacks.push_back(in.str());
  }
  const std::uint16_t spells = in.u16();
  for (std::uint16_t i = 0; i < spells; ++i) {
    actor.spells.push_back(in.str());
  }
  const std::uint16_t features = in.u16();
  for (std::uint16_t i = 0; i < features; ++i) {
    actor.features.push_back(in.str());
  }
  actor.class_name = in.str();
  actor.darkvision = in.i32();
  actor.model = in.str();
  actor.portrait = in.str();
  actor.temp_hp = in.i32();
  actor.model_scale = in.f32();
  actor.model_width = in.f32();
  actor.model_tint = in.str();
  const std::uint16_t keep = in.u16();
  for (std::uint16_t i = 0; i < keep; ++i) {
    actor.model_keep.push_back(in.str());
  }
  actor.ambient = in.boolean();
  actor.pose = in.str();
  actor.facing = in.i32();
  actor.legendary_remaining = in.i32();
  actor.legendary_max = in.i32();
  actor.copper = in.i32();
  actor.xp = in.i32();
  actor.level = in.i32();
  actor.can_level_up = in.boolean();
  return actor;
}

void write_view(Writer& out, const ViewState& view) {
  out.u64(view.tick);
  out.boolean(view.playing);
  out.boolean(view.paused);
  out.str(view.pause_reason);
  out.str(view.mode);
  out.i32(view.round);
  out.str(view.current);
  out.str(view.current_side);
  out.boolean(view.finished);
  out.str(view.winner);
  out.i32(view.width);
  out.i32(view.height);
  out.str(view.leader);
  out.i32(view.join_radius_feet);
  out.boolean(view.combat_active);
  out.f32(view.zone_x_feet);
  out.f32(view.zone_y_feet);
  out.boolean(view.pending_reaction);
  out.str(view.reactor);
  out.str(view.reaction_kind);
  out.str(view.reaction_trigger);
  out.str(view.reaction_attack);
  out.i32(view.reaction_timeout_ms);
  out.u16(static_cast<std::uint16_t>(view.turn_order.size()));
  for (const std::string& id : view.turn_order) {
    out.str(id);
  }
  out.u16(static_cast<std::uint16_t>(view.actors.size()));
  for (const ViewActor& actor : view.actors) {
    write_actor(out, actor);
  }
  out.u16(static_cast<std::uint16_t>(view.fog.size()));
  for (const ViewFogCell& cell : view.fog) {
    out.i32(cell.x);
    out.i32(cell.y);
    out.str(cell.state);
  }
  out.u16(static_cast<std::uint16_t>(view.blocked.size()));
  for (const ViewCell& cell : view.blocked) {
    out.i32(cell.x);
    out.i32(cell.y);
  }
  out.u16(static_cast<std::uint16_t>(view.difficult.size()));
  for (const ViewCell& cell : view.difficult) {
    out.i32(cell.x);
    out.i32(cell.y);
  }
  out.u16(static_cast<std::uint16_t>(view.lights.size()));
  for (const ViewLight& light : view.lights) {
    out.str(light.id);
    out.str(light.kind);
    out.f32(light.x_feet);
    out.f32(light.y_feet);
    out.i32(light.bright_feet);
    out.i32(light.dim_feet);
  }
  out.u16(static_cast<std::uint16_t>(view.log.size()));
  for (const std::string& line : view.log) {
    out.str(line);
  }
  out.u16(static_cast<std::uint16_t>(view.dice.size()));
  for (const ViewDice& roll : view.dice) {
    out.u64(roll.sequence);
    out.str(roll.notation);
    out.i32(roll.total);
    out.u16(static_cast<std::uint16_t>(roll.faces.size()));
    for (int face : roll.faces) {
      out.i32(face);
    }
    out.u16(static_cast<std::uint16_t>(roll.dropped.size()));
    for (int face : roll.dropped) {
      out.i32(face);
    }
    out.i32(roll.modifier);
    out.i32(roll.sides);
    out.u64(roll.group);
    out.str(roll.mode);
    out.str(roll.actor_id);
    out.str(roll.label);
    out.str(roll.outcome);
    out.str(roll.damage_type);
    out.str(roll.mitigation);
  }
  out.u16(static_cast<std::uint16_t>(view.gameplay_events.size()));
  for (const ViewGameplayEvent& event : view.gameplay_events) {
    out.u64(event.sequence);
    out.str(event.key);
    out.str(event.source_id);
    out.str(event.target_id);
    out.str(event.weapon);
    out.str(event.damage_type);
    out.str(event.spell_school);
    out.f32(event.x_feet);
    out.f32(event.y_feet);
  }
  out.u16(static_cast<std::uint16_t>(view.spell_events.size()));
  for (const ViewSpellEvent& event : view.spell_events) {
    out.u64(event.sequence);
    out.str(event.kind);
    out.str(event.caster_id);
    out.str(event.spell_id);
    out.str(event.school);
    out.i32(event.level);
    out.u16(static_cast<std::uint16_t>(event.target_ids.size()));
    for (const std::string& id : event.target_ids) {
      out.str(id);
    }
    out.i32(event.point_x);
    out.i32(event.point_y);
    out.boolean(event.has_point);
    out.str(event.area);
    out.i32(event.area_size_feet);
    out.u16(static_cast<std::uint16_t>(event.cells.size()));
    for (const ViewCell& cell : event.cells) {
      out.i32(cell.x);
      out.i32(cell.y);
    }
    out.str(event.target_id);
    out.str(event.outcome);
    out.str(event.damage_type);
    out.i32(event.amount);
    out.str(event.linger_id);
    out.str(event.linger);
    out.boolean(event.concentration);
  }
  out.u16(static_cast<std::uint16_t>(view.linger_zones.size()));
  for (const ViewLingerZone& zone : view.linger_zones) {
    out.str(zone.id);
    out.str(zone.caster_id);
    out.str(zone.spell_id);
    out.str(zone.school);
    out.str(zone.preset);
    out.str(zone.area);
    out.i32(zone.area_size_feet);
    out.i32(zone.origin_x);
    out.i32(zone.origin_y);
    out.boolean(zone.follow_caster);
    out.boolean(zone.concentration);
    out.i32(zone.rounds_remaining);
    out.u16(static_cast<std::uint16_t>(zone.cells.size()));
    for (const ViewCell& cell : zone.cells) {
      out.i32(cell.x);
      out.i32(cell.y);
    }
  }
  write_lobby(out, view.lobby);
  out.str(view.encounter_id);
  out.str(view.map_scene);
  out.i32(view.xp_share);
  out.boolean(view.xp_ready);
  out.boolean(view.dialogue.active);
  out.str(view.dialogue.npc_id);
  out.str(view.dialogue.npc_name);
  out.str(view.dialogue.speaker);
  out.str(view.dialogue.text);
  out.str(view.dialogue.presentation.markup);
  out.str(view.dialogue.presentation.voice);
  out.f32(view.dialogue.presentation.blip_pitch);
  out.f32(view.dialogue.presentation.timing.chars_per_second);
  out.f32(view.dialogue.presentation.timing.comma_pause);
  out.f32(view.dialogue.presentation.timing.sentence_pause);
  out.str(view.dialogue.node_id);
  out.str(view.dialogue.initiator_player_id);
  out.str(view.dialogue.initiator_actor_id);
  out.str(view.dialogue.last_check);
  out.boolean(view.dialogue.can_choose);
  out.u16(static_cast<std::uint16_t>(view.dialogue.responses.size()));
  for (const ViewDialogueResponse& response : view.dialogue.responses) {
    out.str(response.id);
    out.str(response.text);
    out.boolean(response.has_check);
    out.str(response.skill);
    out.i32(response.dc);
  }
  out.u16(static_cast<std::uint16_t>(view.quests.size()));
  for (const ViewQuest& quest : view.quests) {
    out.str(quest.id);
    out.str(quest.name);
    out.str(quest.status);
    out.str(quest.stage);
    out.str(quest.description);
    out.u16(static_cast<std::uint16_t>(quest.objectives.size()));
    for (const ViewQuestObjective& objective : quest.objectives) {
      out.str(objective.id);
      out.str(objective.kind);
      out.str(objective.text);
      out.i32(objective.count);
      out.i32(objective.have);
    }
  }
  out.u16(static_cast<std::uint16_t>(view.traps.size()));
  for (const ViewTrap& trap : view.traps) {
    out.str(trap.id);
    out.str(trap.name);
    out.i32(trap.x);
    out.i32(trap.y);
    out.boolean(trap.detected);
    out.boolean(trap.disarmed);
    out.boolean(trap.triggered);
    out.str(trap.scene_node);
  }
  out.str(view.current_room);
  out.boolean(view.ending_complete);
  out.str(view.ending_title);
  out.str(view.ending_epilogue);
  out.str(view.ending_outcome);
  out.u16(static_cast<std::uint16_t>(view.revealed_doors.size()));
  for (const std::string& id : view.revealed_doors) {
    out.str(id);
  }
  out.u16(static_cast<std::uint16_t>(view.area_doors.size()));
  for (const ViewAreaDoor& door : view.area_doors) {
    out.str(door.id);
    out.str(door.name);
    out.boolean(door.closed);
    out.boolean(door.locked);
    out.boolean(door.revealed);
    out.u16(static_cast<std::uint16_t>(door.cells.size()));
    for (const ViewCell& cell : door.cells) {
      out.i32(cell.x);
      out.i32(cell.y);
    }
    out.u16(static_cast<std::uint16_t>(door.area.size()));
    for (const ViewCell& cell : door.area) {
      out.i32(cell.x);
      out.i32(cell.y);
    }
  }
  out.u16(static_cast<std::uint16_t>(view.hidden_area_cells.size()));
  for (const ViewCell& cell : view.hidden_area_cells) {
    out.i32(cell.x);
    out.i32(cell.y);
  }
  out.str(view.immersion_ambient);
  out.str(view.immersion_music);
  out.str(view.immersion_read_aloud);
  out.boolean(view.immersion_camera_enabled);
  out.boolean(view.immersion_camera_pan);
  out.f32(view.immersion_camera_duration);
  out.boolean(view.immersion_camera_skippable);
  out.str(view.immersion_ambient_color);
  out.f32(view.immersion_ambient_energy);
  out.boolean(view.immersion_fog_enabled);
  out.str(view.immersion_fog_color);
  out.f32(view.immersion_fog_density);
  out.boolean(view.immersion_volumetric);
  out.f32(view.immersion_volumetric_density);
  out.boolean(view.shop_active);
  out.str(view.shop_id);
  out.str(view.shop_name);
  out.str(view.shop_buyer_id);
  out.u16(static_cast<std::uint16_t>(view.shop_stock.size()));
  for (const ViewShopItem& item : view.shop_stock) {
    out.str(item.item_id);
    out.str(item.name);
    out.i32(item.remaining);
    out.boolean(item.infinite);
    out.i32(item.price_copper);
    out.str(item.price_text);
  }
  out.boolean(view.rest_active);
  out.str(view.rest_phase);
  out.str(view.rest_kind);
  out.str(view.rest_proposer);
  out.str(view.rest_permission);
  out.i32(view.hours_since_long_rest);
  out.str(view.rest_event);
  out.i32(view.rest_event_seq);
  out.u16(static_cast<std::uint16_t>(view.rest_ready_players.size()));
  for (const std::string& id : view.rest_ready_players) {
    out.str(id);
  }
  out.u16(static_cast<std::uint16_t>(view.rest_waiting_players.size()));
  for (const std::string& id : view.rest_waiting_players) {
    out.str(id);
  }
  out.u16(static_cast<std::uint16_t>(view.rest_hit_dice.size()));
  for (const RestHitDiceChoice& row : view.rest_hit_dice) {
    out.str(row.actor_id);
    out.i32(row.remaining);
    out.boolean(row.submitted);
    out.i32(row.chosen);
  }
}

ViewState read_view(Reader& in) {
  ViewState view;
  view.tick = in.u64();
  view.playing = in.boolean();
  view.paused = in.boolean();
  view.pause_reason = in.str();
  view.mode = in.str();
  view.round = in.i32();
  view.current = in.str();
  view.current_side = in.str();
  view.finished = in.boolean();
  view.winner = in.str();
  view.width = in.i32();
  view.height = in.i32();
  view.leader = in.str();
  view.join_radius_feet = in.i32();
  view.combat_active = in.boolean();
  view.zone_x_feet = in.f32();
  view.zone_y_feet = in.f32();
  view.pending_reaction = in.boolean();
  view.reactor = in.str();
  view.reaction_kind = in.str();
  view.reaction_trigger = in.str();
  view.reaction_attack = in.str();
  view.reaction_timeout_ms = in.i32();
  const std::uint16_t order = in.u16();
  for (std::uint16_t i = 0; i < order; ++i) {
    view.turn_order.push_back(in.str());
  }
  const std::uint16_t actors = in.u16();
  for (std::uint16_t i = 0; i < actors; ++i) {
    view.actors.push_back(read_actor(in));
  }
  const std::uint16_t fog = in.u16();
  for (std::uint16_t i = 0; i < fog; ++i) {
    ViewFogCell cell;
    cell.x = in.i32();
    cell.y = in.i32();
    cell.state = in.str();
    view.fog.push_back(cell);
  }
  const std::uint16_t blocked = in.u16();
  for (std::uint16_t i = 0; i < blocked; ++i) {
    ViewCell cell;
    cell.x = in.i32();
    cell.y = in.i32();
    view.blocked.push_back(cell);
  }
  const std::uint16_t difficult = in.u16();
  for (std::uint16_t i = 0; i < difficult; ++i) {
    ViewCell cell;
    cell.x = in.i32();
    cell.y = in.i32();
    view.difficult.push_back(cell);
  }
  const std::uint16_t lights = in.u16();
  for (std::uint16_t i = 0; i < lights; ++i) {
    ViewLight light;
    light.id = in.str();
    light.kind = in.str();
    light.x_feet = in.f32();
    light.y_feet = in.f32();
    light.bright_feet = in.i32();
    light.dim_feet = in.i32();
    view.lights.push_back(light);
  }
  const std::uint16_t logs = in.u16();
  for (std::uint16_t i = 0; i < logs; ++i) {
    view.log.push_back(in.str());
  }
  const std::uint16_t dice = in.u16();
  for (std::uint16_t i = 0; i < dice; ++i) {
    ViewDice roll;
    roll.sequence = in.u64();
    roll.notation = in.str();
    roll.total = in.i32();
    const std::uint16_t faces = in.u16();
    for (std::uint16_t f = 0; f < faces; ++f) {
      roll.faces.push_back(in.i32());
    }
    const std::uint16_t dropped = in.u16();
    for (std::uint16_t f = 0; f < dropped; ++f) {
      roll.dropped.push_back(in.i32());
    }
    roll.modifier = in.i32();
    roll.sides = in.i32();
    roll.group = in.u64();
    roll.mode = in.str();
    roll.actor_id = in.str();
    roll.label = in.str();
    roll.outcome = in.str();
    roll.damage_type = in.str();
    roll.mitigation = in.str();
    view.dice.push_back(std::move(roll));
  }
  const std::uint16_t gameplay_events = in.u16();
  for (std::uint16_t i = 0; i < gameplay_events; ++i) {
    ViewGameplayEvent event;
    event.sequence = in.u64();
    event.key = in.str();
    event.source_id = in.str();
    event.target_id = in.str();
    event.weapon = in.str();
    event.damage_type = in.str();
    event.spell_school = in.str();
    event.x_feet = in.f32();
    event.y_feet = in.f32();
    view.gameplay_events.push_back(std::move(event));
  }
  const std::uint16_t spell_events = in.u16();
  for (std::uint16_t i = 0; i < spell_events; ++i) {
    ViewSpellEvent event;
    event.sequence = in.u64();
    event.kind = in.str();
    event.caster_id = in.str();
    event.spell_id = in.str();
    event.school = in.str();
    event.level = in.i32();
    const std::uint16_t targets = in.u16();
    for (std::uint16_t t = 0; t < targets; ++t) {
      event.target_ids.push_back(in.str());
    }
    event.point_x = in.i32();
    event.point_y = in.i32();
    event.has_point = in.boolean();
    event.area = in.str();
    event.area_size_feet = in.i32();
    const std::uint16_t cells = in.u16();
    for (std::uint16_t c = 0; c < cells; ++c) {
      ViewCell cell;
      cell.x = in.i32();
      cell.y = in.i32();
      event.cells.push_back(cell);
    }
    event.target_id = in.str();
    event.outcome = in.str();
    event.damage_type = in.str();
    event.amount = in.i32();
    event.linger_id = in.str();
    event.linger = in.str();
    event.concentration = in.boolean();
    view.spell_events.push_back(std::move(event));
  }
  const std::uint16_t linger_zones = in.u16();
  for (std::uint16_t i = 0; i < linger_zones; ++i) {
    ViewLingerZone zone;
    zone.id = in.str();
    zone.caster_id = in.str();
    zone.spell_id = in.str();
    zone.school = in.str();
    zone.preset = in.str();
    zone.area = in.str();
    zone.area_size_feet = in.i32();
    zone.origin_x = in.i32();
    zone.origin_y = in.i32();
    zone.follow_caster = in.boolean();
    zone.concentration = in.boolean();
    zone.rounds_remaining = in.i32();
    const std::uint16_t cells = in.u16();
    for (std::uint16_t c = 0; c < cells; ++c) {
      ViewCell cell;
      cell.x = in.i32();
      cell.y = in.i32();
      zone.cells.push_back(cell);
    }
    view.linger_zones.push_back(std::move(zone));
  }
  view.lobby = read_lobby(in);
  view.encounter_id = in.str();
  view.map_scene = in.str();
  view.xp_share = in.i32();
  view.xp_ready = in.boolean();
  view.dialogue.active = in.boolean();
  view.dialogue.npc_id = in.str();
  view.dialogue.npc_name = in.str();
  view.dialogue.speaker = in.str();
  view.dialogue.text = in.str();
  view.dialogue.presentation.markup = in.str();
  view.dialogue.presentation.voice = in.str();
  view.dialogue.presentation.blip_pitch = in.f32();
  view.dialogue.presentation.timing.chars_per_second = in.f32();
  view.dialogue.presentation.timing.comma_pause = in.f32();
  view.dialogue.presentation.timing.sentence_pause = in.f32();
  view.dialogue.node_id = in.str();
  view.dialogue.initiator_player_id = in.str();
  view.dialogue.initiator_actor_id = in.str();
  view.dialogue.last_check = in.str();
  view.dialogue.can_choose = in.boolean();
  const std::uint16_t responses = in.u16();
  for (std::uint16_t i = 0; i < responses; ++i) {
    ViewDialogueResponse response;
    response.id = in.str();
    response.text = in.str();
    response.has_check = in.boolean();
    response.skill = in.str();
    response.dc = in.i32();
    view.dialogue.responses.push_back(std::move(response));
  }
  const std::uint16_t quests = in.u16();
  for (std::uint16_t i = 0; i < quests; ++i) {
    ViewQuest quest;
    quest.id = in.str();
    quest.name = in.str();
    quest.status = in.str();
    quest.stage = in.str();
    quest.description = in.str();
    const std::uint16_t objectives = in.u16();
    for (std::uint16_t o = 0; o < objectives; ++o) {
      ViewQuestObjective objective;
      objective.id = in.str();
      objective.kind = in.str();
      objective.text = in.str();
      objective.count = in.i32();
      objective.have = in.i32();
      quest.objectives.push_back(std::move(objective));
    }
    view.quests.push_back(std::move(quest));
  }
  const std::uint16_t traps = in.u16();
  for (std::uint16_t i = 0; i < traps; ++i) {
    ViewTrap trap;
    trap.id = in.str();
    trap.name = in.str();
    trap.x = in.i32();
    trap.y = in.i32();
    trap.detected = in.boolean();
    trap.disarmed = in.boolean();
    trap.triggered = in.boolean();
    trap.scene_node = in.str();
    view.traps.push_back(std::move(trap));
  }
  view.current_room = in.str();
  view.ending_complete = in.boolean();
  view.ending_title = in.str();
  view.ending_epilogue = in.str();
  view.ending_outcome = in.str();
  const std::uint16_t revealed = in.u16();
  for (std::uint16_t i = 0; i < revealed; ++i) {
    view.revealed_doors.push_back(in.str());
  }
  const std::uint16_t area_doors = in.u16();
  for (std::uint16_t i = 0; i < area_doors; ++i) {
    ViewAreaDoor door;
    door.id = in.str();
    door.name = in.str();
    door.closed = in.boolean();
    door.locked = in.boolean();
    door.revealed = in.boolean();
    const std::uint16_t cells = in.u16();
    for (std::uint16_t c = 0; c < cells; ++c) {
      ViewCell cell;
      cell.x = in.i32();
      cell.y = in.i32();
      door.cells.push_back(cell);
    }
    const std::uint16_t area = in.u16();
    for (std::uint16_t c = 0; c < area; ++c) {
      ViewCell cell;
      cell.x = in.i32();
      cell.y = in.i32();
      door.area.push_back(cell);
    }
    view.area_doors.push_back(std::move(door));
  }
  const std::uint16_t hidden_cells = in.u16();
  for (std::uint16_t i = 0; i < hidden_cells; ++i) {
    ViewCell cell;
    cell.x = in.i32();
    cell.y = in.i32();
    view.hidden_area_cells.push_back(cell);
  }
  view.immersion_ambient = in.str();
  view.immersion_music = in.str();
  view.immersion_read_aloud = in.str();
  view.immersion_camera_enabled = in.boolean();
  view.immersion_camera_pan = in.boolean();
  view.immersion_camera_duration = in.f32();
  view.immersion_camera_skippable = in.boolean();
  view.immersion_ambient_color = in.str();
  view.immersion_ambient_energy = in.f32();
  view.immersion_fog_enabled = in.boolean();
  view.immersion_fog_color = in.str();
  view.immersion_fog_density = in.f32();
  view.immersion_volumetric = in.boolean();
  view.immersion_volumetric_density = in.f32();
  view.shop_active = in.boolean();
  view.shop_id = in.str();
  view.shop_name = in.str();
  view.shop_buyer_id = in.str();
  const std::uint16_t shop_stock = in.u16();
  for (std::uint16_t i = 0; i < shop_stock; ++i) {
    ViewShopItem item;
    item.item_id = in.str();
    item.name = in.str();
    item.remaining = in.i32();
    item.infinite = in.boolean();
    item.price_copper = in.i32();
    item.price_text = in.str();
    view.shop_stock.push_back(std::move(item));
  }
  view.rest_active = in.boolean();
  view.rest_phase = in.str();
  view.rest_kind = in.str();
  view.rest_proposer = in.str();
  view.rest_permission = in.str();
  view.hours_since_long_rest = in.i32();
  view.rest_event = in.str();
  view.rest_event_seq = in.i32();
  const std::uint16_t ready_players = in.u16();
  for (std::uint16_t i = 0; i < ready_players; ++i) {
    view.rest_ready_players.push_back(in.str());
  }
  const std::uint16_t waiting_players = in.u16();
  for (std::uint16_t i = 0; i < waiting_players; ++i) {
    view.rest_waiting_players.push_back(in.str());
  }
  const std::uint16_t hit_dice = in.u16();
  for (std::uint16_t i = 0; i < hit_dice; ++i) {
    RestHitDiceChoice row;
    row.actor_id = in.str();
    row.remaining = in.i32();
    row.submitted = in.boolean();
    row.chosen = in.i32();
    view.rest_hit_dice.push_back(std::move(row));
  }
  return view;
}

}  // namespace

const char* msg_type_name(MsgType type) {
  switch (type) {
    case MsgType::Hello:
      return "hello";
    case MsgType::Welcome:
      return "welcome";
    case MsgType::Claim:
      return "claim";
    case MsgType::Ready:
      return "ready";
    case MsgType::Lobby:
      return "lobby";
    case MsgType::Intent:
      return "intent";
    case MsgType::IntentAck:
      return "intent_ack";
    case MsgType::Snapshot:
      return "snapshot";
    case MsgType::Delta:
      return "delta";
    case MsgType::ReactionPrompt:
      return "reaction_prompt";
    case MsgType::Pause:
      return "pause";
    case MsgType::Rejoin:
      return "rejoin";
    case MsgType::Error:
      return "error";
    case MsgType::StartPlay:
      return "start_play";
    case MsgType::SubmitCharacter:
      return "submit_character";
  }
  return "unknown";
}

std::vector<std::uint8_t> encode_intent_payload(const Intent& intent) {
  Writer out;
  write_intent(out, intent);
  return out.bytes();
}

Intent decode_intent_payload(const std::vector<std::uint8_t>& bytes) {
  Reader in(bytes);
  Intent intent = read_intent(in);
  if (!in.done()) {
    throw Error("trailing bytes in intent payload");
  }
  return intent;
}

std::vector<std::uint8_t> encode_message(const NetMessage& message) {
  Writer payload;
  switch (message.type) {
    case MsgType::Hello:
    case MsgType::Rejoin:
      payload.u16(message.hello.protocol_version);
      payload.str(message.hello.display_name);
      payload.str(message.hello.rejoin_token);
      payload.str(message.hello.game_version);
      payload.u16(static_cast<std::uint16_t>(message.hello.pack_ids.size()));
      for (std::size_t i = 0; i < message.hello.pack_ids.size(); ++i) {
        payload.str(message.hello.pack_ids[i]);
        payload.str(i < message.hello.pack_versions.size() ? message.hello.pack_versions[i] : "");
        payload.str(i < message.hello.pack_hashes.size() ? message.hello.pack_hashes[i] : "");
      }
      break;
    case MsgType::Welcome:
      payload.u16(message.welcome.protocol_version);
      payload.str(message.welcome.player_id);
      payload.i32(message.welcome.slot);
      payload.str(message.welcome.rejoin_token);
      payload.i32(message.welcome.max_players);
      payload.str(message.welcome.game_version);
      break;
    case MsgType::Claim:
      payload.str(message.claim.actor_id);
      break;
    case MsgType::SubmitCharacter:
      payload.str(message.submit_character.actor_id);
      payload.str(message.submit_character.draft_json);
      break;
    case MsgType::Ready:
      payload.boolean(message.ready.ready);
      break;
    case MsgType::Lobby:
      write_lobby(payload, message.lobby);
      break;
    case MsgType::Intent:
      write_intent(payload, message.intent);
      break;
    case MsgType::IntentAck:
      payload.boolean(message.ack.ok);
      payload.str(message.ack.error);
      break;
    case MsgType::Snapshot:
    case MsgType::Delta:
      write_view(payload, message.type == MsgType::Snapshot ? message.snapshot : message.delta);
      break;
    case MsgType::ReactionPrompt:
      payload.str(message.reaction.reactor_id);
      payload.str(message.reaction.kind);
      payload.str(message.reaction.trigger_id);
      payload.str(message.reaction.attack_name);
      payload.i32(message.reaction.timeout_ms);
      break;
    case MsgType::Pause:
      payload.boolean(message.pause.paused);
      payload.str(message.pause.reason);
      break;
    case MsgType::Error:
      payload.str(message.error.message);
      break;
    case MsgType::StartPlay:
      break;
  }

  Writer out;
  out.u8(static_cast<std::uint8_t>(kProtocolMagic[0]));
  out.u8(static_cast<std::uint8_t>(kProtocolMagic[1]));
  out.u8(static_cast<std::uint8_t>(kProtocolMagic[2]));
  out.u8(static_cast<std::uint8_t>(kProtocolMagic[3]));
  out.u16(kProtocolVersion);
  out.u16(static_cast<std::uint16_t>(message.type));
  out.u32(static_cast<std::uint32_t>(payload.bytes().size()));
  for (std::uint8_t byte : payload.bytes()) {
    out.u8(byte);
  }
  return out.bytes();
}

NetMessage decode_message(const std::vector<std::uint8_t>& bytes) {
  Reader in(bytes);
  if (in.u8() != static_cast<std::uint8_t>(kProtocolMagic[0]) ||
      in.u8() != static_cast<std::uint8_t>(kProtocolMagic[1]) ||
      in.u8() != static_cast<std::uint8_t>(kProtocolMagic[2]) ||
      in.u8() != static_cast<std::uint8_t>(kProtocolMagic[3])) {
    throw Error("bad protocol magic");
  }
  const std::uint16_t version = in.u16();
  if (version != kProtocolVersion) {
    throw Error("protocol version mismatch: local " + std::to_string(kProtocolVersion) +
                " remote " + std::to_string(version));
  }
  NetMessage message;
  message.type = static_cast<MsgType>(in.u16());
  const std::uint32_t length = in.u32();
  std::vector<std::uint8_t> payload;
  payload.reserve(length);
  for (std::uint32_t i = 0; i < length; ++i) {
    payload.push_back(in.u8());
  }
  if (!in.done()) {
    throw Error("trailing bytes in protocol message");
  }
  Reader body(payload);
  switch (message.type) {
    case MsgType::Hello:
    case MsgType::Rejoin:
      message.hello.protocol_version = body.u16();
      message.hello.display_name = body.str();
      message.hello.rejoin_token = body.str();
      message.hello.game_version = body.str();
      if (!body.done()) {
        const std::uint16_t count = body.u16();
        for (std::uint16_t i = 0; i < count; ++i) {
          message.hello.pack_ids.push_back(body.str());
          message.hello.pack_versions.push_back(body.str());
          message.hello.pack_hashes.push_back(body.str());
        }
      }
      break;
    case MsgType::Welcome:
      message.welcome.protocol_version = body.u16();
      message.welcome.player_id = body.str();
      message.welcome.slot = body.i32();
      message.welcome.rejoin_token = body.str();
      message.welcome.max_players = body.i32();
      message.welcome.game_version = body.str();
      break;
    case MsgType::Claim:
      message.claim.actor_id = body.str();
      break;
    case MsgType::SubmitCharacter:
      message.submit_character.actor_id = body.str();
      message.submit_character.draft_json = body.str();
      break;
    case MsgType::Ready:
      message.ready.ready = body.boolean();
      break;
    case MsgType::Lobby:
      message.lobby = read_lobby(body);
      break;
    case MsgType::Intent:
      message.intent = read_intent(body);
      break;
    case MsgType::IntentAck:
      message.ack.ok = body.boolean();
      message.ack.error = body.str();
      break;
    case MsgType::Snapshot:
      message.snapshot = read_view(body);
      break;
    case MsgType::Delta:
      message.delta = read_view(body);
      break;
    case MsgType::ReactionPrompt:
      message.reaction.reactor_id = body.str();
      message.reaction.kind = body.str();
      message.reaction.trigger_id = body.str();
      message.reaction.attack_name = body.str();
      message.reaction.timeout_ms = body.i32();
      break;
    case MsgType::Pause:
      message.pause.paused = body.boolean();
      message.pause.reason = body.str();
      break;
    case MsgType::Error:
      message.error.message = body.str();
      break;
    case MsgType::StartPlay:
      break;
    default:
      throw Error("unknown protocol message type");
  }
  if (!body.done()) {
    throw Error("trailing bytes in protocol payload");
  }
  return message;
}

}  // namespace hexcore

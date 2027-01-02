// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"
#include "enemy_names.hpp"
#include "hexcore/files.hpp"
#include "hexcore/signals.hpp"

#include "hexcore/class_features.hpp"
#include "hexcore/content.hpp"
#include "hexcore/immersion.hpp"
#include "hexcore/models.hpp"
#include "hexcore/error.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/xp.hpp"
#include "hexcore/initiative.hpp"
#include "hexcore/rules.hpp"
#include "hexcore/sounds.hpp"
#include "hexcore/spell_vfx.hpp"
#include "hexcore/world.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <tuple>
#include <cstdint>
#include <unordered_map>
#include <filesystem>
#include <unordered_set>

namespace hexcore {
namespace {

std::string lower_copy(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

std::string join_path(const std::string& root, const std::string& relative) {
  return (std::filesystem::path(root) / relative).string();
}

RollMode combine_mode(bool advantage, bool disadvantage) {
  if (advantage && disadvantage) {
    return RollMode::Normal;
  }
  if (advantage) {
    return RollMode::Advantage;
  }
  if (disadvantage) {
    return RollMode::Disadvantage;
  }
  return RollMode::Normal;
}

bool is_bonus_casting(const Spell& spell) {
  return lower_copy(spell.casting_time).find("bonus") != std::string::npos;
}

int parse_range_feet(const Spell& spell) {
  if (spell.range_feet > 0) {
    return spell.range_feet;
  }
  const std::string range = lower_copy(spell.range);
  if (range.find("self") != std::string::npos) {
    return 0;
  }
  if (range.find("touch") != std::string::npos) {
    return 5;
  }
  int value = 0;
  for (char ch : range) {
    if (std::isdigit(static_cast<unsigned char>(ch))) {
      value = value * 10 + (ch - '0');
    } else if (value > 0) {
      break;
    }
  }
  return value;
}

}  // namespace

const char* intent_type_name(IntentType type) {
  switch (type) {
    case IntentType::Move:
      return "move";
    case IntentType::Attack:
      return "attack";
    case IntentType::CastSpell:
      return "cast";
    case IntentType::Dash:
      return "dash";
    case IntentType::Disengage:
      return "disengage";
    case IntentType::Dodge:
      return "dodge";
    case IntentType::SecondWind:
      return "second_wind";
    case IntentType::Stand:
      return "stand";
    case IntentType::EndTurn:
      return "end_turn";
    case IntentType::ExploreMove:
      return "explore_move";
    case IntentType::SelectLeader:
      return "select_leader";
    case IntentType::ClaimControl:
      return "claim_control";
    case IntentType::SetFollow:
      return "set_follow";
    case IntentType::Hide:
      return "hide";
    case IntentType::Unhide:
      return "unhide";
    case IntentType::ActionSurge:
      return "action_surge";
    case IntentType::ChannelDivinity:
      return "channel_divinity";
    case IntentType::ArcaneRecovery:
      return "arcane_recovery";
    case IntentType::ShortRest:
      return "short_rest";
    case IntentType::LongRest:
      return "long_rest";
    case IntentType::SpendHitDie:
      return "spend_hit_die";
    case IntentType::React:
      return "react";
    case IntentType::DeclineReaction:
      return "decline_reaction";
    case IntentType::OpenContainer:
      return "open_container";
    case IntentType::TakeItem:
      return "take_item";
    case IntentType::EquipItem:
      return "equip_item";
    case IntentType::UnequipItem:
      return "unequip_item";
    case IntentType::UseItem:
      return "use_item";
    case IntentType::TransferItem:
      return "transfer_item";
    case IntentType::PickupDrop:
      return "pickup_drop";
    case IntentType::StartDialogue:
      return "start_dialogue";
    case IntentType::ChooseDialogue:
      return "choose_dialogue";
    case IntentType::EndDialogue:
      return "end_dialogue";
    case IntentType::Search:
      return "search";
    case IntentType::DisarmTrap:
      return "disarm_trap";
    case IntentType::LegendaryAction:
      return "legendary_action";
    case IntentType::Rage:
      return "rage";
    case IntentType::RecklessAttack:
      return "reckless_attack";
    case IntentType::LayOnHands:
      return "lay_on_hands";
    case IntentType::BardicInspiration:
      return "bardic_inspiration";
    case IntentType::StunningStrike:
      return "stunning_strike";
    case IntentType::ShopBuy:
      return "shop_buy";
    case IntentType::ShopSell:
      return "shop_sell";
    case IntentType::GiveGold:
      return "give_gold";
    case IntentType::CloseShop:
      return "close_shop";
    case IntentType::RestReady:
      return "rest_ready";
    case IntentType::RestDecline:
      return "rest_decline";
    case IntentType::RestCancel:
      return "rest_cancel";
    case IntentType::RestHitDice:
      return "rest_hit_dice";
    case IntentType::OpenDoor:
      return "open_door";
    case IntentType::CloseDoor:
      return "close_door";
    case IntentType::Help:
      return "help";
    case IntentType::Ready:
      return "ready";
    case IntentType::Shove:
      return "shove";
    case IntentType::Grapple:
      return "grapple";
    case IntentType::OffhandAttack:
      return "offhand_attack";
    case IntentType::Attune:
      return "attune";
    case IntentType::SpendInspiration:
      return "spend_inspiration";
    case IntentType::GrantInspiration:
      return "grant_inspiration";
    case IntentType::Jump:
      return "jump";
    case IntentType::Climb:
      return "climb";
    case IntentType::Swim:
      return "swim";
    case IntentType::Fall:
      return "fall";
    case IntentType::BreathWeapon:
      return "breath_weapon";
    case IntentType::UseFeature:
      return "use_feature";
    case IntentType::Throw:
      return "throw";
    case IntentType::SmokeClear:
      return "smoke_clear";
  }
  throw Error("unknown intent type");
}

IntentType parse_intent_type(std::string_view text) {
  const std::string key = lower_copy(text);
  if (key == "move") {
    return IntentType::Move;
  }
  if (key == "attack") {
    return IntentType::Attack;
  }
  if (key == "cast" || key == "cast_spell") {
    return IntentType::CastSpell;
  }
  if (key == "dash") {
    return IntentType::Dash;
  }
  if (key == "disengage") {
    return IntentType::Disengage;
  }
  if (key == "dodge") {
    return IntentType::Dodge;
  }
  if (key == "second_wind") {
    return IntentType::SecondWind;
  }
  if (key == "stand") {
    return IntentType::Stand;
  }
  if (key == "end_turn") {
    return IntentType::EndTurn;
  }
  if (key == "explore_move") {
    return IntentType::ExploreMove;
  }
  if (key == "select_leader") {
    return IntentType::SelectLeader;
  }
  if (key == "claim_control") {
    return IntentType::ClaimControl;
  }
  if (key == "set_follow") {
    return IntentType::SetFollow;
  }
  if (key == "hide") {
    return IntentType::Hide;
  }
  if (key == "unhide") {
    return IntentType::Unhide;
  }
  if (key == "action_surge") {
    return IntentType::ActionSurge;
  }
  if (key == "channel_divinity" || key == "turn_undead") {
    return IntentType::ChannelDivinity;
  }
  if (key == "arcane_recovery") {
    return IntentType::ArcaneRecovery;
  }
  if (key == "short_rest") {
    return IntentType::ShortRest;
  }
  if (key == "long_rest") {
    return IntentType::LongRest;
  }
  if (key == "spend_hit_die") {
    return IntentType::SpendHitDie;
  }
  if (key == "react") {
    return IntentType::React;
  }
  if (key == "decline_reaction" || key == "decline") {
    return IntentType::DeclineReaction;
  }
  if (key == "open_container") {
    return IntentType::OpenContainer;
  }
  if (key == "take_item") {
    return IntentType::TakeItem;
  }
  if (key == "equip_item" || key == "equip") {
    return IntentType::EquipItem;
  }
  if (key == "unequip_item" || key == "unequip") {
    return IntentType::UnequipItem;
  }
  if (key == "use_item") {
    return IntentType::UseItem;
  }
  if (key == "transfer_item") {
    return IntentType::TransferItem;
  }
  if (key == "pickup_drop") {
    return IntentType::PickupDrop;
  }
  if (key == "start_dialogue") {
    return IntentType::StartDialogue;
  }
  if (key == "choose_dialogue") {
    return IntentType::ChooseDialogue;
  }
  if (key == "end_dialogue") {
    return IntentType::EndDialogue;
  }
  if (key == "search") {
    return IntentType::Search;
  }
  if (key == "disarm_trap" || key == "disarm") {
    return IntentType::DisarmTrap;
  }
  if (key == "legendary_action" || key == "legendary") {
    return IntentType::LegendaryAction;
  }
  if (key == "rage") {
    return IntentType::Rage;
  }
  if (key == "reckless_attack" || key == "reckless") {
    return IntentType::RecklessAttack;
  }
  if (key == "lay_on_hands") {
    return IntentType::LayOnHands;
  }
  if (key == "bardic_inspiration") {
    return IntentType::BardicInspiration;
  }
  if (key == "spend_inspiration") {
    return IntentType::SpendInspiration;
  }
  if (key == "grant_inspiration") {
    return IntentType::GrantInspiration;
  }
  if (key == "jump") {
    return IntentType::Jump;
  }
  if (key == "climb") {
    return IntentType::Climb;
  }
  if (key == "swim") {
    return IntentType::Swim;
  }
  if (key == "fall") {
    return IntentType::Fall;
  }
  if (key == "breath_weapon") {
    return IntentType::BreathWeapon;
  }
  if (key == "use_feature" || key == "stillness_of_mind" || key == "wholeness_of_body" ||
      key == "divine_intervention" || key == "indomitable" || key == "countercharm" ||
      key == "dark_ones_own_luck" || key == "fiendish_resilience" || key == "font_of_magic" ||
      key == "empowered_spell") {
    return IntentType::UseFeature;
  }
  if (key == "smoke_clear") {
    return IntentType::SmokeClear;
  }
  if (key == "stunning_strike") {
    return IntentType::StunningStrike;
  }
  if (key == "shop_buy" || key == "buy") {
    return IntentType::ShopBuy;
  }
  if (key == "shop_sell" || key == "sell") {
    return IntentType::ShopSell;
  }
  if (key == "give_gold" || key == "transfer_gold") {
    return IntentType::GiveGold;
  }
  if (key == "close_shop") {
    return IntentType::CloseShop;
  }
  if (key == "rest_ready") {
    return IntentType::RestReady;
  }
  if (key == "rest_decline") {
    return IntentType::RestDecline;
  }
  if (key == "rest_cancel") {
    return IntentType::RestCancel;
  }
  if (key == "rest_hit_dice") {
    return IntentType::RestHitDice;
  }
  if (key == "open_door") {
    return IntentType::OpenDoor;
  }
  if (key == "close_door") {
    return IntentType::CloseDoor;
  }
  if (key == "help") {
    return IntentType::Help;
  }
  if (key == "ready") {
    return IntentType::Ready;
  }
  if (key == "shove") {
    return IntentType::Shove;
  }
  if (key == "throw") {
    return IntentType::Throw;
  }
  if (key == "grapple") {
    return IntentType::Grapple;
  }
  if (key == "offhand_attack" || key == "offhand") {
    return IntentType::OffhandAttack;
  }
  if (key == "attune") {
    return IntentType::Attune;
  }
  throw Error("unknown intent type");
}

Encounter::Encounter(DiceEngine& dice, EventBus* bus) : dice_(dice), bus_(bus) {}

void Encounter::note(const std::string& text) { log_line(text); }

void Encounter::log_line(const std::string& text) {
  CombatLogLine line;
  line.sequence = static_cast<std::uint64_t>(combat_log_.size() + 1);
  line.text = text;
  combat_log_.push_back(std::move(line));
}

void Encounter::emit_gameplay(GameplayEvent event) const {
  event.sequence = static_cast<std::uint64_t>(gameplay_events_.size() + 1);
  gameplay_events_.push_back(std::move(event));
  if (gameplay_events_.size() > 64) {
    gameplay_events_.erase(gameplay_events_.begin());
  }
}

void Encounter::sync_dice_sound_events() const {
  const auto& log = dice_.log();
  while (dice_sound_seen_ < log.size()) {
    GameplayEvent event;
    event.key = "dice_roll";
    emit_gameplay(std::move(event));
    ++dice_sound_seen_;
  }
}

const std::vector<GameplayEvent>& Encounter::gameplay_events() const {
  sync_dice_sound_events();
  return gameplay_events_;
}

void Encounter::emit_spell_event(SpellEvent event) {
  event.sequence = static_cast<std::uint64_t>(spell_events_.size() + 1);
  spell_events_.push_back(std::move(event));
  if (spell_events_.size() > 128) {
    spell_events_.erase(spell_events_.begin());
  }
}

std::vector<GridPos> Encounter::preview_spell_area(const std::string& spell_id, GridPos origin,
                                                   GridPos aim) const {
  const Spell* spell = find_spell(spell_id);
  if (spell == nullptr || spell->area.empty()) {
    return {};
  }
  const int size = spell->area_size_feet > 0 ? spell->area_size_feet : 5;
  return spell_area_cells(map_, spell->area, origin, aim, size);
}

void Encounter::finish_paused_cast() {
  const Intent intent = paused_cast_;
  paused_cast_ = Intent{};
  if (paused_cast_cancelled_) {
    paused_cast_cancelled_ = false;
    Actor* caster = find_actor(intent.actor_id);
    if (caster != nullptr) {
      caster->action_available = false;
    }
    return;
  }
  paused_cast_resume_ = true;
  submit(intent);
}

void Encounter::recover_ammunition() {
  for (Actor& actor : actors_) {
    if (actor.ammo_spent <= 0) {
      continue;
    }
    const int recovered = actor.ammo_spent / 2;
    actor.ammo_spent = 0;
    if (recovered <= 0) {
      continue;
    }
    bool placed = false;
    for (ItemStack& stack : actor.inventory.items) {
      if (stack.item_id == "arrow" || stack.item_id == "arrows" || stack.item_id == "bolt") {
        stack.quantity += recovered;
        placed = true;
        break;
      }
    }
    if (placed) {
      log_line(actor.name + " recovers " + std::to_string(recovered) + " ammunition");
    }
  }
}

ResolvedSpellVfx Encounter::spell_vfx_for(const std::string& spell_id) const {
  const Spell* spell = find_spell(spell_id);
  if (spell == nullptr) {
    return {};
  }
  return resolve_spell_vfx(*spell);
}

void Encounter::expire_lingers_for(const std::string& caster_id, const std::string& spell_id,
                                   const std::string& reason) {
  std::vector<LingerZone> kept;
  for (LingerZone& zone : linger_zones_) {
    if (zone.caster_id == caster_id && (spell_id.empty() || zone.spell_id == spell_id)) {
      SpellEvent event;
      event.kind = "linger_expire";
      event.caster_id = zone.caster_id;
      event.spell_id = zone.spell_id;
      event.school = zone.school;
      event.linger_id = zone.id;
      event.linger = zone.preset;
      event.area = zone.area;
      event.area_size_feet = zone.area_size_feet;
      event.cells = zone.cells;
      event.point_x = zone.origin.x;
      event.point_y = zone.origin.y;
      event.has_point = true;
      event.concentration = zone.concentration;
      event.outcome = reason;
      emit_spell_event(std::move(event));
    } else {
      kept.push_back(std::move(zone));
    }
  }
  linger_zones_ = std::move(kept);
}

void Encounter::tick_linger_zones() {
  refresh_follow_lingers();
  std::vector<LingerZone> kept;
  for (LingerZone& zone : linger_zones_) {
    if (zone.concentration) {
      kept.push_back(std::move(zone));
      continue;
    }
    if (zone.rounds_remaining > 0) {
      zone.rounds_remaining -= 1;
    }
    if (zone.rounds_remaining <= 0) {
      SpellEvent event;
      event.kind = "linger_expire";
      event.caster_id = zone.caster_id;
      event.spell_id = zone.spell_id;
      event.school = zone.school;
      event.linger_id = zone.id;
      event.linger = zone.preset;
      event.area = zone.area;
      event.area_size_feet = zone.area_size_feet;
      event.cells = zone.cells;
      event.point_x = zone.origin.x;
      event.point_y = zone.origin.y;
      event.has_point = true;
      event.outcome = "duration";
      emit_spell_event(std::move(event));
    } else {
      kept.push_back(std::move(zone));
    }
  }
  linger_zones_ = std::move(kept);
}

void Encounter::refresh_follow_lingers() {
  for (LingerZone& zone : linger_zones_) {
    if (!zone.follow_caster) {
      continue;
    }
    const Actor* caster = find_actor(zone.caster_id);
    if (caster == nullptr) {
      continue;
    }
    zone.origin = caster->position;
    zone.aim = caster->position;
    zone.cells = spell_area_cells(map_, zone.area, zone.origin, zone.aim, zone.area_size_feet);
  }
}

void Encounter::maybe_create_linger(Actor& actor, const Spell& spell, GridPos origin, GridPos aim,
                                    const std::vector<GridPos>& cells) {
  const ResolvedSpellVfx vfx = resolve_spell_vfx(spell);
  const int rounds = linger_rounds_from_duration(spell.duration);
  if (vfx.linger.empty() && !spell.concentration) {
    return;
  }
  if (vfx.linger.empty() && rounds <= 0 && !spell.concentration) {
    return;
  }
  if (vfx.linger.empty() && spell.area.empty() && !spell.concentration) {
    return;
  }
  if (vfx.linger.empty()) {
    return;
  }
  LingerZone zone;
  zone.id = "linger-" + std::to_string(next_linger_id_++);
  zone.caster_id = actor.id;
  zone.spell_id = spell.id;
  zone.school = spell.school;
  zone.preset = vfx.linger;
  zone.area = spell.area.empty() ? "sphere" : spell.area;
  zone.area_size_feet = spell.area_size_feet > 0 ? spell.area_size_feet : 5;
  zone.origin = origin;
  zone.aim = aim;
  zone.follow_caster = spell_is_self_origin(spell);
  zone.concentration = spell.concentration;
  zone.rounds_remaining = spell.concentration ? 0 : std::max(1, rounds);
  zone.cells = cells;
  if (zone.cells.empty()) {
    zone.cells = spell_area_cells(map_, zone.area, origin, aim, zone.area_size_feet);
  }
  linger_zones_.push_back(zone);
  SpellEvent event;
  event.kind = "linger_create";
  event.caster_id = actor.id;
  event.spell_id = spell.id;
  event.school = spell.school;
  event.level = spell.level;
  event.linger_id = zone.id;
  event.linger = zone.preset;
  event.area = zone.area;
  event.area_size_feet = zone.area_size_feet;
  event.cells = zone.cells;
  event.point_x = origin.x;
  event.point_y = origin.y;
  event.has_point = true;
  event.concentration = spell.concentration;
  emit_spell_event(std::move(event));
}

Actor* Encounter::find_actor(const std::string& id) {
  for (Actor& actor : actors_) {
    if (actor.id == id) {
      return &actor;
    }
  }
  return nullptr;
}

const Actor* Encounter::find_actor(const std::string& id) const {
  for (const Actor& actor : actors_) {
    if (actor.id == id) {
      return &actor;
    }
  }
  return nullptr;
}

void Encounter::replace_party_character(const std::string& actor_id, const Character& character) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr || actor->side != Side::Party) {
    throw Error("can only replace a party character");
  }
  const GridPos position = actor->position;
  const WorldPos world = actor->world;
  const ControlOwner control = actor->control;
  const std::string follow = actor->follow_target_id;
  Actor rebuilt = actor_from_character(character, actor_id, position);
  rebuilt.world = world;
  rebuilt.control = control;
  rebuilt.follow_target_id = follow;
  rebuilt.in_combat = actor->in_combat;
  apply_visuals(rebuilt);
  *actor = rebuilt;
  seed_actor_inventory(*actor, character);
  filter_class_spells();
}

void Encounter::apply_leveled_character(const std::string& actor_id, const Character& character,
                                        int xp) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr || actor->side != Side::Party) {
    throw Error("can only level a party character");
  }
  const Inventory inventory = actor->inventory;
  const int copper = actor->copper;
  const int old_max = actor->max_hp;
  replace_party_character(actor_id, character);
  actor = find_actor(actor_id);
  if (actor == nullptr) {
    return;
  }
  actor->inventory = inventory;
  actor->copper = copper;
  actor->xp = xp;
  actor->level = character.level;
  const int gained = std::max(0, actor->max_hp - old_max);
  actor->hp = std::min(actor->max_hp, actor->hp + gained);
  recompute_loadout(*actor, items_, bus_);
  GameplayEvent event;
  event.key = "level_up";
  event.source_id = actor_id;
  event.x_feet = actor->world.x;
  event.y_feet = actor->world.y;
  emit_gameplay(std::move(event));
}

std::vector<Actor> Encounter::party_members() const {
  std::vector<Actor> party;
  for (const Actor& actor : actors_) {
    if (actor.side == Side::Party) {
      party.push_back(actor);
    }
  }
  return party;
}

void Encounter::install_carried_party(const std::vector<Actor>& party, GridPos anchor) {
  std::vector<Actor> enemies;
  for (const Actor& actor : actors_) {
    if (actor.side != Side::Party) {
      enemies.push_back(actor);
    }
  }
  actors_.clear();
  std::vector<GridPos> occupied;
  int slot = 0;
  for (Actor member : party) {
    GridPos preferred = anchor;
    preferred.x += slot % 3;
    preferred.y += slot / 3;
    member.position = nearest_open_cell(map_, preferred, occupied);
    occupied.push_back(member.position);
    member.in_combat = false;
    member.explore_path.clear();
    member.hidden = false;
    sync_world_from_grid(member);
    apply_visuals(member);
    actors_.push_back(std::move(member));
    ++slot;
  }
  for (Actor& enemy : enemies) {
    actors_.push_back(std::move(enemy));
  }
  filter_class_spells();
}

void Encounter::set_actor_hp(const std::string& actor_id, int hp) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr) {
    throw Error("unknown actor");
  }
  actor->hp = hp;
  if (hp <= 0) {
    drop_to_zero(*actor, 0, false);
  } else {
    refresh_death_state(*actor);
  }
}

void Encounter::filter_class_spells() {
  for (Actor& actor : actors_) {
    if (!actor.spellcasting.present || actor.side != Side::Party) {
      continue;
    }
    auto found = classes_.find(lower_copy(actor.class_name));
    if (found == classes_.end()) {
      continue;
    }
    const ClassDef& class_def = found->second;
    std::unordered_set<std::string> allowed;
    for (const auto& level_spells : class_def.spell_list) {
      for (const std::string& spell_id : level_spells.second) {
        allowed.insert(spell_id);
      }
    }
    for (const auto& domain : class_def.domain_spells) {
      if (domain.first > actor.level) {
        continue;
      }
      for (const std::string& spell_id : domain.second) {
        allowed.insert(spell_id);
      }
    }
    std::vector<std::string> kept;
    for (const std::string& spell_id : actor.spellcasting.spells) {
      if (allowed.count(spell_id) != 0) {
        kept.push_back(spell_id);
      }
    }
    actor.spellcasting.spells = std::move(kept);
  }
}

bool Encounter::encounter_cleared() const {
  bool saw_enemy = false;
  for (const Actor& actor : actors_) {
    if (actor.side != Side::Enemy) {
      continue;
    }
    saw_enemy = true;
    if (actor.alive()) {
      return false;
    }
  }
  return saw_enemy;
}

void Encounter::apply_visuals(Actor& actor) {
  if (!actor.is_pc) {
    return;
  }
  const ClassDef* class_def = nullptr;
  auto class_it = classes_.find(lower_copy(actor.class_name));
  if (class_it != classes_.end()) {
    class_def = &class_it->second;
  }
  const RaceDef* race = nullptr;
  auto race_it = races_.find(lower_copy(actor.race));
  if (race_it != races_.end()) {
    race = &race_it->second;
  }
  if (actor.model.empty() && class_def != nullptr && !class_def->model.empty()) {
    actor.model = class_def->model;
  } else if (actor.model.empty() && race != nullptr && !race->model.empty()) {
    actor.model = race->model;
  }
  if (race != nullptr) {
    actor.model_scale = race->model_scale;
    actor.model_width = race->model_width;
    actor.model_tint = race->model_tint;
    if (actor.size.empty()) {
      actor.size = race->size;
    }
  }
  if (class_def != nullptr) {
    actor.model_keep = class_def->model_keep;
    if (actor.model_tint.empty()) {
      actor.model_tint = class_def->model_tint;
    }
  }
  resolve_actor_model(actor, models_, {}, {});
}

const Actor* Encounter::current_actor() const {
  if (!started_ || turn_order_.empty() || finished_ || mode_ != PlayMode::Combat) {
    return nullptr;
  }
  if (turn_index_ < 0 || turn_index_ >= static_cast<int>(turn_order_.size())) {
    return nullptr;
  }
  return find_actor(turn_order_[static_cast<std::size_t>(turn_index_)]);
}

bool Encounter::hostile(const Actor& a, const Actor& b) const {
  if (a.side == Side::Neutral || b.side == Side::Neutral) {
    return false;
  }
  return a.side != b.side;
}

bool Encounter::can_see_placeholder(const Actor& actor) const {
  return actor.conscious();
}

const WeaponAttack* Encounter::find_attack(const Actor& actor,
                                           const std::string& name) const {
  if (name.empty() && !actor.attacks.empty()) {
    return &actor.attacks.front();
  }
  for (const WeaponAttack& attack : actor.attacks) {
    if (attack.name == name) {
      return &attack;
    }
  }
  return nullptr;
}

const Spell* Encounter::find_spell(const std::string& id) const {
  auto found = spells_.find(id);
  if (found == spells_.end()) {
    return nullptr;
  }
  return &found->second;
}

void Encounter::load_from_data_root(const std::string& data_root) {
  load_from_data_root(data_root, "srd51/encounters/sample_skirmish.yaml");
}

void Encounter::load_from_data_root(const std::string& data_root,
                                   const std::string& encounter_relative,
                                   std::uint64_t procedural_seed) {
  std::string load_root = play_data_root(data_root);
  const std::string schema_root =
      resolve_runtime_schema_root(load_root);
  EncounterDef def = load_encounter_file(
      join_path(load_root, encounter_relative),
      join_path(schema_root, "encounter.schema.yaml"));

  generated_dungeon_.reset();
  if (def.procedural.enabled) {
    ProceduralConfig cfg = def.procedural;
    if (cfg.width <= 0) {
      cfg.width = def.width;
    }
    if (cfg.height <= 0) {
      cfg.height = def.height;
    }
    const std::uint64_t base_seed = procedural_seed != 0 ? procedural_seed : dice_.seed();
    const std::uint64_t resolved = resolve_procedural_seed(cfg, base_seed, def.id);
    const std::string creature_schema = join_path(schema_root, "creature.schema.yaml");
    std::vector<ProceduralCreatureEntry> pool;
    for (const std::string& file : cfg.encounter_pool) {
      const Creature c = load_creature_file(join_path(load_root, "srd51/" + file), creature_schema);
      pool.push_back(ProceduralCreatureEntry{file, c.xp, false});
    }
    for (const std::string& file : cfg.boss_pool) {
      const Creature c = load_creature_file(join_path(load_root, "srd51/" + file), creature_schema);
      pool.push_back(ProceduralCreatureEntry{file, c.xp, true});
    }
    GeneratedDungeon dungeon = generate_bsp_dungeon(cfg, resolved, pool);
    apply_generated_dungeon(def, dungeon);
    generated_dungeon_ = std::move(dungeon);
  }

  encounter_id_ = def.id;
  encounter_name_ = def.name;
  region_name_ = def.region.empty() ? def.name : def.region;
  sub_areas_ = def.sub_areas;
  current_sub_area_id_.clear();
  current_sub_area_name_.clear();
  in_interior_ = false;
  active_roof_groups_.clear();
  map_scene_ = def.map_scene;
  immersion_ = def.immersion;
  rest_permission_ = def.rest.empty() ? "short" : def.rest;
  rest_interrupt_ = def.rest_interrupt;
  rest_ = RestState{};
  triggers_ = def.triggers;
  fired_region_triggers_.clear();
  pending_xp_share_ = 0;
  xp_ready_ = false;
  items_ = load_item_catalog(load_root, schema_root);
  data_root_ = load_root;
  {
    const std::filesystem::path sounds_path =
        std::filesystem::path(load_root) / "srd51" / "sounds.yaml";
    const std::filesystem::path sounds_schema =
        std::filesystem::path(schema_root) / "sounds.schema.yaml";
    if (std::filesystem::exists(sounds_path) && file_exists(sounds_schema.string())) {
      sound_map_ = load_sound_map_file(sounds_path.string(), sounds_schema.string());
    }
  }
  models_ = load_model_catalog((std::filesystem::path(load_root) / "srd51").string(), schema_root);
  for (auto& [id, item] : items_.items) {
    (void)id;
    resolve_item_model(item, models_);
  }

  map_ = GridMap{};
  map_.width = def.width;
  map_.height = def.height;
  const std::size_t cell_count =
      static_cast<std::size_t>(def.width) * static_cast<std::size_t>(def.height);
  map_.blocked.assign(cell_count, 0);
  map_.difficult.assign(cell_count, 0);
  map_.elevation.assign(cell_count, 0);
  for (const auto& cell : def.blocked) {
    map_.set_blocked(GridPos{cell.first, cell.second}, true);
  }
  for (const auto& cell : def.difficult) {
    map_.set_difficult(GridPos{cell.first, cell.second}, true);
  }
  for (const auto& cell : def.elevation) {
    map_.set_elevation(GridPos{cell.x, cell.y}, cell.feet);
  }
  base_difficult_ = map_.difficult;
  surfaces_.clear();
  {
    const std::string surf_schema = join_path(schema_root, "surface.schema.yaml");
    auto loaded_defs = load_surfaces_dir(join_path(load_root, "srd51/surfaces"), surf_schema);
    if (loaded_defs.empty()) {
      loaded_defs = default_surface_defs();
    }
    surfaces_.set_definitions(std::move(loaded_defs));
    for (const auto& s : def.surfaces) {
      std::vector<GridPos> scells;
      for (const auto& p : s.cells) {
        scells.push_back(GridPos{p.first, p.second});
      }
      create_surface(s.id, scells, s.duration_rounds, s.save_dc, {});
    }
  }

  actors_.clear();
  creature_loot_.clear();
  npc_defs_.clear();
  const std::string character_schema = join_path(schema_root, "character.schema.yaml");
  const std::string creature_schema = join_path(schema_root, "creature.schema.yaml");
  for (const EncounterSpawn& spawn : def.party) {
    const Character character =
        load_character_file(join_path(load_root, "srd51/" + spawn.file), character_schema);
    Actor spawned = actor_from_character(character, spawn.instance_id, GridPos{spawn.x, spawn.y});
    seed_actor_inventory(spawned, character);
    actors_.push_back(std::move(spawned));
  }
  for (const EncounterSpawn& spawn : def.enemies) {
    Creature creature =
        load_creature_file(join_path(load_root, "srd51/" + spawn.file), creature_schema);
    resolve_creature_model(creature, models_);
    actors_.push_back(
        actor_from_creature(creature, spawn.instance_id, GridPos{spawn.x, spawn.y}));
    if (!creature.loot_table.empty()) {
      creature_loot_[spawn.instance_id] = creature.loot_table;
    } else {
      creature_loot_[spawn.instance_id] = creature.id;
    }
  }
  const std::string npc_schema = join_path(schema_root, "npc.schema.yaml");
  for (const EncounterNpc& spawn : def.npcs) {
    NpcDef npc =
        load_npc_file(join_path(load_root, "srd51/" + spawn.file), npc_schema, creature_schema,
                      load_root);
    resolve_npc_model(npc, models_);
    actors_.push_back(actor_from_npc(npc, spawn.instance_id, GridPos{spawn.x, spawn.y}));
    npc_defs_[spawn.instance_id] = npc;
  }
  data_root_ = load_root;
  load_narrative_content(load_root, schema_root);
  restore_npc_runtime();
  refresh_npc_hostility();

  spells_.clear();
  const std::string spell_schema = join_path(schema_root, "spell.schema.yaml");
  const std::filesystem::path spell_dir = std::filesystem::path(load_root) / "srd51" / "spells";
  if (std::filesystem::exists(spell_dir)) {
    for (const auto& entry : std::filesystem::directory_iterator(spell_dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
        continue;
      }
      Spell spell = load_spell_file(entry.path().string(), spell_schema);
      spells_[spell.id] = std::move(spell);
    }
  }

  containers_.clear();
  drops_.clear();
  next_drop_ = 1;
  for (const EncounterContainer& placed : def.containers) {
    ContainerState container;
    container.id = placed.id;
    container.name = placed.name;
    container.loot_table = placed.loot_table;
    container.scene_node = placed.scene_node;
    container.x = placed.x;
    container.y = placed.y;
    container.throwable = placed.throwable;
    container.item = placed.item;
    containers_.push_back(std::move(container));
  }
  for (Actor& actor : actors_) {
    if (actor.side == Side::Party && !actor.inventory.items.empty()) {
      recompute_loadout(actor, items_, bus_);
    }
  }

  ambient_ = def.ambient;
  join_radius_feet_ = 30;
  notice_radius_feet_ = 35;
  const std::string rules_path = resolve_rules_path(load_root);
  const std::string rules_schema = join_path(schema_root, "rules.schema.yaml");
  if (std::filesystem::exists(rules_path)) {
    rules_ = load_rules_file(rules_path, rules_schema);
    join_radius_feet_ = rules_.combat_join_radius_feet;
    notice_radius_feet_ = rules_.notice_radius_feet;
  }
  classes_.clear();
  const std::string class_schema = join_path(schema_root, "class.schema.yaml");
  const std::filesystem::path class_dir = std::filesystem::path(load_root) / "srd51" / "classes";
  if (file_exists(class_schema) && std::filesystem::exists(class_dir)) {
    for (const auto& entry : std::filesystem::directory_iterator(class_dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
        continue;
      }
      ClassDef def = load_class_file(entry.path().string(), class_schema);
      resolve_class_model(def, models_);
      classes_[lower_copy(def.name)] = def;
    }
  }
  for (Actor& actor : actors_) {
    if (actor.side != Side::Party) {
      continue;
    }
    auto found = classes_.find(lower_copy(actor.class_name));
    if (found == classes_.end()) {
      continue;
    }
    if (actor.armor_proficiencies.empty()) {
      actor.armor_proficiencies = found->second.armor_proficiencies;
    }
    if (actor.weapon_proficiencies.empty()) {
      actor.weapon_proficiencies = found->second.weapon_proficiencies;
    }
    if (!actor.inventory.items.empty()) {
      recompute_loadout(actor, items_, bus_);
    }
  }
  races_.clear();
  const std::string race_schema = join_path(schema_root, "race.schema.yaml");
  const std::filesystem::path race_dir = std::filesystem::path(load_root) / "srd51" / "races";
  if (file_exists(race_schema) && std::filesystem::exists(race_dir)) {
    for (const auto& entry : std::filesystem::directory_iterator(race_dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
        continue;
      }
      RaceDef race = load_race_file(entry.path().string(), race_schema);
      resolve_race_model(race, models_);
      std::string key = lower_copy(race.id);
      const auto dot = key.rfind('.');
      if (dot != std::string::npos) {
        key = key.substr(dot + 1);
      }
      races_[key] = std::move(race);
    }
  }
  for (Actor& actor : actors_) {
    apply_visuals(actor);
  }
  filter_class_spells();
  for (Actor& actor : actors_) {
    if (actor.slots_remaining.empty() && actor.spellcasting.present) {
      auto found = classes_.find(lower_copy(actor.spellcasting.present ? "" : ""));
      (void)found;
    }
    if (actor.slots_remaining.empty() ||
        (actor.slots_remaining.size() == 1 && actor.slots_remaining[0] == 0)) {
      // filled below from class tables when a sheet omits slots
    }
  }
  for (Actor& actor : actors_) {
    std::string class_key;
    if (actor.has_feature("arcane_recovery")) {
      class_key = "wizard";
    } else if (actor.has_feature("channel_divinity") || actor.has_feature("disciple_of_life")) {
      class_key = "cleric";
    } else if (actor.has_feature("second_wind")) {
      class_key = "fighter";
    }
    auto found = classes_.find(class_key);
    if (found != classes_.end() && actor.spellcasting.present &&
        (actor.slots_remaining.size() <= 1)) {
      actor.slots_remaining = spell_slots_for_class(found->second, actor.level);
      actor.spellcasting.slots = actor.slots_remaining;
    }
    if (actor.slots_max.empty() || actor.slots_max.size() <= 1) {
      actor.slots_max = actor.slots_remaining;
    }
  }
  if (def.join_radius_feet >= 0) {
    join_radius_feet_ = def.join_radius_feet;
  }
  if (def.notice_radius_feet >= 0) {
    notice_radius_feet_ = def.notice_radius_feet;
  }
  load_hazards(def);
  load_area_doors(def);

  lights_.clear();
  const std::string light_schema = join_path(schema_root, "light.schema.yaml");
  int light_index = 0;
  for (const EncounterLight& placed : def.lights) {
    LightSource source;
    source.id = placed.id.empty() ? ("light-" + std::to_string(++light_index)) : placed.id;
    source.kind = placed.kind.empty() ? "torch" : placed.kind;
    source.position = cell_center_feet(GridPos{placed.x, placed.y});
    source.bright_feet = placed.bright_feet;
    source.dim_feet = placed.dim_feet;
    std::string light_file = placed.file;
    if (light_file.empty()) {
      light_file = "srd51/lights/" + source.kind + ".yaml";
    }
    const std::string light_path = join_path(load_root, light_file);
    if (std::filesystem::exists(light_path) && file_exists(light_schema)) {
      const LightDef catalog = load_light_file(light_path, light_schema);
      if (source.bright_feet <= 0) {
        source.bright_feet = catalog.bright_feet;
      }
      if (source.dim_feet <= 0) {
        source.dim_feet = catalog.dim_feet;
      }
      if (source.kind.empty()) {
        source.kind = catalog.kind;
      }
    }
    if (source.bright_feet <= 0) {
      source.bright_feet = source.kind == "brazier" ? 30 : 20;
    }
    if (source.dim_feet <= 0) {
      source.dim_feet = source.kind == "brazier" ? 30 : 20;
    }
    lights_.push_back(std::move(source));
  }
  party_explored_.assign(static_cast<std::size_t>(map_.width * map_.height), 0);
  sync_all_world_from_grid();
}

void Encounter::start() {
  number_duplicate_enemies(actors_);
  if (actors_.empty()) {
    throw Error("encounter has no actors");
  }
  mode_ = PlayMode::Combat;
  combat_from_exploration_ = false;
  for (Actor& actor : actors_) {
    actor.in_combat = actor.side != Side::Neutral;
    sync_world_from_grid(actor);
  }
  std::vector<Combatant> combatants;
  for (const Actor& actor : actors_) {
    if (actor.side == Side::Neutral) {
      continue;
    }
    Combatant combatant{actor.id, actor.abilities.dexterity};
    combatant.advantage = actor.has_feature("feral_instinct");
    combatants.push_back(combatant);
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
  round_ = 1;
  turn_index_ = 0;
  started_ = true;
  finished_ = false;
  winner_.clear();
  emit_runtime_signal("combat.started");
  refresh_zone_center();
  update_party_fog();
  determine_surprise();
  for (Actor& actor : actors_) {
    actor.legendary_remaining = actor.legendary_max;
  }
  lair_used_this_round_ = false;
  legendary_window_open_ = false;
  legendary_window_ended_id_.clear();
  begin_turn();
}

void Encounter::refresh_death_state(Actor& actor) {
  if (actor.hp > 0) {
    remove_condition(actor.conditions, Condition::Unconscious);
    remove_condition(actor.conditions, Condition::Stable);
    actor.death_successes = 0;
    actor.death_failures = 0;
  }
}

void Encounter::begin_turn() {
  check_finished();
  if (finished_ || mode_ != PlayMode::Combat || turn_order_.empty()) {
    return;
  }
  if (turn_index_ < 0 || turn_index_ >= static_cast<int>(turn_order_.size())) {
    turn_index_ = 0;
  }
  if (turn_order_.empty()) {
    return;
  }
  Actor* actor = find_actor(turn_order_[static_cast<std::size_t>(turn_index_)]);
  if (actor == nullptr) {
    throw Error("turn order references a missing actor");
  }

  if (actor->joins_on_round > round_) {
    close_legendary_window_and_advance();
    return;
  }
  actor->joins_on_round = 0;
  emit_runtime_signal("combat.turn_started", actor->id);
  actor->reaction_available = true;
  actor->dodging = false;
  actor->disengaged = false;
  actor->action_available = true;
  actor->bonus_available = true;
  actor->bonus_spell_cast_this_turn = false;
  actor->leveled_spell_cast_this_turn = false;
  actor->attacks_remaining = attacks_per_action(*actor);
  actor->sneak_attack_used = false;
  actor->reckless = false;
  actor->divine_strike_used = false;
  actor->countercharm_active = false;
  actor->chill_touch_lock = false;
  if (actor->acid_arrow_pending > 0) {
    const int pending = actor->acid_arrow_pending;
    actor->acid_arrow_pending = 0;
    apply_damage(*actor, pending, DamageType::Acid, false, actor->id);
  }
  actor->movement_remaining = encumbered_speed(*actor);
  actor->shield_bonus = 0;
  actor->legendary_remaining = actor->legendary_max;
  legendary_window_open_ = false;
  legendary_window_ended_id_.clear();
  if (turn_index_ == 0) {
    maybe_lair_at_round_start();
    if (finished_) {
      return;
    }
  }

  if (!actor->alive()) {
    end_turn();
    return;
  }
  apply_surface_effect_to(*actor);
  if (!actor->alive()) {
    end_turn();
    return;
  }
  tick_spell_effects(*actor);
  apply_linger_effects();
  if (has_condition(actor->conditions, Condition::Grappled) ||
      has_condition(actor->conditions, Condition::Restrained) || actor->exhaustion >= 5) {
    actor->movement_remaining = 0;
  } else if (actor->exhaustion >= 2 || actor->slowed) {
    actor->movement_remaining /= 2;
  }
  if (actor->hasted) {
    actor->movement_remaining += actor->speed;
    actor->attacks_remaining += 1;
  }
  if (has_condition(actor->conditions, Condition::Incapacitated) ||
      has_condition(actor->conditions, Condition::Paralyzed) ||
      has_condition(actor->conditions, Condition::Stunned)) {
    actor->action_available = false;
    actor->bonus_available = false;
  }

  if (actor->hp <= 0 && actor->is_pc &&
      !has_condition(actor->conditions, Condition::Stable)) {
    DiceExpr expr;
    expr.count = 1;
    expr.sides = 20;
    dice_.begin_roll_group(actor->id);
    dice_.set_roll_label("Death save");
    const RollResult rolled = dice_.roll(expr);
    const int natural = rolled.dice.front();
    std::string save_log = actor->name + " death save d20=" + std::to_string(natural);
    if (natural == 20) {
      actor->hp = 1;
      refresh_death_state(*actor);
      remove_condition(actor->conditions, Condition::Incapacitated);
      actor->action_available = true;
      actor->bonus_available = true;
      save_log += " — regain 1 HP";
    } else if (natural == 1) {
      actor->death_failures += 2;
      save_log += " — two failures (" + std::to_string(actor->death_failures) + ")";
    } else if (natural >= 10) {
      actor->death_successes += 1;
      save_log += " — success (" + std::to_string(actor->death_successes) + ")";
    } else {
      actor->death_failures += 1;
      save_log += " — failure (" + std::to_string(actor->death_failures) + ")";
    }
    log_line(save_log);
    dice_.tag_last(natural >= 10 || natural == 20 ? "Death save succeeded" : "Death save failed");
    dice_.end_roll_group();
    if (actor->death_failures >= 3) {
      add_condition(actor->conditions, Condition::Dead);
      log_line(actor->name + " dies");
    } else if (actor->death_successes >= 3) {
      add_condition(actor->conditions, Condition::Stable);
      log_line(actor->name + " stabilizes");
    }
    if (actor->hp <= 0) {
      end_turn();
      return;
    }
  } else if (actor->hp <= 0) {
    log_line(actor->name + " is unconscious and skips the turn");
    end_turn();
    return;
  }

  if (actor->surprised && round_ == 1) {
    log_line(actor->name + " is surprised and cannot act this turn");
    actor->action_available = false;
    actor->bonus_available = false;
    actor->movement_remaining = 0;
    actor->surprised = false;
    end_turn();
    return;
  }

  log_line("Round " + std::to_string(round_) + ": " + actor->name + "'s turn");
}

void Encounter::end_turn() {
  if (finished_ || turn_order_.empty()) {
    return;
  }
  const Actor* ended = current_actor();
  legendary_window_open_ = true;
  legendary_window_ended_id_ = ended == nullptr ? std::string() : ended->id;
  maybe_legendary_actions(ended);
  maybe_lair_action(ended);
  if (finished_) {
    legendary_window_open_ = false;
    legendary_window_ended_id_.clear();
    return;
  }
  if (player_legendary_pending(ended)) {
    return;
  }
  close_legendary_window_and_advance();
}

void Encounter::check_finished() {
  bool party_alive = false;
  bool enemy_alive = false;
  for (const Actor& actor : actors_) {
    if (!actor.alive()) {
      continue;
    }
    if (actor.side == Side::Party && (actor.hp > 0 || actor.is_pc)) {
      if (actor.hp > 0 || !has_condition(actor.conditions, Condition::Dead)) {
        if (actor.alive() && (actor.hp > 0 || actor.is_pc)) {
          party_alive = party_alive || actor.hp > 0 ||
                        (actor.is_pc && actor.death_failures < 3);
        }
      }
    }
    if (actor.side == Side::Enemy && actor.hp > 0) {
      enemy_alive = true;
    }
  }
  // Recompute more clearly.
  party_alive = false;
  enemy_alive = false;
  for (const Actor& actor : actors_) {
    if (actor.side == Side::Party) {
      if (actor.alive() && (actor.hp > 0 || (actor.is_pc && actor.death_failures < 3 &&
                                             !has_condition(actor.conditions, Condition::Dead)))) {
        party_alive = true;
      }
    } else if (actor.side == Side::Enemy && actor.hp > 0 && actor.alive()) {
      enemy_alive = true;
    }
  }
  if (combat_from_exploration_ && mode_ == PlayMode::Combat) {
    enemy_alive = false;
    bool party_in_zone = false;
    for (const Actor& actor : actors_) {
      if (actor.side == Side::Enemy && actor.in_combat && actor.hp > 0 && actor.alive()) {
        enemy_alive = true;
      }
      if (actor.side == Side::Party && actor.in_combat && actor.alive() &&
          (actor.hp > 0 || (actor.is_pc && actor.death_failures < 3 &&
                            !has_condition(actor.conditions, Condition::Dead)))) {
        party_in_zone = true;
      }
    }
    if (!party_alive) {
      finished_ = true;
      winner_ = "enemy";
      log_line("The party is defeated");
      return;
    }
    if (!enemy_alive) {
      log_line("No hostiles remain in the combat zone");
      recover_ammunition();
      award_pending_xp();
      enter_exploration_after_combat();
      return;
    }
    (void)party_in_zone;
    return;
  }

  if (!party_alive) {
    finished_ = true;
    winner_ = "enemy";
    log_line("The party is defeated");
    emit_runtime_signal("combat.ended", winner_);
  } else if (!enemy_alive) {
    finished_ = true;
    winner_ = "party";
    award_pending_xp();
    log_line("The party is victorious");
    emit_runtime_signal("combat.ended", winner_);
  }
}

bool Encounter::trigger_enabled(const std::string& kind) const {
  if (triggers_.empty()) {
    return kind == "notice" || kind == "attack";
  }
  for (const EncounterTrigger& trigger : triggers_) {
    if (trigger.kind == kind) {
      return true;
    }
  }
  return false;
}

void Encounter::evaluate_region_triggers() {
  if (mode_ == PlayMode::Combat || triggers_.empty()) {
    return;
  }
  for (std::size_t idx = 0; idx < triggers_.size(); ++idx) {
    const EncounterTrigger& trigger = triggers_[idx];
    if (trigger.kind != "region") {
      continue;
    }
    const std::string key =
        trigger.id.empty() ? ("region:" + std::to_string(idx)) : trigger.id;
    if (fired_region_triggers_.count(key) > 0) {
      continue;
    }
    for (const Actor& actor : actors_) {
      if (actor.side != Side::Party || !actor.conscious()) {
        continue;
      }
      const GridPos cell = actor.in_combat ? actor.position : feet_to_cell(actor.world);
      if (cell.x >= trigger.x && cell.y >= trigger.y && cell.x < trigger.x + trigger.width &&
          cell.y < trigger.y + trigger.height) {
        fired_region_triggers_.insert(key);
        log_line("A party member crosses " + (trigger.id.empty() ? trigger.kind : trigger.id));
        emit_runtime_signal("areas.trigger_fired", trigger.id.empty() ? trigger.kind : trigger.id);
        enter_combat("region");
        return;
      }
    }
  }
}

void Encounter::award_pending_xp() {
  pending_xp_share_ = party_xp_share(actors_);
  xp_ready_ = pending_xp_share_ > 0;
  if (xp_ready_) {
    for (Actor& actor : actors_) {
      if (actor.side == Side::Party) {
        actor.xp += pending_xp_share_;
      }
    }
    log_line("Each party member gains " + std::to_string(pending_xp_share_) + " XP");
  }
}

IntentResult Encounter::reject(const std::string& error) const {
  IntentResult result;
  result.ok = false;
  result.error = error;
  return result;
}

PathQuery Encounter::path_query_for(const Actor& actor, GridPos goal) const {
  PathQuery query;
  query.start = actor.position;
  query.goal = goal;
  query.movement_remaining = actor.movement_remaining;
  query.speed = actor.speed;
  query.prone = has_condition(actor.conditions, Condition::Prone);
  query.ignore_difficult = actor.has_feature("lands_stride") || actor.free_movement;
  for (const Actor& other : actors_) {
    if (other.id == actor.id || !other.alive()) {
      continue;
    }
    auto size_rank = [](const std::string& size) {
      const std::string key = size;
      if (key == "Tiny") return 0;
      if (key == "Small") return 1;
      if (key == "Large") return 3;
      if (key == "Huge") return 4;
      if (key == "Gargantuan") return 5;
      return 2;
    };
    const bool nimble = actor.has_trait("halfling_nimbleness") || actor.has_trait("Halfling Nimbleness");
    if (hostile(actor, other) && other.hp > 0) {
      if (nimble && size_rank(other.size) > size_rank(actor.size)) {
        query.ally_occupied.push_back(other.position);
      } else {
        query.occupied.push_back(other.position);
      }
    } else if (!hostile(actor, other) && other.hp > 0) {
      query.ally_occupied.push_back(other.position);
    }
  }
  if (has_condition(actor.conditions, Condition::Frightened) &&
      !actor.fear_source_id.empty()) {
    const Actor* source = find_actor(actor.fear_source_id);
    if (source != nullptr && can_see(actor, *source)) {
      query.fear_source = source->position;
    }
  }
  return query;
}

std::vector<std::pair<GridPos, int>> Encounter::reachable(
    const std::string& actor_id) const {
  const Actor* actor = find_actor(actor_id);
  if (actor == nullptr) {
    return {};
  }
  return reachable_cells(map_, path_query_for(*actor, actor->position));
}

IntentResult Encounter::submit(const Intent& intent) {
  if (!started_) {
    return reject("encounter has not started");
  }
  if (finished_) {
    return reject("encounter is finished");
  }
  if (pending_.active) {
    if (intent.type == IntentType::React) {
      return resolve_reaction(intent, true);
    }
    if (intent.type == IntentType::DeclineReaction) {
      return resolve_reaction(intent, false);
    }
    return reject("a reaction is pending");
  }
  if (rest_.active && intent.type != IntentType::RestReady &&
      intent.type != IntentType::RestDecline && intent.type != IntentType::RestCancel &&
      intent.type != IntentType::RestHitDice && intent.type != IntentType::ClaimControl &&
      intent.type != IntentType::SelectLeader) {
    return reject("a rest is pending");
  }
  if (intent.type == IntentType::ClaimControl) {
    return resolve_claim_control(intent);
  }
  if (intent.type == IntentType::SelectLeader) {
    return resolve_select_leader(intent);
  }
  Actor* actor = find_actor(intent.actor_id);
  if (actor == nullptr) {
    return reject("unknown actor");
  }
  const IntentResult allowed = authorize_intent(*actor, intent);
  if (!allowed.ok) {
    return allowed;
  }

  const bool roaming = !actor->in_combat;
  if (roaming) {
    if (!actor->conscious() && intent.type != IntentType::EndTurn &&
        intent.type != IntentType::RestReady && intent.type != IntentType::RestDecline &&
        intent.type != IntentType::RestCancel && intent.type != IntentType::RestHitDice) {
      return reject("actor cannot act");
    }
    switch (intent.type) {
      case IntentType::ExploreMove:
      case IntentType::Move: {
        Intent walk = intent;
        walk.type = IntentType::ExploreMove;
        if (intent.type == IntentType::Move && !intent.world_destination) {
          walk.world_destination = false;
        }
        return resolve_explore_move(*actor, walk);
      }
      case IntentType::SetFollow:
        return resolve_set_follow(*actor, intent);
      case IntentType::Hide:
        return resolve_hide(*actor, true);
      case IntentType::Unhide:
        return resolve_hide(*actor, false);
      case IntentType::ShortRest:
        return resolve_short_rest(*actor, intent);
      case IntentType::LongRest:
        return resolve_long_rest(*actor, intent);
      case IntentType::SpendHitDie:
        return resolve_spend_hit_die(*actor, intent);
      case IntentType::RestReady:
        return resolve_rest_ready(*actor, intent);
      case IntentType::RestDecline:
        return resolve_rest_decline(*actor, intent);
      case IntentType::RestCancel:
        return resolve_rest_cancel(*actor, intent);
      case IntentType::RestHitDice:
        return resolve_rest_hit_dice(*actor, intent);
      case IntentType::ArcaneRecovery:
        return resolve_arcane_recovery(*actor, intent);
      case IntentType::OpenContainer:
        return resolve_open_container(*actor, intent);
      case IntentType::OpenDoor:
        return resolve_open_door(*actor, intent);
      case IntentType::CloseDoor:
        return resolve_close_door(*actor, intent);
      case IntentType::TakeItem:
        return resolve_take_item(*actor, intent);
      case IntentType::EquipItem:
        return resolve_equip(*actor, intent);
      case IntentType::UnequipItem:
        return resolve_unequip(*actor, intent);
      case IntentType::UseItem:
        return resolve_use_item(*actor, intent);
      case IntentType::TransferItem:
        return resolve_transfer_item(*actor, intent);
      case IntentType::PickupDrop:
        return resolve_pickup_drop(*actor, intent);
      case IntentType::StartDialogue:
        return resolve_start_dialogue(*actor, intent);
      case IntentType::ChooseDialogue:
        return resolve_choose_dialogue(*actor, intent);
      case IntentType::EndDialogue:
        return resolve_end_dialogue(*actor, intent);
      case IntentType::ShopBuy:
        return resolve_shop_buy(*actor, intent);
      case IntentType::ShopSell:
        return resolve_shop_sell(*actor, intent);
      case IntentType::GiveGold:
        return resolve_give_gold(*actor, intent);
      case IntentType::CloseShop:
        return resolve_close_shop(*actor, intent);
      case IntentType::Search:
        return resolve_search(*actor, intent);
      case IntentType::DisarmTrap:
        return resolve_disarm_trap(*actor, intent);
      case IntentType::Throw:
      case IntentType::Attack:
      case IntentType::CastSpell: {
        // BG3 starts combat for hostile actions only. A heal, buff, or other
        // non-hostile cast out of combat resolves without pulling anyone in.
        if (intent.type == IntentType::CastSpell && mode_ != PlayMode::Combat) {
          const Spell* spell = find_spell(intent.action_id);
          bool hostile_cast = false;
          if (spell != nullptr) {
            std::vector<std::string> targets;
            if (!intent.target_id.empty()) targets.push_back(intent.target_id);
            for (const std::string& id : intent.missile_targets) targets.push_back(id);
            for (const std::string& id : intent.bless_targets) targets.push_back(id);
            bool saw_target = false;
            for (const std::string& id : targets) {
              const Actor* target = find_actor(id);
              if (target == nullptr) continue;
              saw_target = true;
              if (hostile(*actor, *target)) hostile_cast = true;
            }
            if (!saw_target) {
              const std::string resolution = lower_copy(spell->resolution);
              hostile_cast = !spell->damage.empty() || resolution == "spell_attack" ||
                             resolution == "save" || resolution == "auto";
            }
          }
          if (!hostile_cast) {
            const bool action_before = actor->action_available;
            const bool bonus_before = actor->bonus_available;
            IntentResult cast = resolve_cast(*actor, intent);
            // Exploration is not turn-based, so a friendly cast must not spend the next combat action.
            actor->action_available = action_before;
            actor->bonus_available = bonus_before;
            return cast;
          }
        }
        if (mode_ != PlayMode::Combat) {
          enter_combat(intent.type == IntentType::Throw ? "throw" : intent.type == IntentType::Attack ? "attack" : "spell");
        }
        if (!actor->in_combat) {
          join_combatant(*actor, intent.type == IntentType::Throw ? "throw" : intent.type == IntentType::Attack ? "attack" : "spell");
        }
        if (!intent.target_id.empty()) {
          Actor* target = find_actor(intent.target_id);
          if (target != nullptr && !target->in_combat) {
            join_combatant(*target, "targeted");
          }
        }
        if (actor->in_combat && current_actor() != nullptr &&
            current_actor()->id == actor->id) {
          if (intent.type == IntentType::Throw) {
            return resolve_throw(*actor, intent);
          }
          if (intent.type == IntentType::Attack) {
            return resolve_attack(*actor, intent, false);
          }
          return resolve_cast(*actor, intent);
        }
        IntentResult joined;
        joined.ok = true;
        return joined;
      }
      default:
        return reject("actor is not in combat");
    }
  }

  if (mode_ != PlayMode::Combat) {
    return reject("combat is not active");
  }
  if (intent.type == IntentType::LegendaryAction) {
    return resolve_legendary_action(*actor, intent);
  }
  if (legendary_window_open_) {
    if (intent.type == IntentType::EndTurn && actor->legendary_max > 0 &&
        actor->control.is_player()) {
      close_legendary_window_and_advance();
      IntentResult result;
      result.ok = true;
      return result;
    }
    return reject("legendary actions resolve at the end of another creature's turn");
  }
  if (intent.type == IntentType::SmokeClear) {
    for (Actor& other : actors_) {
      if (other.side == Side::Enemy && other.alive()) {
        other.hp = 0;
        add_condition(other.conditions, Condition::Dead);
        note_kill(other.id);
      }
    }
    for (Actor& other : actors_) {
      if (other.side == Side::Party) {
        other.hp = other.max_hp;
        other.death_failures = 0;
        other.death_successes = 0;
        other.conditions.clear();
      }
    }
    check_finished();
    IntentResult cleared;
    cleared.ok = true;
    return cleared;
  }
  const Actor* current = current_actor();
  if (current == nullptr || current->id != actor->id) {
    return reject("it is not this actor's turn");
  }
  if (!actor->conscious() && intent.type != IntentType::EndTurn) {
    return reject("actor cannot act");
  }

  switch (intent.type) {
    case IntentType::Move:
      return resolve_move(*actor, intent);
    case IntentType::Attack:
      return resolve_attack(*actor, intent, false);
    case IntentType::CastSpell:
      return resolve_cast(*actor, intent);
    case IntentType::Dash:
      return resolve_dash(*actor);
    case IntentType::Disengage:
      return resolve_disengage(*actor);
    case IntentType::Dodge:
      return resolve_dodge(*actor);
    case IntentType::Help:
      return resolve_help(*actor, intent);
    case IntentType::Ready:
      return resolve_ready(*actor);
    case IntentType::Shove:
      return resolve_shove(*actor, intent);
    case IntentType::Throw:
      return resolve_throw(*actor, intent);
    case IntentType::Grapple:
      return resolve_grapple(*actor, intent);
    case IntentType::OffhandAttack:
      return resolve_offhand(*actor, intent);
    case IntentType::Attune:
      return resolve_attune(*actor, intent);
    case IntentType::SpendInspiration:
      return resolve_inspiration(*actor, false);
    case IntentType::GrantInspiration:
      return resolve_inspiration(*actor, true);
    case IntentType::Jump:
    case IntentType::Climb:
    case IntentType::Swim:
    case IntentType::Fall:
      return resolve_travel(*actor, intent);
    case IntentType::BreathWeapon:
      return resolve_breath_weapon(*actor, intent);
    case IntentType::SmokeClear: {
      for (Actor& other : actors_) {
        if (other.side == Side::Enemy && other.alive()) {
          other.hp = 0;
          add_condition(other.conditions, Condition::Dead);
          note_kill(other.id);
        }
      }
      for (Actor& other : actors_) {
        if (other.side == Side::Party) {
          other.hp = other.max_hp;
          remove_condition(other.conditions, Condition::Dead);
          remove_condition(other.conditions, Condition::Unconscious);
        }
      }
      check_finished();
      IntentResult cleared;
      cleared.ok = true;
      return cleared;
    }
    case IntentType::UseFeature:
      return resolve_feature(*actor, intent);
    case IntentType::SecondWind:
      return resolve_second_wind(*actor);
    case IntentType::ActionSurge:
      return resolve_action_surge(*actor);
    case IntentType::ChannelDivinity:
      return resolve_channel_divinity(*actor);
    case IntentType::Hide:
      return resolve_hide(*actor, true);
    case IntentType::Unhide:
      return resolve_hide(*actor, false);
    case IntentType::Stand:
      return resolve_stand(*actor);
    case IntentType::UseItem:
      return resolve_use_item(*actor, intent);
    case IntentType::OpenDoor:
      return resolve_open_door(*actor, intent);
    case IntentType::CloseDoor:
      return resolve_close_door(*actor, intent);
    case IntentType::EquipItem:
      if (intent.slot == "weapon_set") return resolve_equip(*actor, intent);
      return reject("inventory management is blocked during combat");
    case IntentType::OpenContainer:
    case IntentType::TakeItem:
    case IntentType::UnequipItem:
    case IntentType::TransferItem:
    case IntentType::PickupDrop:
    case IntentType::ShopBuy:
    case IntentType::ShopSell:
    case IntentType::GiveGold:
    case IntentType::CloseShop:
      return reject("inventory management is blocked during combat");
    case IntentType::StartDialogue:
    case IntentType::ChooseDialogue:
    case IntentType::EndDialogue:
      return reject("dialogue is only available outside initiative");
    case IntentType::Search:
      return resolve_search(*actor, intent);
    case IntentType::DisarmTrap:
      return resolve_disarm_trap(*actor, intent);
    case IntentType::Rage: {
      if (!actor->has_feature("rage") || actor->rage_remaining <= 0) {
        return reject("Rage is not available");
      }
      if (!actor->bonus_available) {
        return reject("no bonus action remaining");
      }
      actor->bonus_available = false;
      actor->rage_remaining -= 1;
      actor->raging = true;
      apply_rage_resistance(*actor);
      log_line(actor->name + " enters a rage");
      IntentResult result;
      result.ok = true;
      return result;
    }
    case IntentType::RecklessAttack: {
      if (!actor->has_feature("reckless_attack")) {
        return reject("Reckless Attack is not available");
      }
      actor->reckless = true;
      log_line(actor->name + " attacks recklessly");
      IntentResult result;
      result.ok = true;
      return result;
    }
    case IntentType::LayOnHands: {
      if (!actor->has_feature("lay_on_hands") || actor->lay_on_hands_remaining <= 0) {
        return reject("Lay on Hands is not available");
      }
      if (!actor->action_available) {
        return reject("no action remaining");
      }
      Actor* target = find_actor(intent.target_id.empty() ? actor->id : intent.target_id);
      if (target == nullptr) {
        return reject("invalid Lay on Hands target");
      }
      actor->action_available = false;
      const int heal = std::min(actor->lay_on_hands_remaining, std::max(1, target->max_hp - target->hp));
      actor->lay_on_hands_remaining -= heal;
      apply_healing(*target, heal, actor->id);
      log_line(actor->name + " uses Lay on Hands");
      IntentResult result;
      result.ok = true;
      return result;
    }
    case IntentType::BardicInspiration: {
      if (!actor->has_feature("bardic_inspiration") || actor->inspiration_die <= 0) {
        return reject("Bardic Inspiration is not available");
      }
      if (!actor->bonus_available) {
        return reject("no bonus action remaining");
      }
      Actor* target = find_actor(intent.target_id);
      if (target == nullptr) {
        return reject("invalid inspiration target");
      }
      actor->bonus_available = false;
      target->inspiration_die = actor->level >= 5 ? 8 : 6;
      log_line(actor->name + " inspires " + target->name);
      IntentResult result;
      result.ok = true;
      return result;
    }
    case IntentType::StunningStrike: {
      if (!actor->has_feature("stunning_strike") || actor->ki_remaining <= 0) {
        return reject("Stunning Strike is not available");
      }
      actor->stunning_strike_armed = true;
      log_line(actor->name + " readies Stunning Strike");
      IntentResult result;
      result.ok = true;
      return result;
    }
    case IntentType::LegendaryAction:
      return resolve_legendary_action(*actor, intent);
    case IntentType::EndTurn: {
      log_line(actor->name + " ends the turn");
      end_turn();
      IntentResult result;
      result.ok = true;
      return result;
    }
    case IntentType::ExploreMove:
    case IntentType::SelectLeader:
    case IntentType::ClaimControl:
    case IntentType::SetFollow:
    case IntentType::ShortRest:
    case IntentType::LongRest:
    case IntentType::SpendHitDie:
    case IntentType::ArcaneRecovery:
      return reject("that intent is only available while roaming");
    case IntentType::React:
    case IntentType::DeclineReaction:
      return reject("no reaction is pending");
  }
  return reject("unknown intent");
}

IntentResult Encounter::resolve_stand(Actor& actor) {
  if (!has_condition(actor.conditions, Condition::Prone)) {
    return reject("actor is not prone");
  }
  const int cost = actor.speed / 2;
  if (actor.movement_remaining < cost) {
    return reject("not enough movement to stand");
  }
  actor.movement_remaining -= cost;
  remove_condition(actor.conditions, Condition::Prone);
  log_line(actor.name + " stands up");
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_move(Actor& actor, const Intent& intent) {
  if (!map_.in_bounds(intent.destination)) {
    return reject("destination is out of bounds");
  }
  PathQuery query = path_query_for(actor, intent.destination);
  const PathResult path = find_path(map_, query);
  if (!path.ok) {
    return reject("no legal path to destination");
  }
  paused_move_.active = true;
  paused_move_.mover_id = actor.id;
  paused_move_.steps = path.steps;
  paused_move_.next_index = 0;
  paused_move_.cost_feet = path.cost_feet;
  paused_move_.destination = intent.destination;
  paused_move_.step_reactions_resolved = false;
  continue_paused_move();
  GameplayEvent event;
  event.key = "move";
  event.source_id = actor.id;
  event.x_feet = actor.world.x;
  event.y_feet = actor.world.y;
  emit_gameplay(std::move(event));
  refresh_follow_lingers();
  IntentResult result;
  result.ok = true;
  result.needs_reaction = pending_.active;
  return result;
}

void Encounter::resolve_opportunity_attacks(Actor& mover, GridPos from, GridPos to) {
  if (mover.disengaged || !mover.conscious()) {
    return;
  }
  for (Actor& reactor : actors_) {
    if (!hostile(mover, reactor) || !reactor.conscious() || !reactor.reaction_available) {
      continue;
    }
    const WeaponAttack* melee = nullptr;
    for (const WeaponAttack& attack : reactor.attacks) {
      if (attack.kind == "melee" || attack.kind == "melee_or_ranged") {
        melee = &attack;
        break;
      }
    }
    if (melee == nullptr) {
      continue;
    }
    const int reach = melee->reach_feet > 0 ? melee->reach_feet : 5;
    const bool was_in = grid_distance_feet(reactor.position, from) <= reach;
    const bool stays_in = grid_distance_feet(reactor.position, to) <= reach;
    if (was_in && !stays_in && can_see(reactor, mover)) {
      if (offer_or_take_opportunity(reactor, mover, from, to)) {
        return;
      }
      if (!mover.conscious()) {
        return;
      }
    }
  }
}

bool Encounter::adjacent_hostile(const Actor& actor) const {
  for (const Actor& other : actors_) {
    if (hostile(actor, other) && other.conscious() &&
        grid_distance_feet(actor.position, other.position) <= 5) {
      return true;
    }
  }
  return false;
}

RollMode Encounter::attack_roll_mode(const Actor& attacker, const Actor& target,
                                     const WeaponAttack& attack,
                                     bool spell_attack) const {
  bool advantage = false;
  bool disadvantage = false;

  if (has_condition(attacker.conditions, Condition::Prone)) {
    disadvantage = true;
  }
  if (has_condition(attacker.conditions, Condition::Poisoned)) {
    disadvantage = true;
  }
  if (has_condition(attacker.conditions, Condition::Frightened) &&
      !attacker.fear_source_id.empty()) {
    const Actor* source = find_actor(attacker.fear_source_id);
    if (source != nullptr && can_see(attacker, *source)) {
      disadvantage = true;
    }
  }
  if (has_condition(target.conditions, Condition::Prone)) {
    if (grid_distance_feet(attacker.position, target.position) <= 5) {
      advantage = true;
    } else {
      disadvantage = true;
    }
  }
  if (has_condition(target.conditions, Condition::Unconscious) ||
      has_condition(target.conditions, Condition::Paralyzed) ||
      has_condition(target.conditions, Condition::Stunned) ||
      has_condition(target.conditions, Condition::Restrained) ||
      has_condition(target.conditions, Condition::Blinded)) {
    advantage = true;
  }
  if (has_condition(attacker.conditions, Condition::Blinded) ||
      has_condition(attacker.conditions, Condition::Restrained) ||
      has_condition(attacker.conditions, Condition::Exhaustion) && attacker.exhaustion >= 3) {
    disadvantage = true;
  }
  if (has_condition(attacker.conditions, Condition::Invisible)) {
    advantage = true;
  }
  if (attacker.inspiration_armed) {
    advantage = true;
  }
  if (attacker.mockery_disadvantage) {
    disadvantage = true;
  }
  if (attacker.has_trait("Sunlight Sensitivity") && light_at_actor(attacker) == LightLevel::Bright) {
    disadvantage = true;
  }
  if (has_condition(target.conditions, Condition::Invisible) || target.blurred) {
    disadvantage = true;
  }
  const bool target_dodge_blocked =
      has_condition(target.conditions, Condition::Incapacitated) ||
      has_condition(target.conditions, Condition::Paralyzed) ||
      has_condition(target.conditions, Condition::Stunned) ||
      has_condition(target.conditions, Condition::Unconscious) ||
      has_condition(target.conditions, Condition::Grappled) ||
      has_condition(target.conditions, Condition::Restrained);
  if (target.dodging && !target_dodge_blocked && can_see(target, attacker)) {
    disadvantage = true;
  }

  const LightLevel target_light = light_at_actor(target);
  const int sight_feet = grid_distance_feet(attacker.position, target.position);
  const bool blindsight = attacker.blindsight_feet > 0 && sight_feet <= attacker.blindsight_feet;
  const bool target_invisible = has_condition(target.conditions, Condition::Invisible);
  const bool attacker_sees =
      blindsight || (!target_invisible && can_see(attacker, target));
  const bool target_sees = can_see(target, attacker);
  if (!blindsight && target_light == LightLevel::Darkness && attacker.darkvision_feet < sight_feet) {
    disadvantage = true;
  }
  if (!attacker_sees) {
    disadvantage = true;
  }
  if (!target_sees) {
    advantage = true;
  }
  if (attacker.guided) {
    advantage = true;
  }

  const bool ranged = attack.kind == "ranged" ||
                      (spell_attack && attack.kind != "melee") ||
                      (attack.kind == "melee_or_ranged" &&
                       grid_distance_feet(attacker.position, target.position) > 5);
  if (ranged && adjacent_hostile(attacker)) {
    disadvantage = true;
  }
  if (!spell_attack && attack.kind == "ranged" && attack.range_normal > 0) {
    const int dist = grid_distance_feet(attacker.position, target.position);
    if (dist > attack.range_normal) {
      disadvantage = true;
    }
  }
  if (attacker.reckless) {
    advantage = true;
  }
  if (target.reckless) {
    advantage = true;
  }
  if (attacker.has_trait("Pack Tactics")) {
    for (const Actor& ally : actors_) {
      if (ally.id != attacker.id && !hostile(attacker, ally) && ally.conscious() &&
          grid_distance_feet(ally.position, target.position) <= 5) {
        advantage = true;
        break;
      }
    }
  }
  if (flanking_advantage(attacker, target)) {
    advantage = true;
  }
  if (target.guiding_bolt) {
    advantage = true;
  }
  if (!attacker.armor_proficient) {
    disadvantage = true;
  }
  return combine_mode(advantage, disadvantage);
}

int Encounter::roll_damage_notation(const std::string& notation, bool critical) {
  DiceExpr expr = parse_dice(notation);
  if (critical) {
    expr.count *= 2;
  }
  if (dice_.last_entry() == nullptr || dice_.last_entry()->label != "Damage") {
    dice_.set_roll_label(critical ? "Critical damage" : "Damage");
  }
  RollResult rolled = dice_.roll(expr);
  int total = rolled.total;
  return total;
}

int Encounter::roll_weapon_damage(const Actor& attacker, const WeaponAttack& attack, bool critical) {
  DiceExpr expr = parse_dice(attack.damage);
  if (critical) {
    expr.count *= 2;
    if (attacker.has_feature("brutal_critical")) {
      expr.count += attacker.level >= 17 ? 3 : (attacker.level >= 13 ? 2 : 1);
    }
  }
  dice_.set_roll_label(critical ? "Critical damage" : "Damage");
  RollResult rolled = dice_.roll(expr);
  int total = rolled.total;
  const bool great = attacker.fighting_style == "great_weapon_fighting" ||
                     attacker.fighting_style == "great weapon fighting";
  const bool heavy_die = attack.damage.find("d10") != std::string::npos ||
                         attack.damage.find("d12") != std::string::npos ||
                         attack.damage.find("2d6") != std::string::npos;
  if (great && attack.kind != "ranged" && heavy_die) {
    for (int face : rolled.dice) {
      if (face <= 2) {
        const int reroll = dice_.roll_die(expr.sides);
        total += reroll - face;
      }
    }
    log_line(attacker.name + " rerolls Great Weapon Fighting dice");
  }
  return total;
}

void Encounter::drop_to_zero(Actor& target, int leftover, bool critical) {
  if (leftover >= target.max_hp) {
    target.hp = 0;
    add_condition(target.conditions, Condition::Dead);
    if (target.is_pc) {
      add_condition(target.conditions, Condition::Unconscious);
    }
    end_concentration(target, "died");
    log_line(target.name + (target.is_pc ? " dies from instant death" : " drops to 0 HP and dies"));
    GameplayEvent death;
    death.key = "death";
    death.target_id = target.id;
    death.x_feet = target.world.x;
    death.y_feet = target.world.y;
    emit_gameplay(std::move(death));
    maybe_drop_loot(target);
    note_kill(target.id);
    capture_npc_runtime();
    return;
  }
  target.hp = 0;
  if (critical) {
    apply_lingering_injury(target);
  }
  if (!target.is_pc) {
    add_condition(target.conditions, Condition::Dead);
    end_concentration(target, "died");
    log_line(target.name + " drops to 0 HP and dies");
    GameplayEvent death;
    death.key = "death";
    death.target_id = target.id;
    death.x_feet = target.world.x;
    death.y_feet = target.world.y;
    emit_gameplay(std::move(death));
    maybe_drop_loot(target);
    note_kill(target.id);
    capture_npc_runtime();
    return;
  }
  add_condition(target.conditions, Condition::Unconscious);
  add_condition(target.conditions, Condition::Prone);
  add_condition(target.conditions, Condition::Incapacitated);
  end_concentration(target, "incapacitated");
  target.death_successes = 0;
  target.death_failures = 0;
  log_line(target.name + " drops to 0 HP and falls unconscious");
  (void)critical;
}

void Encounter::apply_damage(Actor& target, int amount, DamageType type, bool critical,
                             const std::string& source_id) {
  int raw = amount;
  if (bus_ != nullptr) {
    GameEvent event;
    event.type = EventType::DamageRoll;
    event.source_id = source_id;
    event.value = raw;
    event.dice = &dice_;
    bus_->emit(event);
    raw = event.value;
  }
  if (target.has_feature("uncanny_dodge") && target.reaction_available && raw > 0) {
    target.reaction_available = false;
    raw /= 2;
    log_line(target.name + " uses Uncanny Dodge");
  }
  if (bus_ != nullptr) {
    GameEvent taken;
    taken.type = EventType::DamageTaken;
    taken.source_id = source_id;
    taken.target_id = target.id;
    taken.value = raw;
    bus_->emit(taken);
    raw = taken.value;
  }
  int applied = apply_defenses(raw, type, target.defenses);
  std::string mitigation;
  const Actor* source = source_id.empty() ? nullptr : find_actor(source_id);
  const bool magical_strike =
      source != nullptr && source->has_feature("ki_empowered_strikes") &&
      (type == DamageType::Bludgeoning || type == DamageType::Piercing || type == DamageType::Slashing);
  if (magical_strike && applied < raw && has_damage_type(target.defenses.resistances, type) &&
      !has_damage_type(target.defenses.immunities, type)) {
    applied = raw;
  }
  if (has_damage_type(target.defenses.immunities, type)) {
    mitigation = "immune";
  } else if (applied < raw && has_damage_type(target.defenses.resistances, type)) {
    mitigation = "resistance";
  } else if (applied > raw && has_damage_type(target.defenses.vulnerabilities, type)) {
    mitigation = "vulnerability";
  }
  dice_.tag_group({}, damage_type_name(type), mitigation);
  if (target.has_trait("Relentless Endurance") && !target.relentless_used && target.hp - applied <= 0 &&
      applied < target.max_hp) {
    target.relentless_used = true;
    target.hp = 1;
    log_line(target.name + " uses Relentless Endurance");
    return;
  }
  if (rules_.massive_damage && applied >= std::max(1, target.max_hp / 2) && target.hp > 0) {
    CheckRequest shock;
    shock.scores = target.abilities;
    shock.ability = Ability::Constitution;
    shock.dc = 15;
    shock.level = target.level;
    shock.proficient = target.proficient_in_save(Ability::Constitution);
    CheckResult save = saving_throw(dice_, shock, bus_);
    apply_save_auras(target, save);
    target.last_save_failed = !save.success;
    target.last_save_natural = save.natural;
    target.last_save_total = save.total;
    target.last_save_dc = save.dc;
    if (!save.success) {
      log_line(target.name + " fails a massive damage save");
      applied = std::max(applied, target.hp);
    }
  }
  std::string damage_log = target.name + " takes " + std::to_string(applied) + " " +
                           damage_type_name(type) + " damage";
  if (applied != raw) {
    damage_log += " (from " + std::to_string(raw) + ")";
  }
  log_line(damage_log);
  {
    GameplayEvent event;
    event.key = "damage";
    event.source_id = source_id;
    event.target_id = target.id;
    event.damage_type = damage_type_name(type);
    event.x_feet = target.world.x;
    event.y_feet = target.world.y;
    emit_gameplay(std::move(event));
  }

  if (target.hp <= 0 && target.is_pc && target.alive()) {
    if (applied <= 0) {
      return;
    }
    remove_condition(target.conditions, Condition::Stable);
    if (applied >= target.max_hp) {
      add_condition(target.conditions, Condition::Dead);
      log_line(target.name + " dies from instant death");
      GameplayEvent death;
      death.key = "death";
      death.target_id = target.id;
      death.x_feet = target.world.x;
      death.y_feet = target.world.y;
      emit_gameplay(std::move(death));
      return;
    }
    target.death_failures += critical ? 2 : 1;
    log_line(target.name + " suffers " + std::string(critical ? "two death save failures" : "a death save failure") + " from damage");
    if (target.death_failures >= 3) {
      add_condition(target.conditions, Condition::Dead);
      log_line(target.name + " dies");
      GameplayEvent death;
      death.key = "death";
      death.target_id = target.id;
      death.x_feet = target.world.x;
      death.y_feet = target.world.y;
      emit_gameplay(std::move(death));
    }
    return;
  }

  if (applied > 0 && target.reaction_available && target.conscious()) {
    bool rebuke = false;
    for (const std::string& id : target.spellcasting.spells) {
      if (id == "srd51.hellish_rebuke") {
        rebuke = true;
      }
    }
    Actor* source = find_actor(source_id);
    if (rebuke && source != nullptr && should_prompt(target)) {
      pending_.active = true;
      pending_.reactor_id = target.id;
      pending_.kind = "hellish_rebuke";
      pending_.trigger_id = source->id;
      log_line(target.name + " can cast Hellish Rebuke");
    } else if (rebuke && source != nullptr && !hellish_resolving_) {
      hellish_resolving_ = true;
      target.reaction_available = false;
      apply_damage(*source, dice_.roll("2d10").total, DamageType::Fire, false, target.id);
      hellish_resolving_ = false;
      log_line(target.name + " casts Hellish Rebuke");
    }
  }
  int hp_damage = applied;
  if (hp_damage > 0 && target.temp_hp > 0) {
    const int absorbed = std::min(target.temp_hp, hp_damage);
    target.temp_hp -= absorbed;
    hp_damage -= absorbed;
  }
  if (hp_damage >= target.hp && hp_damage > 0) {
    const int leftover = hp_damage - target.hp;
    drop_to_zero(target, leftover, critical);
  } else if (hp_damage > 0) {
    target.hp -= hp_damage;
  }
  check_concentration_after_damage(target, applied);
}

void Encounter::apply_healing(Actor& target, int amount, const std::string& source_id) {
  if (!target.alive()) {
    log_line(target.name + " cannot be healed");
    return;
  }
  if (target.chill_touch_lock) {
    log_line(target.name + " cannot regain hit points");
    return;
  }
  const int before = target.hp;
  target.hp = std::min(target.max_hp, target.hp + std::max(0, amount));
  refresh_death_state(target);
  if (before <= 0 && target.hp > 0) {
    remove_condition(target.conditions, Condition::Incapacitated);
  }
  const Actor* healer = find_actor(source_id);
  log_line((healer != nullptr ? healer->name : source_id) + " heals " + target.name + " for " +
           std::to_string(target.hp - before) + " HP");
  GameplayEvent event;
  event.key = "heal";
  event.source_id = source_id;
  event.target_id = target.id;
  event.x_feet = target.world.x;
  event.y_feet = target.world.y;
  emit_gameplay(std::move(event));
}

void Encounter::resolve_weapon_hit(Actor& attacker, Actor& target,
                                   const WeaponAttack& attack, bool opportunity) {
  bool protection_disadvantage = protection_pending_accept_;
  protection_pending_accept_ = false;
  if (!protection_disadvantage) {
  for (Actor& protector : actors_) {
    if (protector.id == target.id || hostile(protector, target) || !protector.conscious()) {
      continue;
    }
    const bool style = protector.fighting_style == "protection" || protector.fighting_style == "Protection";
    if (!style || !protector.reaction_available || grid_distance_feet(protector.position, target.position) > 5) {
      continue;
    }
    const ItemStack* shield = find_stack(protector.inventory, protector.inventory.equipped.off_hand);
    const ItemDef* shield_def = shield == nullptr ? nullptr : find_item(items_, shield->item_id);
    if (shield_def == nullptr || shield_def->armor_category != "shield") {
      continue;
    }
    if (should_prompt(protector)) {
      pending_.active = true;
      pending_.reactor_id = protector.id;
      pending_.kind = "protection";
      pending_.trigger_id = attacker.id;
      pending_.attack_name = attack.name;
      paused_hit_.active = true;
      paused_hit_.attacker_id = attacker.id;
      paused_hit_.target_id = target.id;
      paused_hit_.attack = attack;
      paused_hit_.opportunity = opportunity;
      log_line(protector.name + " can use Protection");
      return;
    }
    protector.reaction_available = false;
    protection_disadvantage = true;
    log_line(protector.name + " imposes disadvantage with Protection");
    break;
  }
  }
  if (attack.kind == "ranged") {
    bool carried_ammo = false;
    bool spent = false;
    for (ItemStack& stack : attacker.inventory.items) {
      if (stack.item_id == "arrow" || stack.item_id == "bolt" || stack.item_id == "arrows") {
        carried_ammo = true;
        if (stack.quantity > 0) {
          stack.quantity -= 1;
          attacker.ammo_spent += 1;
          spent = true;
          break;
        }
      }
    }
    if (carried_ammo && !spent) {
      log_line(attacker.name + " has no ammunition");
      return;
    }
  }
  const int hg_mod = high_ground_modifier(attacker, target);
  const int bonus = weapon_attack_bonus(attacker, attack) + hg_mod;
  RollMode mode = attack_roll_mode(attacker, target, attack, false);
  if (protection_disadvantage) {
    mode = combine_mode(mode == RollMode::Advantage, true);
  }
  attacker.mockery_disadvantage = false;
  attacker.guided = false;
  attacker.hidden = false;
  DiceExpr expr;
  expr.count = 1;
  expr.sides = 20;
  expr.modifier = bonus;
  expr.mode = mode;
  dice_.begin_roll_group(attacker.id);
  dice_.set_roll_label("Attack");
  RollResult rolled = dice_.roll(expr);
  target.guiding_bolt = false;
  int natural = rolled.dice.front();
  if (attacker.has_trait("Lucky") && !attacker.lucky_ready) {
    attacker.lucky_remaining = 3;
    attacker.lucky_ready = true;
  }
  if (natural == 1 && attacker.lucky_remaining > 0) {
    attacker.lucky_remaining -= 1;
    rolled = dice_.roll(expr);
    natural = rolled.dice.front();
    log_line(attacker.name + " rerolls a 1 with Lucky");
  }
  int total = rolled.total;
  if (attacker.inspiration_armed) {
    attacker.inspiration_armed = false;
  }
  if (bus_ != nullptr) {
    GameEvent event;
    event.type = EventType::AttackRoll;
    event.source_id = attacker.id;
    event.value = total;
    event.dice = &dice_;
    bus_->emit(event);
    total = event.value;
  }
  if (!attacker.blessed_by.empty()) {
    dice_.set_roll_label("Bless");
    total += dice_.roll("1d4").total;
  }
  const int crit_on = attacker.has_feature("improved_critical") ? 19 : 20;
  const bool fumble = natural == 1;
  const int ac = effective_armor_class(attacker, target, false);
  const bool natural_crit = natural >= crit_on;
  const bool hit = !fumble && (natural_crit || total >= ac);
  const bool helpless_close =
      (has_condition(target.conditions, Condition::Paralyzed) ||
       has_condition(target.conditions, Condition::Unconscious)) &&
      grid_distance_feet(attacker.position, target.position) <= 5;
  const bool crit = hit && (natural_crit || helpless_close);

  if (hit && offer_or_take_shield(target, attacker, total, natural, opportunity, attack)) {
    dice_.end_roll_group();
    return;
  }

  std::string attack_log = attacker.name +
                           (opportunity ? " opportunity-attacks " : " attacks ") +
                           target.name + " with " + attack.name + ": d20=" +
                           std::to_string(natural) + "+" + std::to_string(bonus) + "=" +
                           std::to_string(total) + " vs AC " + std::to_string(ac);
  if (hg_mod > 0) {
    attack_log += " (+" + std::to_string(hg_mod) + " high ground)";
  } else if (hg_mod < 0) {
    attack_log += " (" + std::to_string(hg_mod) + " low ground)";
  }
  const Cover log_cover = cover_from_obstacles(map_, attacker.position, target.position);
  if (log_cover == Cover::Half) {
    attack_log += " (half cover +2)";
  } else if (log_cover == Cover::ThreeQuarters) {
    attack_log += " (three-quarters cover +5)";
  }
  if (mode == RollMode::Advantage) {
    attack_log += " (advantage)";
  } else if (mode == RollMode::Disadvantage) {
    attack_log += has_condition(attacker.conditions, Condition::Prone)
                      ? " (disadvantage: attacker prone)"
                      : " (disadvantage)";
  }
  attack_log += hit ? " HIT" : " MISS";
  if (crit && hit) {
    attack_log += " CRIT";
  }
  log_line(attack_log);
  std::string attack_outcome;
  if (crit && hit) {
    attack_outcome = "Critical!";
  } else if (hit) {
    attack_outcome = "Hit vs AC " + std::to_string(ac);
  } else {
    attack_outcome = "Miss";
  }
  dice_.tag_group(attack_outcome);
  {
    GameplayEvent attack_event;
    attack_event.key = "attack";
    attack_event.source_id = attacker.id;
    attack_event.target_id = target.id;
    attack_event.weapon = attack.name;
    attack_event.damage_type = damage_type_name(attack.damage_type);
    attack_event.x_feet = attacker.world.x;
    attack_event.y_feet = attacker.world.y;
    emit_gameplay(attack_event);
    GameplayEvent outcome;
    outcome.key = hit ? (crit ? "crit" : "hit") : "miss";
    outcome.source_id = attacker.id;
    outcome.target_id = target.id;
    outcome.weapon = attack.name;
    outcome.damage_type = damage_type_name(attack.damage_type);
    outcome.x_feet = target.world.x;
    outcome.y_feet = target.world.y;
    emit_gameplay(std::move(outcome));
  }

  if (!hit) {
    dice_.end_roll_group();
    return;
  }
  int damage = roll_weapon_damage(attacker, attack, crit);
  damage += rage_damage_bonus(attacker);
  damage += favored_enemy_bonus(attacker, target);
  bool ally_adjacent = false;
  for (const Actor& ally : actors_) {
    if (ally.id != attacker.id && ally.side == attacker.side && ally.conscious() &&
        grid_distance_feet(ally.position, target.position) <= 5) {
      ally_adjacent = true;
      break;
    }
  }
  dice_.set_roll_label(crit ? "Sneak Attack crit" : "Sneak Attack");
  damage += sneak_attack_bonus(attacker, target, attack, mode == RollMode::Advantage, ally_adjacent,
                               dice_, crit, mode == RollMode::Disadvantage);
  if (attacker.branding_smite_armed) {
    attacker.branding_smite_armed = false;
    dice_.set_roll_label("Branding Smite");
    damage += dice_.roll(crit ? "4d6" : "2d6").total;
    remove_condition(target.conditions, Condition::Invisible);
    log_line(target.name + " is limned by Branding Smite");
  }
  if (attacker.has_feature("divine_strike") && !attacker.divine_strike_used) {
    attacker.divine_strike_used = true;
    dice_.set_roll_label(crit ? "Divine Strike crit" : "Divine Strike");
    damage += dice_.roll(crit ? "2d8" : "1d8").total;
  }
  if (attacker.has_feature("divine_smite") && attack.kind != "ranged") {
    for (int slot = 1; slot < static_cast<int>(attacker.slots_remaining.size()); ++slot) {
      if (attacker.slots_remaining[static_cast<std::size_t>(slot)] > 0) {
        attacker.slots_remaining[static_cast<std::size_t>(slot)] -= 1;
        DiceExpr smite;
        smite.count = crit ? 4 : 2;
        smite.sides = 8;
        dice_.set_roll_label(crit ? "Divine Smite crit" : "Divine Smite");
        const int radiant = dice_.roll(smite).total;
        apply_damage(target, radiant, DamageType::Radiant, crit, attacker.id);
        log_line(attacker.name + " uses Divine Smite");
        break;
      }
    }
  }
  if (bus_ != nullptr) {
    GameEvent event;
    event.type = EventType::DamageRoll;
    event.source_id = attacker.id;
    event.target_id = target.id;
    event.value = damage;
    event.dice = &dice_;
    if (attacker.raging) {
      event.tag = "rage";
    }
    bus_->emit(event);
    damage = event.value;
  }
  if (attacker.has_trait("Sneak Attack") || attacker.has_trait("Surprise Attack")) {
    if (target.surprised) {
      dice_.set_roll_label("Surprise Attack");
      damage += dice_.roll("2d6").total;
    }
  }
  if (attacker.has_trait("Martial Advantage") && ally_adjacent) {
    dice_.set_roll_label("Martial Advantage");
    damage += dice_.roll("2d6").total;
  }
  if (crit && attacker.has_trait("Savage Attacks")) {
    dice_.set_roll_label("Savage Attacks");
    damage += dice_.roll(attack.damage).total / std::max(1, parse_dice(attack.damage).count);
  }
  apply_damage(target, damage, attack.damage_type, crit, attacker.id);
  apply_on_hit_rider(attacker, target, attack);
  dice_.end_roll_group();
  if (attacker.has_trait("Rampage") && !target.alive()) {
    attacker.movement_remaining += std::max(5, attacker.speed / 2);
    attacker.bonus_available = true;
  }
  if (target.has_trait("Undead Fortitude") && target.hp <= 0 && attack.damage_type != DamageType::Radiant && !crit) {
    CheckRequest fort;
    fort.scores = target.abilities;
    fort.ability = Ability::Constitution;
    fort.dc = 5 + std::max(0, damage);
    fort.level = target.level;
    CheckResult save = saving_throw(dice_, fort, bus_);
    apply_save_auras(target, save);
    target.last_save_failed = !save.success;
    target.last_save_natural = save.natural;
    target.last_save_total = save.total;
    target.last_save_dc = save.dc;
    if (save.success) {
      remove_condition(target.conditions, Condition::Dead);
      target.hp = 1;
      log_line(target.name + " uses Undead Fortitude");
    }
  }
  if (attacker.stunning_strike_armed && attacker.ki_remaining > 0 && target.conscious()) {
    attacker.ki_remaining -= 1;
    attacker.stunning_strike_armed = false;
    CheckRequest request;
    request.scores = target.abilities;
    request.ability = Ability::Constitution;
    request.dc = 8 + attacker.proficiency() + attacker.abilities.modifier(Ability::Wisdom);
    request.level = target.level;
    request.proficient = target.proficient_in_save(Ability::Constitution);
    CheckResult save = saving_throw(dice_, request, bus_);
    apply_save_auras(target, save);
    target.last_save_failed = !save.success;
    target.last_save_natural = save.natural;
    target.last_save_total = save.total;
    target.last_save_dc = save.dc;
    if (!save.success) {
      add_condition(target.conditions, Condition::Incapacitated);
      log_line(target.name + " is stunned by Stunning Strike");
    }
  }
}

IntentResult Encounter::resolve_attack(Actor& actor, const Intent& intent,
                                       bool opportunity) {
  (void)opportunity;
  if (!actor.action_available && actor.attacks_remaining <= 0) {
    return reject("no action remaining");
  }
  if (actor.attacks_remaining <= 0) {
    actor.attacks_remaining = attacks_per_action(actor);
  }
  Actor* target = find_actor(intent.target_id);
  if (target == nullptr || !target->alive()) {
    return reject("invalid target");
  }
  if (!hostile(actor, *target)) {
    return reject("target is not hostile");
  }
  const WeaponAttack* attack = find_attack(actor, intent.action_id);
  if (attack == nullptr) {
    return reject("unknown attack");
  }
  if (cover_from_obstacles(map_, actor.position, target->position) == Cover::Total) {
    return reject("target has total cover (no line of sight)");
  }
  const int dist = grid_distance_feet(actor.position, target->position);
  const bool melee = attack->kind == "melee" ||
                     (attack->kind == "melee_or_ranged" && dist <= attack->reach_feet);
  if (melee) {
    if (dist > attack->reach_feet) {
      return reject("target is out of melee reach");
    }
  } else {
    const int max_range = attack->range_long > 0 ? attack->range_long : attack->range_normal;
    if (max_range > 0 && dist > max_range) {
      return reject("target is out of range");
    }
  }
  actor.attacks_remaining -= 1;
  if (actor.attacks_remaining <= 0) {
    actor.action_available = false;
  }
  resolve_weapon_hit(actor, *target, *attack, false);
  actor.mockery_disadvantage = false;
  if (combat_from_exploration_ && !target->in_combat) {
    join_combatant(*target, "targeted");
  }
  check_finished();
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_dash(Actor& actor) {
  int bonus_move = encumbered_speed(actor);
  if (has_condition(actor.conditions, Condition::Grappled) ||
      has_condition(actor.conditions, Condition::Restrained) || actor.exhaustion >= 5) {
    bonus_move = 0;
  } else if (actor.exhaustion >= 2 || actor.slowed) {
    bonus_move /= 2;
  }
  if (actor.has_feature("cunning_action") && actor.bonus_available && !actor.action_available) {
    actor.bonus_available = false;
    actor.movement_remaining += bonus_move;
    log_line(actor.name + " takes the Dash action as a bonus action (Cunning Action)");
    IntentResult result;
    result.ok = true;
    return result;
  }
  if (!actor.action_available) {
    return reject("no action remaining");
  }
  actor.action_available = false;
  actor.movement_remaining += bonus_move;
  log_line(actor.name + " takes the Dash action");
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_disengage(Actor& actor) {
  const bool nimble = actor.has_trait("Nimble Escape") || actor.has_feature("cunning_action");
  if (nimble && actor.bonus_available && !actor.action_available) {
    actor.bonus_available = false;
    actor.disengaged = true;
    log_line(actor.name + " takes the Disengage action as a bonus action (Nimble Escape)");
    IntentResult result;
    result.ok = true;
    return result;
  }
  if (nimble && actor.bonus_available) {
    actor.bonus_available = false;
    actor.disengaged = true;
    log_line(actor.name + " takes the Disengage action as a bonus action (Nimble Escape)");
    IntentResult result;
    result.ok = true;
    return result;
  }
  if (!actor.action_available) {
    return reject("no action remaining");
  }
  actor.action_available = false;
  actor.disengaged = true;
  log_line(actor.name + " takes the Disengage action");
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_dodge(Actor& actor) {
  if (!actor.action_available) {
    return reject("no action remaining");
  }
  actor.action_available = false;
  actor.dodging = true;
  log_line(actor.name + " takes the Dodge action");
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_second_wind(Actor& actor) {
  if (!actor.has_feature("second_wind") || !actor.second_wind_available) {
    return reject("Second Wind is not available");
  }
  if (!actor.bonus_available) {
    return reject("no bonus action remaining");
  }
  actor.bonus_available = false;
  actor.second_wind_available = false;
  const int healing = dice_.roll("1d10").total + actor.level;
  apply_healing(actor, healing, actor.id);
  log_line(actor.name + " uses Second Wind");
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_breath_weapon(Actor& actor, const Intent& intent) {
  if (!actor.has_trait("breath_weapon") && !actor.has_trait("Breath Weapon")) {
    return reject("Breath Weapon is not available");
  }
  if (!actor.breath_weapon_available) {
    return reject("Breath Weapon has already been used");
  }
  if (!actor.action_available) {
    return reject("no action remaining");
  }
  GridPos aim = intent.aim;
  if (!intent.target_id.empty()) {
    const Actor* target = find_actor(intent.target_id);
    if (target != nullptr) {
      aim = target->position;
    }
  }
  if (!map_.in_bounds(aim)) {
    return reject("breath weapon aim is invalid");
  }
  actor.action_available = false;
  actor.breath_weapon_available = false;
  const int dice_count = actor.level >= 16 ? 5 : (actor.level >= 11 ? 4 : (actor.level >= 6 ? 3 : 2));
  const int dc = 8 + actor.abilities.modifier(Ability::Constitution) + actor.proficiency();
  log_line(actor.name + " uses Breath Weapon");
  for (Actor& victim : actors_) {
    if (victim.id == actor.id || !victim.alive()) {
      continue;
    }
    if (!in_cone(actor.position, aim, victim.position, 15)) {
      continue;
    }
    CheckRequest request;
    request.scores = victim.abilities;
    request.ability = Ability::Dexterity;
    request.dc = dc;
    request.level = victim.level;
    request.proficient = victim.proficient_in_save(Ability::Dexterity);
    request.source_id = victim.id;
    CheckResult save = saving_throw(dice_, request, bus_);
    apply_save_auras(victim, save);
    victim.last_save_failed = !save.success;
    victim.last_save_natural = save.natural;
    victim.last_save_total = save.total;
    victim.last_save_dc = save.dc;
    int damage = dice_.roll(std::to_string(dice_count) + "d6").total;
    if (save.success) {
      damage /= 2;
    }
    log_line(victim.name + " DEX save vs Breath Weapon: " + std::to_string(save.total) + " vs DC " +
             std::to_string(dc) + (save.success ? " SUCCESS" : " FAIL"));
    if (damage > 0) {
      apply_damage(victim, damage, DamageType::Fire, false, actor.id);
    }
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_cast(Actor& actor, const Intent& intent) {
  if (!actor.armor_proficient) {
    return reject("cannot cast spells while wearing armor without proficiency");
  }
  const Spell* spell = find_spell(intent.action_id);
  if (spell == nullptr) {
    return reject("unknown spell");
  }
  bool knows = false;
  for (const std::string& id : actor.spellcasting.spells) {
    if (id == spell->id) {
      knows = true;
      break;
    }
  }
  if (!knows) {
    return reject("actor does not know that spell");
  }
  if (!paused_cast_resume_) {
    for (Actor& reactor : actors_) {
      if (!hostile(actor, reactor) || !reactor.conscious() || !reactor.reaction_available) {
        continue;
      }
      bool knows_counter = false;
      for (const std::string& id : reactor.spellcasting.spells) {
        if (id == "srd51.counterspell") {
          knows_counter = true;
        }
      }
      if (!knows_counter || grid_distance_feet(reactor.position, actor.position) > 60) {
        continue;
      }
      if (should_prompt(reactor)) {
        pending_.active = true;
        pending_.reactor_id = reactor.id;
        pending_.kind = "counterspell";
        pending_.trigger_id = actor.id;
        paused_cast_ = intent;
        log_line(reactor.name + " can cast Counterspell");
        IntentResult waiting;
        waiting.ok = true;
        waiting.needs_reaction = true;
        return waiting;
      }
    }
  }
  paused_cast_resume_ = false;
  if (intent.ritual && mode_ == PlayMode::Combat) {
    return reject("ritual casting takes 10 minutes and cannot be used in combat");
  }
  const bool bonus = is_bonus_casting(*spell);
  if (bonus) {
    if (!actor.bonus_available) {
      return reject("no bonus action remaining");
    }
    if (actor.leveled_spell_cast_this_turn) {
      return reject("cannot cast a bonus-action spell on the same turn as a leveled spell");
    }
  } else {
    if (!actor.action_available) {
      return reject("no action remaining");
    }
    if (actor.bonus_spell_cast_this_turn && spell->level > 0) {
      return reject("only a cantrip can be cast after a bonus-action spell this turn");
    }
  }
  int slot_level = 0;
  if (spell->level > 0 && !(intent.ritual && spell->ritual)) {
    slot_level = choose_slot_level(actor, *spell, intent.slot_level);
    if (static_cast<int>(actor.slots_remaining.size()) <= slot_level ||
        actor.slots_remaining[static_cast<std::size_t>(slot_level)] <= 0) {
      return reject("no spell slot remaining");
    }
  }

  const std::string resolution = lower_copy(spell->resolution);
  const int range_feet = parse_range_feet(*spell);
  const std::string damage_notation = current_spell_damage(actor, *spell, slot_level);
  const std::string area_kind = lower_copy(spell->area);
  const bool self_origin = spell_is_self_origin(*spell);

  GridPos point = actor.position;
  bool has_point = false;
  std::vector<std::string> declared_targets;
  if (!intent.target_id.empty()) {
    declared_targets.push_back(intent.target_id);
  }
  for (const std::string& id : intent.missile_targets) {
    declared_targets.push_back(id);
  }
  for (const std::string& id : intent.bless_targets) {
    declared_targets.push_back(id);
  }

  auto cell_of = [&](const std::string& id) -> GridPos {
    const Actor* found = find_actor(id);
    return found == nullptr ? actor.position : found->position;
  };

  if (self_origin) {
    point = actor.position;
    has_point = true;
  } else if (map_.in_bounds(intent.aim) && (intent.aim.x != 0 || intent.aim.y != 0 || !intent.target_id.empty() ||
                                            area_kind == "cone" || !area_kind.empty())) {
    if (map_.in_bounds(intent.aim)) {
      point = intent.aim;
      has_point = true;
    }
  }
  if (!has_point && !intent.target_id.empty()) {
    point = cell_of(intent.target_id);
    has_point = true;
  }
  if (!has_point) {
    if (area_kind == "sphere" || area_kind == "cylinder" || area_kind == "cube" || area_kind == "square") {
      return reject("choose a point for that spell");
    }
    point = actor.position;
    has_point = true;
  }

  GridPos origin = self_origin ? actor.position : point;
  GridPos aim = intent.aim;
  if (!map_.in_bounds(aim) || (aim.x == 0 && aim.y == 0 && intent.target_id.empty() && area_kind != "cone")) {
    aim = point;
  }
  if (area_kind == "cone" || area_kind == "line" || (area_kind == "cube" && self_origin)) {
    origin = actor.position;
    if (map_.in_bounds(intent.aim) && intent.aim != actor.position) {
      aim = intent.aim;
    } else if (!intent.target_id.empty()) {
      aim = cell_of(intent.target_id);
    }
  }
  if ((area_kind == "sphere" || area_kind == "cylinder" || area_kind == "square" ||
       (area_kind == "cube" && !self_origin)) &&
      !self_origin) {
    origin = point;
    aim = point;
  }

  std::vector<GridPos> cells;
  if (!area_kind.empty()) {
    const int size = spell->area_size_feet > 0 ? spell->area_size_feet : 5;
    cells = spell_area_cells(map_, area_kind, origin, aim, size);
  }

  auto emit_cast_start = [&](const std::vector<std::string>& targets) {
    SpellEvent event;
    event.kind = "cast_start";
    event.caster_id = actor.id;
    event.spell_id = spell->id;
    event.school = spell->school;
    event.level = slot_level > 0 ? slot_level : spell->level;
    event.target_ids = targets;
    event.point_x = point.x;
    event.point_y = point.y;
    event.has_point = has_point;
    event.area = spell->area;
    event.area_size_feet = spell->area_size_feet;
    event.cells = cells;
    event.concentration = spell->concentration;
    event.damage_type = spell->damage_type;
    emit_spell_event(std::move(event));
  };

  auto emit_resolve = [&](const Actor& target, const std::string& outcome, int amount,
                          const std::string& damage_type) {
    SpellEvent event;
    event.kind = "resolve";
    event.caster_id = actor.id;
    event.spell_id = spell->id;
    event.school = spell->school;
    event.level = slot_level > 0 ? slot_level : spell->level;
    event.target_id = target.id;
    event.target_ids = {target.id};
    event.point_x = target.position.x;
    event.point_y = target.position.y;
    event.has_point = true;
    event.outcome = outcome;
    event.damage_type = damage_type;
    event.amount = amount;
    event.area = spell->area;
    event.area_size_feet = spell->area_size_feet;
    event.cells = cells;
    emit_spell_event(std::move(event));
    GameplayEvent sound;
    if (outcome == "heal") {
      sound.key = "heal";
    } else if (outcome == "miss" || outcome == "save_success") {
      sound.key = "miss";
    } else {
      sound.key = "hit";
    }
    sound.source_id = actor.id;
    sound.target_id = target.id;
    sound.damage_type = damage_type;
    sound.spell_school = spell->school;
    sound.x_feet = target.world.x;
    sound.y_feet = target.world.y;
    emit_gameplay(std::move(sound));
  };

  if (resolution != "spell_attack") {
    GameplayEvent cast;
    cast.key = "spell_cast";
    cast.source_id = actor.id;
    cast.target_id = intent.target_id;
    cast.spell_school = spell->school;
    cast.damage_type = spell->damage_type;
    cast.x_feet = actor.world.x;
    cast.y_feet = actor.world.y;
    emit_gameplay(std::move(cast));
  }

  if (resolution == "spell_attack") {
    Actor* target = find_actor(intent.target_id);
    if (target == nullptr || !target->alive() || !hostile(actor, *target)) {
      return reject("invalid spell target");
    }
    if (grid_distance_feet(actor.position, target->position) > range_feet) {
      return reject("target is out of spell range");
    }
    if (!spell->ignore_cover &&
        cover_from_obstacles(map_, actor.position, target->position) == Cover::Total) {
      return reject("target has total cover (no line of sight)");
    }
    emit_cast_start({target->id});
    WeaponAttack dummy;
    dummy.kind = spell->attack_kind.empty() ? "ranged" : spell->attack_kind;
    dummy.range_normal = range_feet;
    dummy.range_long = range_feet;
    const RollMode mode = attack_roll_mode(actor, *target, dummy, true);
    actor.mockery_disadvantage = false;
    actor.guided = false;
    actor.hidden = false;
    const int hg_mod = high_ground_modifier(actor, *target);
    DiceExpr expr;
    expr.count = 1;
    expr.sides = 20;
    expr.modifier = actor.spellcasting.attack_bonus + hg_mod;
    expr.mode = mode;
    dice_.begin_roll_group(actor.id);
    dice_.set_roll_label("Spell attack");
    const RollResult rolled = dice_.roll(expr);
    target->guiding_bolt = false;
    int natural = rolled.dice.front();
    int total = rolled.total;
    if (bus_ != nullptr) {
      GameEvent event;
      event.type = EventType::AttackRoll;
      event.source_id = actor.id;
      event.value = total;
      event.dice = &dice_;
      bus_->emit(event);
      total = event.value;
    }
    if (!actor.blessed_by.empty()) {
      dice_.set_roll_label("Bless");
      total += dice_.roll("1d4").total;
    }
    const int ac = effective_armor_class(actor, *target, spell->ignore_cover);
    const bool natural_crit = natural == 20;
    const bool hit = natural != 1 && (natural_crit || total >= ac);
    const bool helpless_close =
        (has_condition(target->conditions, Condition::Paralyzed) ||
         has_condition(target->conditions, Condition::Unconscious)) &&
        grid_distance_feet(actor.position, target->position) <= 5;
    const bool crit = hit && (natural_crit || helpless_close);
    std::string hg_note;
    if (hg_mod > 0) {
      hg_note = " (+" + std::to_string(hg_mod) + " high ground)";
    } else if (hg_mod < 0) {
      hg_note = " (" + std::to_string(hg_mod) + " low ground)";
    }
    log_line(actor.name + " casts " + spell->name + " at " + target->name + ": d20=" +
             std::to_string(natural) + "+" +
             std::to_string(actor.spellcasting.attack_bonus + hg_mod) +
             "=" + std::to_string(total) + " vs AC " + std::to_string(ac) + hg_note +
             [&]() -> std::string {
               if (spell->ignore_cover) return "";
               const Cover c = cover_from_obstacles(map_, actor.position, target->position);
               if (c == Cover::Half) return " (half cover +2)";
               if (c == Cover::ThreeQuarters) return " (three-quarters cover +5)";
               return "";
             }() +
             (mode == RollMode::Advantage
                  ? " (advantage)"
                  : mode == RollMode::Disadvantage
                        ? (has_condition(actor.conditions, Condition::Prone)
                               ? " (disadvantage: attacker prone)"
                               : " (disadvantage)")
                        : "") +
             (hit ? " HIT" : " MISS"));
    dice_.tag_group(crit && hit ? "Critical!" : (hit ? "Hit vs AC " + std::to_string(ac) : "Miss"));
    {
      GameplayEvent cast;
      cast.key = "spell_cast";
      cast.source_id = actor.id;
      cast.target_id = target->id;
      cast.spell_school = spell->school;
      cast.damage_type = spell->damage_type;
      cast.x_feet = actor.world.x;
      cast.y_feet = actor.world.y;
      emit_gameplay(std::move(cast));
      GameplayEvent outcome;
      outcome.key = hit ? (crit ? "crit" : "hit") : "miss";
      outcome.source_id = actor.id;
      outcome.target_id = target->id;
      outcome.damage_type = spell->damage_type;
      outcome.spell_school = spell->school;
      outcome.x_feet = target->world.x;
      outcome.y_feet = target->world.y;
      emit_gameplay(std::move(outcome));
    }
    int dealt = 0;
    if (!hit && spell->id.find("acid_arrow") != std::string::npos) {
      dealt = roll_damage_notation(damage_notation, false) / 2;
      apply_damage(*target, dealt, parse_damage_type(spell->damage_type), false, actor.id);
    }
    if (hit) {
      dealt = roll_damage_notation(damage_notation, crit);
      apply_damage(*target, dealt, parse_damage_type(spell->damage_type), crit, actor.id);
      if (spell->id.find("guiding_bolt") != std::string::npos && target->alive()) {
        target->guiding_bolt = true;
      }
      if (spell->id.find("chill_touch") != std::string::npos && target->alive()) {
        target->chill_touch_lock = true;
        log_line(target->name + " cannot regain hit points until the start of the caster's next turn");
      }
      if (spell->id.find("ray_of_frost") != std::string::npos && target->alive()) {
        target->speed = std::max(0, target->speed - 10);
        target->movement_remaining = std::min(target->movement_remaining, target->speed);
        log_line(target->name + " has its speed reduced by 10 feet");
      }
      if (spell->id.find("shocking_grasp") != std::string::npos && target->alive()) {
        target->reaction_available = false;
        log_line(target->name + " cannot take reactions until the start of its next turn");
      }
      if (spell->id.find("acid_arrow") != std::string::npos && target->alive()) {
        target->acid_arrow_pending = dice_.roll(crit ? "4d4" : "2d4").total;
      }
      if (spell->id.find("contagion") != std::string::npos && target->alive()) {
        add_condition(target->conditions, Condition::Poisoned);
        log_line(target->name + " is poisoned by Contagion");
      }
    }
    dice_.end_roll_group();
    emit_resolve(*target, hit ? (crit ? "crit" : "hit") : "miss", dealt, spell->damage_type);
  } else if (resolution == "auto") {
    std::vector<std::string> targets = intent.missile_targets;
    if (targets.empty() && !intent.target_id.empty()) {
      const int darts = scaled_missile_count(*spell, slot_level);
      targets.assign(static_cast<std::size_t>(darts), intent.target_id);
    }
    if (targets.empty()) {
      return reject("Magic Missile needs at least one target");
    }
    for (const std::string& target_id : targets) {
      Actor* target = find_actor(target_id);
      if (target == nullptr || !target->alive() || !hostile(actor, *target)) {
        return reject("invalid Magic Missile target");
      }
      if (grid_distance_feet(actor.position, target->position) > range_feet) {
        return reject("Magic Missile target is out of range");
      }
      // Magic Missile must hit a creature the caster can see. Total cover
      // blocks that, the same way it blocks weapon attacks and spell attacks.
      if (!spell->ignore_cover &&
          cover_from_obstacles(map_, actor.position, target->position) == Cover::Total) {
        return reject("target has total cover (no line of sight)");
      }
    }
    emit_cast_start(targets);
    std::unordered_map<std::string, int> damage_by_target;
    for (const std::string& target_id : targets) {
      Actor* target = find_actor(target_id);
      const int dart = dice_.roll(spell->damage.empty() ? "1d4+1" : spell->damage).total;
      damage_by_target[target_id] += dart;
      log_line(actor.name + " Magic Missile dart hits " + target->name + " for " +
               std::to_string(dart));
    }
    const DamageType type = parse_damage_type(
        spell->damage_type.empty() ? "force" : spell->damage_type);
    for (const auto& entry : damage_by_target) {
      apply_damage(*find_actor(entry.first), entry.second, type, false, actor.id);
      emit_resolve(*find_actor(entry.first), "auto", entry.second,
                   spell->damage_type.empty() ? "force" : spell->damage_type);
    }
  } else if (resolution == "save") {
    std::vector<Actor*> victims;
    if (!area_kind.empty()) {
      if (area_kind == "cone" || area_kind == "line" || (self_origin && area_kind == "cube")) {
        if (!map_.in_bounds(aim) || aim == actor.position) {
          return reject(area_kind + " aim cell is invalid");
        }
      } else if (!self_origin) {
        if (!intent.target_id.empty()) {
          Actor* target = find_actor(intent.target_id);
          if (target == nullptr || !target->alive()) {
            return reject("invalid spell target");
          }
          if (range_feet > 0 &&
              grid_distance_feet(actor.position, target->position) > range_feet) {
            return reject("target is out of spell range");
          }
          point = target->position;
          origin = point;
          aim = point;
          cells = spell_area_cells(map_, area_kind, origin, aim,
                                   spell->area_size_feet > 0 ? spell->area_size_feet : 5);
        } else if (!map_.in_bounds(intent.aim)) {
          return reject("area aim cell is invalid");
        } else if (range_feet > 0 &&
                   grid_distance_feet(actor.position, intent.aim) > range_feet) {
          return reject("target is out of spell range");
        }
      }
      std::unordered_set<std::string> seen;
      for (Actor& other : actors_) {
        if (!other.alive() || other.hp <= 0) {
          continue;
        }
        bool inside = false;
        for (const GridPos& cell : cells) {
          if (other.position == cell) {
            inside = true;
            break;
          }
        }
        if (inside && seen.insert(other.id).second) {
          victims.push_back(&other);
        }
      }
    } else {
      Actor* target = find_actor(intent.target_id);
      if (target == nullptr || !target->alive()) {
        return reject("invalid spell target");
      }
      if (range_feet > 0 &&
          grid_distance_feet(actor.position, target->position) > range_feet) {
        return reject("target is out of spell range");
      }
      victims.push_back(target);
    }
    std::vector<std::string> victim_ids;
    for (Actor* victim : victims) {
      victim_ids.push_back(victim->id);
    }
    emit_cast_start(victim_ids);
    const Ability save_ability = parse_ability(spell->save_ability);
    for (Actor* victim : victims) {
      CheckRequest request;
      request.scores = victim->abilities;
      request.ability = save_ability;
      request.dc = actor.spellcasting.save_dc;
      request.level = victim->level;
      request.proficient = victim->proficient_in_save(save_ability);
      request.source_id = victim->id;
      bool save_adv = false;
      bool save_disadv = false;
      if (victim->has_trait("Magic Resistance") || victim->has_trait("Gnome Cunning") ||
          victim->has_trait("gnome_cunning") || victim->has_trait("fey_ancestry") ||
          victim->has_trait("Fey Ancestry")) {
        save_adv = true;
      }
      if (victim->countercharm_active) {
        save_adv = true;
      }
      if (victim->has_trait("Brave") && has_condition(victim->conditions, Condition::Frightened)) {
        save_adv = true;
      }
      if (victim->has_trait("Dwarven Resilience") && spell->damage_type == "poison") {
        save_adv = true;
      }
      if (save_ability == Ability::Dexterity) {
        if (has_condition(victim->conditions, Condition::Restrained)) {
          save_disadv = true;
        }
        const bool dodge_ok =
            victim->dodging && victim->conscious() &&
            !has_condition(victim->conditions, Condition::Incapacitated) &&
            !has_condition(victim->conditions, Condition::Grappled) &&
            !has_condition(victim->conditions, Condition::Restrained);
        if (dodge_ok) {
          save_adv = true;
        }
      }
      request.mode = combine_mode(save_adv, save_disadv);
      const bool auto_fail_physical =
          (save_ability == Ability::Strength || save_ability == Ability::Dexterity) &&
          (has_condition(victim->conditions, Condition::Paralyzed) ||
           has_condition(victim->conditions, Condition::Stunned) ||
           has_condition(victim->conditions, Condition::Unconscious));
      dice_.begin_roll_group(victim->id);
      dice_.set_roll_label("Save");
      CheckResult save = saving_throw(dice_, request, bus_);
      if (auto_fail_physical) {
        save.success = false;
      } else {
        if (!victim->blessed_by.empty()) {
          dice_.set_roll_label("Bless");
          save.total += dice_.roll("1d4").total;
          save.success = save.total >= save.dc;
        }
        apply_save_auras(*victim, save);
        if (!spell->ignore_cover && save_ability == Ability::Dexterity) {
          save.total += cover_save_bonus(
              cover_from_obstacles(map_, actor.position, victim->position));
          save.success = save.total >= save.dc;
        }
      }
      apply_legendary_resistance(*victim, save);
      victim->last_save_failed = !save.success;
      victim->last_save_natural = save.natural;
      victim->last_save_total = save.total;
      victim->last_save_dc = save.dc;
      log_line(victim->name + " " + ability_abbrev(save_ability) + " save vs " +
               spell->name + ": " + std::to_string(save.total) + " vs DC " +
               std::to_string(save.dc) + (save.success ? " SUCCESS" : " FAIL"));
      dice_.tag_group(save.success ? "Save succeeded (DC " + std::to_string(save.dc) + ")"
                                   : "Save failed (DC " + std::to_string(save.dc) + ")");
      const bool sculpted = actor.has_feature("sculpt_spells") && spell->school == "evocation" &&
                            !hostile(actor, *victim) && victim->id != actor.id;
      if (sculpted) {
        save.success = true;
      }
      int damage = 0;
      if (!sculpted && (!damage_notation.empty() || !spell->damage.empty())) {
        dice_.set_roll_label("Damage");
        RollResult rolled_damage =
            dice_.roll(damage_notation.empty() ? spell->damage : damage_notation);
        damage = rolled_damage.total;
        if (actor.empowered_spell_armed && !rolled_damage.dice.empty()) {
          const int rerolls = std::max(1, actor.abilities.modifier(Ability::Charisma));
          std::vector<int> order(rolled_damage.dice.size());
          for (std::size_t i = 0; i < order.size(); ++i) {
            order[i] = static_cast<int>(i);
          }
          std::sort(order.begin(), order.end(), [&](int a, int b) {
            return rolled_damage.dice[static_cast<std::size_t>(a)] <
                   rolled_damage.dice[static_cast<std::size_t>(b)];
          });
          for (int i = 0; i < rerolls && i < static_cast<int>(order.size()); ++i) {
            const int index = order[static_cast<std::size_t>(i)];
            const int next = dice_.roll_die(rolled_damage.expr.sides);
            damage += next - rolled_damage.dice[static_cast<std::size_t>(index)];
          }
          actor.empowered_spell_armed = false;
          log_line(actor.name + " empowers the spell damage");
        }
        if (save.success) {
          if (victim->has_feature("evasion") && save_ability == Ability::Dexterity &&
              spell->half_on_save) {
            damage = 0;
          } else if (spell->level == 0 && actor.has_feature("potent_cantrip") &&
                     spell->half_on_save) {
            damage = damage / 2;
          } else {
            damage = spell->half_on_save ? damage / 2 : 0;
          }
        } else if (victim->has_feature("evasion") && save_ability == Ability::Dexterity &&
                   spell->half_on_save) {
          damage = damage / 2;
        }
        if (actor.has_feature("empowered_evocation") && spell->school == "evocation") {
          damage += std::max(0, actor.abilities.modifier(Ability::Intelligence));
        }
        if (actor.has_feature("elemental_affinity") && !actor.chosen_resistance.empty() &&
            spell->damage_type == actor.chosen_resistance) {
          damage += std::max(0, actor.abilities.modifier(Ability::Charisma));
        }
        if (damage > 0) {
          apply_damage(*victim, damage, parse_damage_type(spell->damage_type), false,
                       actor.id);
        }
        if (!save.success && spell->id.find("vicious_mockery") != std::string::npos && victim->alive()) {
          victim->mockery_disadvantage = true;
          log_line(victim->name + " has disadvantage on its next attack");
        }
      }
      dice_.end_roll_group();
      if (!save.success) {
        apply_failed_save_effect(actor, *victim, *spell);
      }
      emit_resolve(*victim, save.success ? "save_success" : "save_fail", damage,
                   spell->damage_type);
    }
  } else if (resolution == "heal") {
    Actor* target = find_actor(intent.target_id.empty() ? actor.id : intent.target_id);
    if (target == nullptr || !target->alive()) {
      return reject("invalid heal target");
    }
    if (target->id != actor.id &&
        grid_distance_feet(actor.position, target->position) > std::max(5, range_feet)) {
      return reject("heal target is out of range");
    }
    emit_cast_start({target->id});
    int healing = dice_.roll(scaled_spell_healing(*spell, slot_level)).total;
    healing += actor.abilities.modifier(actor.spellcasting.ability);
    if (actor.has_feature("disciple_of_life") && spell->level > 0) {
      healing += 2 + slot_level;
    }
    const int before = target->hp;
    apply_healing(*target, healing, actor.id);
    if (actor.has_feature("blessed_healer") && target->id != actor.id && spell->level > 0) {
      apply_healing(actor, 2 + std::max(slot_level, spell->level), actor.id);
    }
    emit_resolve(*target, "heal", target->hp - before, "heal");
  } else if (resolution == "buff") {
    std::vector<std::string> targets = intent.bless_targets;
    if (targets.empty() && !intent.target_id.empty()) {
      targets.push_back(intent.target_id);
    }
    if (targets.empty()) {
      targets.push_back(actor.id);
    }
    if (static_cast<int>(targets.size()) > std::max(1, spell->max_targets) && area_kind.empty()) {
      return reject("too many targets for that spell");
    }
    for (const std::string& target_id : targets) {
      Actor* target = find_actor(target_id);
      if (target == nullptr || !target->alive()) {
        return reject("invalid buff target");
      }
      if (range_feet > 0 &&
          grid_distance_feet(actor.position, target->position) > range_feet) {
        return reject("buff target is out of range");
      }
    }
    if (spell->concentration && !actor.concentrating_spell.empty()) {
      end_concentration(actor, "casting another concentration spell");
    }
    if (spell->id == "srd51.bless") {
      for (const std::string& target_id : targets) {
        Actor* target = find_actor(target_id);
        if (target != nullptr) {
          target->blessed_by = actor.id;
          actor.bless_targets.push_back(target->id);
        }
      }
    }
    emit_cast_start(targets);
    log_line(actor.name + " casts " + spell->name);
    GameplayEvent cast;
    cast.key = "spell_cast";
    cast.source_id = actor.id;
    cast.spell_school = spell->school;
    cast.x_feet = actor.world.x;
    cast.y_feet = actor.world.y;
    emit_gameplay(std::move(cast));
    for (const std::string& target_id : targets) {
      Actor* target = find_actor(target_id);
      if (target != nullptr) {
        emit_resolve(*target, "auto", 0, spell->damage_type);
      }
    }
  } else if (resolution == "utility" || resolution == "teleport" || resolution == "reaction" ||
             resolution == "effect") {
    emit_cast_start({intent.target_id.empty() ? actor.id : intent.target_id});
  } else {
    return reject("spell resolution is not implemented");
  }

  apply_spell_effects(actor, *spell, intent, slot_level);
  maybe_create_linger(actor, *spell, origin, aim, cells);

  if (spell->concentration) {
    if (!actor.concentrating_spell.empty() && actor.concentrating_spell != spell->id) {
      end_concentration(actor, "casting another concentration spell");
    }
    actor.concentrating_spell = spell->id;
    log_line(actor.name + " is concentrating on " + spell->name);
  }

  actor.hidden = false;
  if (bonus) {
    actor.bonus_available = false;
    actor.bonus_spell_cast_this_turn = true;
  } else {
    actor.action_available = false;
    if (spell->level > 0) {
      actor.leveled_spell_cast_this_turn = true;
    }
  }
  if (spell->level > 0 && slot_level > 0) {
    actor.slots_remaining[static_cast<std::size_t>(slot_level)] -= 1;
  }
  check_finished();
  IntentResult result;
  result.ok = true;
  return result;
}

Actor* Encounter::nearest_hostile(const Actor& actor) {
  Actor* best = nullptr;
  int best_dist = 0;
  for (Actor& other : actors_) {
    if (!hostile(actor, other) || !other.alive() || other.hp <= 0) {
      continue;
    }
    const int dist = grid_distance_feet(actor.position, other.position);
    if (best == nullptr || dist < best_dist ||
        (dist == best_dist && other.id < best->id)) {
      best = &other;
      best_dist = dist;
    }
  }
  return best;
}

bool Encounter::run_ai_if_needed() {
  if (!started_ || finished_ || pending_.active || mode_ != PlayMode::Combat ||
      turn_order_.empty() || legendary_window_open_) {
    return false;
  }
  if (turn_index_ < 0 || turn_index_ >= static_cast<int>(turn_order_.size())) {
    return false;
  }
  Actor* actor = find_actor(turn_order_[static_cast<std::size_t>(turn_index_)]);
  if (actor == nullptr || (actor->side != Side::Enemy && !actor->control.is_ai())) {
    return false;
  }
  if (!actor->conscious()) {
    return false;
  }
  auto cells = reachable(actor->id);
  bool has_start = false;
  for (const auto& cell : cells) {
    if (cell.first == actor->position) has_start = true;
  }
  if (!has_start) cells.emplace_back(actor->position, 0);

  auto threatened = [&](GridPos pos) {
    for (const Actor& other : actors_) {
      if (hostile(*actor, other) && other.conscious() &&
          grid_distance_feet(pos, other.position) <= 5) return true;
    }
    return false;
  };
  auto melee_at = [&](GridPos pos, const Actor& victim) -> const WeaponAttack* {
    const int dist = grid_distance_feet(pos, victim.position);
    for (const WeaponAttack& attack : actor->attacks) {
      if ((attack.kind == "melee" || attack.kind == "melee_or_ranged") &&
          dist <= attack.reach_feet &&
          cover_from_obstacles(map_, pos, victim.position) != Cover::Total) {
        return &attack;
      }
    }
    return nullptr;
  };
  auto ranged_at = [&](GridPos pos, const Actor& victim) -> const WeaponAttack* {
    if (threatened(pos)) return nullptr;
    const int dist = grid_distance_feet(pos, victim.position);
    const WeaponAttack* result = nullptr;
    for (const WeaponAttack& attack : actor->attacks) {
      if (attack.kind == "ranged" || attack.kind == "melee_or_ranged") {
        const int max_range = attack.range_long > 0 ? attack.range_long : attack.range_normal;
        if (max_range > 0 && dist <= max_range &&
            cover_from_obstacles(map_, pos, victim.position) != Cover::Total) {
          result = &attack;
          break;
        }
      }
    }
    return result;
  };
  auto vulnerability = [&](const Actor& victim) {
    double score = (20 - victim.armor_class) * 5.0;
    if (victim.max_hp > 0 && victim.hp < victim.max_hp) {
      score += 10.0 + 30.0 * static_cast<double>(victim.max_hp - victim.hp) /
                                 static_cast<double>(victim.max_hp);
    }
    if (victim.hp <= 5) score += 12.0;
    if (!victim.concentrating_spell.empty()) score += 4.0;
    return score;
  };

  Actor* target = nullptr;
  double best_score = 0.0;
  const bool engaged = threatened(actor->position);
  for (Actor& other : actors_) {
    if (!hostile(*actor, other) || !other.alive() || other.hp <= 0) continue;
    int melee_cost = -1;
    for (const auto& cell : cells) {
      if (melee_at(cell.first, other) != nullptr &&
          (melee_cost < 0 || cell.second < melee_cost)) {
        melee_cost = cell.second;
      }
    }
    const WeaponAttack* shot = ranged_at(actor->position, other);
    const bool can_shoot = shot != nullptr;
    double score = vulnerability(other);
    const int dist = grid_distance_feet(actor->position, other.position);
    if (melee_cost >= 0) {
      double approach = 200.0 - melee_cost * 0.35;
      if (shot != nullptr && shot->kind == "ranged" && melee_cost >= 15) {
        approach = std::max(approach, 198.0);
      }
      score += approach;
    } else if (can_shoot) {
      score += (shot->kind == "ranged" ? 198.0 : 180.0) -
               (shot->kind == "ranged" ? 0.0 : dist * 0.35);
    } else {
      score -= dist * 0.35;
    }
    if (engaged && melee_at(actor->position, other) == nullptr) {
      score -= 8.0;  // Leaving melee can provoke an opportunity attack.
    }
    if (!other.in_combat) score -= 100.0;
    if (!can_see(*actor, other)) score -= 30.0;
    if (target == nullptr || score > best_score + 0.001 ||
        (std::fabs(score - best_score) <= 0.001 &&
         (dist < grid_distance_feet(actor->position, target->position) ||
          (dist == grid_distance_feet(actor->position, target->position) &&
           other.id < target->id)))) {
      target = &other;
      best_score = score;
    }
  }
  if (target == nullptr) {
    Intent end;
    end.type = IntentType::EndTurn;
    end.actor_id = actor->id;
    submit(end);
    return true;
  }

  if (actor->action_available && actor->spellcasting.present) {
    for (Actor& ally : actors_) {
      if (ally.side != actor->side || ally.hp <= 0 || ally.hp * 2 > ally.max_hp) {
        continue;
      }
      for (const std::string& spell_id : actor->spellcasting.spells) {
        const Spell* spell = find_spell(spell_id);
        if (spell == nullptr || lower_copy(spell->resolution) != "heal") {
          continue;
        }
        Intent heal;
        heal.type = IntentType::CastSpell;
        heal.actor_id = actor->id;
        heal.action_id = spell->id;
        heal.target_id = ally.id;
        heal.aim = ally.position;
        if (submit(heal).ok) {
          Intent end;
          end.type = IntentType::EndTurn;
          end.actor_id = actor->id;
          submit(end);
          return true;
        }
      }
    }
    for (const std::string& spell_id : actor->spellcasting.spells) {
      const Spell* spell = find_spell(spell_id);
      if (spell == nullptr || spell->damage.empty() ||
          (spell->level > 0 &&
           (spell->level >= static_cast<int>(actor->slots_remaining.size()) ||
            actor->slots_remaining[static_cast<std::size_t>(spell->level)] <= 0))) {
        continue;
      }
      const int dist = grid_distance_feet(actor->position, target->position);
      if (spell->range_feet > 0 && dist > spell->range_feet) {
        continue;
      }
      Intent cast;
      cast.type = IntentType::CastSpell;
      cast.actor_id = actor->id;
      cast.action_id = spell->id;
      cast.target_id = target->id;
      cast.aim = target->position;
      submit(cast);
      Intent end;
      end.type = IntentType::EndTurn;
      end.actor_id = actor->id;
      submit(end);
      return true;
    }
  }
  const WeaponAttack* chosen = melee_at(actor->position, *target);
  bool shoot_in_place = false;
  if (chosen == nullptr && !engaged) {
    const WeaponAttack* shot = ranged_at(actor->position, *target);
    if (shot != nullptr && shot->kind == "ranged") {
      bool more_vulnerable = false;
      for (const Actor& other : actors_) {
        if (&other == target || !hostile(*actor, other) || !other.alive() || other.hp <= 0) continue;
        if (vulnerability(*target) >= vulnerability(other) + 8.0 &&
            grid_distance_feet(actor->position, other.position) <
                grid_distance_feet(actor->position, target->position)) {
          more_vulnerable = true;
        }
      }
      shoot_in_place = more_vulnerable;
    }
  }
  if (chosen == nullptr && !shoot_in_place) {
    GridPos best = actor->position;
    int best_cost = -1;
    for (const auto& cell : cells) {
      if (melee_at(cell.first, *target) != nullptr &&
          (best_cost < 0 || cell.second < best_cost)) {
        best = cell.first;
        best_cost = cell.second;
      }
    }
    bool has_melee = false;
    bool has_ranged = false;
    for (const WeaponAttack& attack : actor->attacks) {
      has_melee = has_melee || attack.kind == "melee" || attack.kind == "melee_or_ranged";
      has_ranged = has_ranged || attack.kind == "ranged";
    }
    if (best_cost < 0 && !has_melee && has_ranged) {
      for (const auto& cell : cells) {
        if (ranged_at(cell.first, *target) != nullptr &&
            (best_cost < 0 || cell.second < best_cost)) {
          best = cell.first;
          best_cost = cell.second;
        }
      }
    }
    if (best_cost < 0) {
      int best_dist = grid_distance_feet(actor->position, target->position);
      for (const auto& cell : cells) {
        const int dist = grid_distance_feet(cell.first, target->position);
        if (dist < best_dist) {
          best = cell.first;
          best_dist = dist;
        }
      }
    if (best == actor->position && target != nullptr) {
      // No reachable cell is closer in a straight line. A wall can sit between
      // the actor and the target, so follow a path around it instead of holding.
      PathQuery route = path_query_for(*actor, target->position);
      const int budget = actor->movement_remaining;
      route.movement_remaining = 100000;
      PathResult path;
      int best_cost = 0;
      bool found = false;
      for (GridPos adj : neighbors8(target->position)) {
        if (!map_.in_bounds(adj) || map_.is_blocked(adj) || adj == actor->position) {
          continue;
        }
        route.goal = adj;
        PathResult candidate = find_path(map_, route);
        if (!candidate.ok || candidate.steps.empty()) {
          continue;
        }
        if (!found || candidate.cost_feet < best_cost) {
          found = true;
          best_cost = candidate.cost_feet;
          path = std::move(candidate);
        }
      }
      if (found) {
        int spent = 0;
        for (GridPos step : path.steps) {
          spent += step_cost_feet(map_, step, route.prone, route.ignore_difficult);
          if (spent > budget) {
            break;
          }
          best = step;
        }
      }
    }
    }
    if (best != actor->position) {
      Intent move;
      move.type = IntentType::Move;
      move.actor_id = actor->id;
      move.destination = best;
      submit(move);
    }
  }

  // After moving, strike an adjacent opponent rather than using a ranged weapon
  // at disadvantage. Prefer the selected target when it can be hit in melee.
  auto select_attack = [&]() {
    if (target != nullptr && (!target->alive() || target->hp <= 0)) target = nullptr;
    chosen = target != nullptr ? melee_at(actor->position, *target) : nullptr;
    if (chosen != nullptr) return;
    Actor* alternative = nullptr;
    const WeaponAttack* alternative_attack = nullptr;
    const bool close = threatened(actor->position);
    for (Actor& other : actors_) {
      if (!hostile(*actor, other) || !other.alive() || other.hp <= 0) continue;
      const WeaponAttack* attack = melee_at(actor->position, other);
      if (close && attack == nullptr) continue;
      if (attack != nullptr &&
          (alternative == nullptr ||
           vulnerability(other) > vulnerability(*alternative))) {
        alternative = &other;
        alternative_attack = attack;
      }
    }
    if (alternative != nullptr) {
      target = alternative;
      chosen = alternative_attack;
      return;
    }
    if (close) {
      // Ranged-only enemies retreat when movement is still available.
      if (target != nullptr && actor->movement_remaining > 0 && actor->action_available) {
        GridPos retreat = actor->position;
        int retreat_cost = -1;
        for (const auto& cell : reachable(actor->id)) {
          if (ranged_at(cell.first, *target) != nullptr &&
              (retreat_cost < 0 || cell.second < retreat_cost)) {
            retreat = cell.first;
            retreat_cost = cell.second;
          }
        }
        if (retreat != actor->position) {
          Intent move;
          move.type = IntentType::Move;
          move.actor_id = actor->id;
          move.destination = retreat;
          submit(move);
        }
      }
      if (threatened(actor->position)) return;
    }
    if (target != nullptr) chosen = ranged_at(actor->position, *target);
    if (chosen == nullptr) {
      for (Actor& other : actors_) {
        if (!hostile(*actor, other) || !other.alive() || other.hp <= 0) continue;
        const WeaponAttack* attack = ranged_at(actor->position, other);
        if (attack != nullptr &&
            (chosen == nullptr || target == nullptr ||
             vulnerability(other) > vulnerability(*target))) {
          target = &other;
          chosen = attack;
        }
      }
    }
  };
  if (!pending_.active && !finished_ && actor->conscious()) {
    select_attack();
  } else {
    chosen = nullptr;
  }
  if (chosen != nullptr && target != nullptr && actor->action_available &&
      actor->conscious()) {
    Intent attack;
    attack.type = IntentType::Attack;
    attack.actor_id = actor->id;
    attack.target_id = target->id;
    attack.action_id = chosen->name;
    submit(attack);
  }
  if (!finished_ && current_actor() != nullptr && current_actor()->id == actor->id) {
    Intent end;
    end.type = IntentType::EndTurn;
    end.actor_id = actor->id;
    submit(end);
  }
  return true;
}

void Encounter::apply_condition_for_test(const std::string& actor_id, Condition condition,
                                         const std::string& source_id) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr) {
    throw Error("unknown actor");
  }
  if (has_condition(actor->condition_immunities, condition)) {
    return;
  }
  add_condition(actor->conditions, condition);
  if (condition == Condition::Frightened) {
    actor->fear_source_id = source_id;
  }
}

void Encounter::break_concentration_for_test(const std::string& actor_id) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr) {
    throw Error("unknown actor");
  }
  end_concentration(*actor, "test");
}

void Encounter::set_hp_for_test(const std::string& actor_id, int hp) {
  Actor* actor = find_actor(actor_id);
  if (actor == nullptr) {
    throw Error("unknown actor");
  }
  actor->hp = hp;
  if (hp <= 0) {
    drop_to_zero(*actor, 0, false);
  } else {
    refresh_death_state(*actor);
  }
}

ContainerState* Encounter::find_container(const std::string& id) {
  for (ContainerState& container : containers_) {
    if (container.id == id) {
      return &container;
    }
  }
  return nullptr;
}

const ContainerState* Encounter::find_container(const std::string& id) const {
  for (const ContainerState& container : containers_) {
    if (container.id == id) {
      return &container;
    }
  }
  return nullptr;
}

void Encounter::restore_containers(const std::vector<ContainerState>& containers) {
  containers_ = containers;
}

void Encounter::restore_drops(const std::vector<WorldDrop>& drops) {
  drops_ = drops;
  next_drop_ = 1;
  for (const WorldDrop& drop : drops_) {
    if (drop.id.rfind("drop-", 0) == 0) {
      try {
        next_drop_ = std::max(next_drop_, std::stoi(drop.id.substr(5)) + 1);
      } catch (...) {
      }
    }
  }
}

void Encounter::apply_inventory(Actor& actor, const Inventory& inventory) {
  actor.inventory = inventory;
  recompute_loadout(actor, items_, bus_);
}

void Encounter::seed_actor_inventory(Actor& actor, const Character& character) {
  if (character.armor_proficiencies.empty() || character.weapon_proficiencies.empty()) {
    std::string class_key = lower_copy(character.class_name);
    auto found = classes_.find(class_key);
    if (found != classes_.end()) {
      if (actor.armor_proficiencies.empty()) {
        actor.armor_proficiencies = found->second.armor_proficiencies;
      }
      if (actor.weapon_proficiencies.empty()) {
        actor.weapon_proficiencies = found->second.weapon_proficiencies;
      }
    }
  } else {
    actor.armor_proficiencies = character.armor_proficiencies;
    actor.weapon_proficiencies = character.weapon_proficiencies;
  }
  if (!character.fighting_style.empty()) {
    actor.fighting_style = character.fighting_style;
  }
  if (character.equipment.empty()) {
    return;
  }
  actor.inventory = inventory_from_item_ids(character.equipment, items_);
  auto bind_slot = [&](const std::string& item_id) -> std::string {
    if (item_id.empty()) {
      return {};
    }
    const ItemStack* stack = find_stack_by_item(actor.inventory, item_id);
    return stack == nullptr ? std::string() : stack->instance_id;
  };
  if (!character.equipped_main_hand.empty() || !character.equipped_off_hand.empty() ||
      !character.equipped_armor.empty()) {
    actor.inventory.equipped.main_hand = bind_slot(character.equipped_main_hand);
    actor.inventory.equipped.off_hand = bind_slot(character.equipped_off_hand);
    actor.inventory.equipped.armor = bind_slot(character.equipped_armor);
  } else {
    auto_equip(actor.inventory, items_);
  }
  recompute_loadout(actor, items_, bus_);
}

void Encounter::maybe_drop_loot(Actor& target) {
  if (target.is_pc) {
    return;
  }
  std::string table_id;
  auto mapped = creature_loot_.find(target.id);
  if (mapped != creature_loot_.end()) {
    table_id = mapped->second;
  } else {
    table_id = target.content_id;
  }
  auto found = items_.loot_tables.find(table_id);
  if (found == items_.loot_tables.end()) {
    const auto slash = table_id.rfind('/');
    std::string stem = table_id;
    if (slash != std::string::npos) {
      stem = table_id.substr(slash + 1);
    }
    if (stem.size() > 5 && stem.substr(stem.size() - 5) == ".yaml") {
      stem = stem.substr(0, stem.size() - 5);
    }
    found = items_.loot_tables.find(stem);
  }
  if (found == items_.loot_tables.end()) {
    const auto dot = target.content_id.rfind('.');
    if (dot != std::string::npos) {
      found = items_.loot_tables.find(target.content_id.substr(dot + 1));
    }
  }
  if (found == items_.loot_tables.end()) {
    return;
  }
  Inventory ids;
  WorldDrop drop;
  drop.id = "drop-" + std::to_string(next_drop_++);
  drop.source_id = target.id;
  drop.x = target.position.x;
  drop.y = target.position.y;
  const std::size_t loot_rolls = dice_.log().size();
  drop.items = roll_loot_table(dice_, found->second, ids);
  dice_.isolate_from(loot_rolls, "Loot", target.id);
  drop.gold_copper = found->second.gold_copper;
  if (drop.items.empty() && drop.gold_copper <= 0) {
    return;
  }
  auto describe_drop = [&](const WorldDrop& d) {
    std::string text;
    auto append = [&](const std::string& part) {
      if (!text.empty()) text += ", ";
      text += part;
    };
    for (const ItemStack& stack : d.items) {
      const ItemDef* def = find_item(items_, stack.item_id);
      std::string name = def != nullptr && !def->name.empty() ? def->name : stack.item_id;
      if (stack.quantity > 1) name += " x" + std::to_string(stack.quantity);
      append(name);
    }
    if (d.gold_copper > 0) append(format_coins(d.gold_copper));
    return text.empty() ? std::string("") : ": " + text;
  };
  log_line(target.name + " drops loot" + describe_drop(drop));
  drops_.push_back(std::move(drop));
}

bool Encounter::inventory_intent_allowed(const Actor& actor, IntentType type) const {
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    return type == IntentType::UseItem;
  }
  return true;
}

IntentResult Encounter::resolve_open_container(Actor& actor, const Intent& intent) {
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    return reject("chests can only be opened outside initiative");
  }
  ContainerState* container = find_container(intent.target_id.empty() ? intent.action_id
                                                                     : intent.target_id);
  if (container == nullptr) {
    return reject("unknown container");
  }
  if (grid_distance_feet(actor.position, GridPos{container->x, container->y}) > 15) {
    return reject("container is too far away");
  }
  if (cell_hidden_by_closed_door(GridPos{container->x, container->y})) {
    return reject("that container is behind a closed door");
  }
  if (!container->opened) {
    auto found = items_.loot_tables.find(container->loot_table);
    if (found == items_.loot_tables.end()) {
      const auto slash = container->loot_table.rfind('/');
      std::string stem = container->loot_table;
      if (slash != std::string::npos) {
        stem = container->loot_table.substr(slash + 1);
      }
      if (stem.size() > 5 && stem.substr(stem.size() - 5) == ".yaml") {
        stem = stem.substr(0, stem.size() - 5);
      }
      found = items_.loot_tables.find(stem);
    }
    if (found == items_.loot_tables.end()) {
      return reject("unknown loot table");
    }
    container->contents = roll_loot_table(dice_, found->second, actor.inventory);
    container->gold_copper = found->second.gold_copper;
    container->opened = true;
    log_line(actor.name + " opens " + container->name);
    GameplayEvent event;
    event.key = "loot";
    event.source_id = actor.id;
    event.x_feet = actor.world.x;
    event.y_feet = actor.world.y;
    emit_gameplay(std::move(event));
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_take_item(Actor& actor, const Intent& intent) {
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    return reject("inventory management is blocked during combat");
  }
  ContainerState* container = find_container(intent.target_id);
  if (container == nullptr || !container->opened) {
    return reject("container is not open");
  }
  const std::string instance = intent.item_instance.empty() ? intent.action_id : intent.item_instance;
  if (instance.empty() || instance == "all") {
    for (ItemStack stack : container->contents) {
      add_item(actor.inventory, items_, stack.item_id, stack.quantity);
    }
    container->contents.clear();
    if (container->gold_copper > 0) {
      split_gold_among_party(actor, container->gold_copper, container->name);
      container->gold_copper = 0;
    }
    log_line(actor.name + " takes the contents of " + container->name);
    GameplayEvent event;
    event.key = "loot";
    event.source_id = actor.id;
    event.x_feet = actor.world.x;
    event.y_feet = actor.world.y;
    emit_gameplay(std::move(event));
  } else {
    auto it = std::find_if(container->contents.begin(), container->contents.end(),
                           [&](const ItemStack& stack) { return stack.instance_id == instance; });
    if (it == container->contents.end()) {
      return reject("item is not in that container");
    }
    add_item(actor.inventory, items_, it->item_id, it->quantity);
    container->contents.erase(it);
    log_line(actor.name + " takes an item from " + container->name);
    GameplayEvent event;
    event.key = "loot";
    event.source_id = actor.id;
    event.x_feet = actor.world.x;
    event.y_feet = actor.world.y;
    emit_gameplay(std::move(event));
  }
  recompute_loadout(actor, items_, bus_);
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_equip(Actor& actor, const Intent& intent) {
  if (intent.slot == "weapon_set") {
    if (!actor.conscious() || actor.side != Side::Party) {
      return reject("this character cannot switch weapons");
    }
    auto definition = [&](const std::string& instance) -> const ItemDef* {
      const ItemStack* stack = find_stack(actor.inventory, instance);
      return stack == nullptr ? nullptr : find_item(items_, stack->item_id);
    };
    const ItemDef* current = definition(actor.inventory.equipped.main_hand);
    const bool current_ranged = current != nullptr && current->weapon_kind == "ranged";
    std::string wanted = intent.action_id;
    if (wanted != "melee" && wanted != "ranged") {
      wanted = current_ranged ? "melee" : "ranged";
    }
    auto matches = [&](const ItemDef* def) {
      if (def == nullptr || def->kind != ItemKind::Weapon) return false;
      return wanted == "ranged" ? def->weapon_kind == "ranged" : def->weapon_kind != "ranged";
    };
    if (matches(current)) {
      IntentResult result;
      result.ok = true;
      return result;
    }
    const ItemStack* chosen = nullptr;
    const ItemDef* chosen_def = nullptr;
    static thread_local std::unordered_map<std::string, std::pair<std::string, std::string>> previous;
    const std::string key = std::to_string(reinterpret_cast<std::uintptr_t>(this)) + ":" + actor.id + ":";
    const auto saved = previous.find(key + wanted);
    if (saved != previous.end() && matches(definition(saved->second.first))) {
      chosen = find_stack(actor.inventory, saved->second.first);
      chosen_def = definition(saved->second.first);
    }
    if (chosen == nullptr) {
      for (const ItemStack& stack : actor.inventory.items) {
        const ItemDef* def = find_item(items_, stack.item_id);
        if (!matches(def) || stack.instance_id == actor.inventory.equipped.off_hand) continue;
        if (chosen == nullptr ||
            (!proficient_with_weapon(actor, *chosen_def) && proficient_with_weapon(actor, *def))) {
          chosen = &stack;
          chosen_def = def;
        }
      }
    }
    if (chosen == nullptr) {
      return reject("you are not carrying a " + wanted + " weapon");
    }
    const std::string chosen_id = chosen->instance_id;
    std::string restore_off = saved != previous.end() ? saved->second.second : std::string();
    previous[key + (current_ranged ? "ranged" : "melee")] =
        {actor.inventory.equipped.main_hand, actor.inventory.equipped.off_hand};

    std::string off = actor.inventory.equipped.off_hand;
    if (!restore_off.empty() && find_stack(actor.inventory, restore_off) != nullptr && restore_off != chosen_id) {
      off = restore_off;
    } else if (wanted == "melee" && off.empty() && restore_off.empty() && saved == previous.end()) {
      for (const ItemStack& stack : actor.inventory.items) {
        const ItemDef* def = find_item(items_, stack.item_id);
        if (def != nullptr && def->kind == ItemKind::Shield && proficient_with_shield(actor)) {
          off = stack.instance_id;
          break;
        }
      }
    }
    if (item_has_property(*chosen_def, "two_handed")) off.clear();
    actor.inventory.equipped.main_hand = chosen_id;
    actor.inventory.equipped.off_hand = off;
    recompute_loadout(actor, items_, bus_);
    log_line(actor.name + " switches to " + chosen_def->name);
    IntentResult result;
    result.ok = true;
    return result;
  }
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    return reject("inventory management is blocked during combat");
  }
  const std::string instance = intent.item_instance.empty() ? intent.action_id : intent.item_instance;
  ItemStack* stack = find_stack_mut(actor.inventory, instance);
  if (stack == nullptr) {
    stack = const_cast<ItemStack*>(find_stack_by_item(actor.inventory, instance));
  }
  if (stack == nullptr) {
    return reject("item is not in the pack");
  }
  const ItemDef* def = find_item(items_, stack->item_id);
  if (def == nullptr) {
    return reject("unknown item");
  }
  std::string slot = intent.slot;
  if (slot.empty()) {
    if (def->kind == ItemKind::Armor) {
      slot = "armor";
    } else if (def->kind == ItemKind::Shield) {
      slot = "off_hand";
    } else if (def->kind == ItemKind::Weapon) {
      slot = "main_hand";
    } else {
      return reject("that item cannot be equipped");
    }
  }
  auto unequip_slot = [&](std::string& current) { current.clear(); };
  if (slot == "armor") {
    if (def->kind != ItemKind::Armor) {
      return reject("only armor goes in the armor slot");
    }
    actor.inventory.equipped.armor = stack->instance_id;
  } else if (slot == "off_hand") {
    if (def->kind != ItemKind::Shield && def->kind != ItemKind::Weapon) {
      return reject("off hand needs a shield or weapon");
    }
    const ItemStack* main = find_stack(actor.inventory, actor.inventory.equipped.main_hand);
    const ItemDef* main_def = main == nullptr ? nullptr : find_item(items_, main->item_id);
    if (main_def != nullptr && item_has_property(*main_def, "two_handed")) {
      actor.inventory.equipped.main_hand.clear();
    }
    actor.inventory.equipped.off_hand = stack->instance_id;
  } else if (slot == "main_hand") {
    if (def->kind != ItemKind::Weapon) {
      return reject("main hand needs a weapon");
    }
    if (item_has_property(*def, "two_handed")) {
      actor.inventory.equipped.off_hand.clear();
    }
    actor.inventory.equipped.main_hand = stack->instance_id;
  } else {
    return reject("unknown equipment slot");
  }
  (void)unequip_slot;
  recompute_loadout(actor, items_, bus_);
  log_line(actor.name + " equips " + def->name);
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_unequip(Actor& actor, const Intent& intent) {
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    return reject("inventory management is blocked during combat");
  }
  const std::string slot = intent.slot.empty() ? intent.action_id : intent.slot;
  if (slot == "armor") {
    actor.inventory.equipped.armor.clear();
  } else if (slot == "off_hand") {
    actor.inventory.equipped.off_hand.clear();
  } else if (slot == "main_hand") {
    actor.inventory.equipped.main_hand.clear();
  } else {
    return reject("unknown equipment slot");
  }
  recompute_loadout(actor, items_, bus_);
  log_line(actor.name + " unequips " + slot);
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_use_item(Actor& actor, const Intent& intent) {
  const std::string instance = intent.item_instance.empty() ? intent.action_id : intent.item_instance;
  ItemStack* stack = find_stack_mut(actor.inventory, instance);
  if (stack == nullptr) {
    stack = const_cast<ItemStack*>(find_stack_by_item(actor.inventory, instance));
  }
  if (stack == nullptr) {
    return reject("item is not in the pack");
  }
  const ItemDef* def = find_item(items_, stack->item_id);
  if (def == nullptr || def->kind != ItemKind::Consumable) {
    return reject("that item cannot be used");
  }
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    if (!actor.action_available) {
      return reject("no action remaining");
    }
    actor.action_available = false;
  }
  Actor* target = &actor;
  if (!intent.target_id.empty()) {
    Actor* other = find_actor(intent.target_id);
    if (other == nullptr) {
      return reject("unknown target");
    }
    target = other;
  }
  if (!def->healing.empty()) {
    const int healed = dice_.roll(def->healing).total;
    apply_healing(*target, healed, actor.id);
    log_line(actor.name + " uses " + def->name + " on " + target->name);
  } else if (def->id == "holy_water") {
    apply_damage(*target, dice_.roll("2d6").total, DamageType::Radiant, false, actor.id);
    log_line(actor.name + " throws holy water at " + target->name);
  } else if (def->id == "antitoxin") {
    target->antitoxin = true;
    remove_condition(target->conditions, Condition::Poisoned);
    log_line(target->name + " gains advantage on saves against poison");
  } else if (def->id == "healers_kit" || def->id == "healer_s_kit") {
    if (target->hp <= 0 && target->alive()) {
      add_condition(target->conditions, Condition::Stable);
      log_line(target->name + " is stabilized with a healer's kit");
    }
  } else {
    log_line(actor.name + " uses " + def->name);
  }
  stack->quantity -= 1;
  if (stack->quantity <= 0) {
    const std::string gone = stack->instance_id;
    actor.inventory.items.erase(
        std::remove_if(actor.inventory.items.begin(), actor.inventory.items.end(),
                       [&](const ItemStack& item) { return item.instance_id == gone; }),
        actor.inventory.items.end());
  }
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_transfer_item(Actor& actor, const Intent& intent) {
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    return reject("inventory management is blocked during combat");
  }
  Actor* dest = find_actor(intent.target_id);
  if (dest == nullptr || dest->side != Side::Party) {
    return reject("can only transfer to a party member");
  }
  const std::string instance = intent.item_instance.empty() ? intent.action_id : intent.item_instance;
  ItemStack* stack = find_stack_mut(actor.inventory, instance);
  if (stack == nullptr) {
    return reject("item is not in the pack");
  }
  if (actor.inventory.equipped.main_hand == stack->instance_id) {
    actor.inventory.equipped.main_hand.clear();
  }
  if (actor.inventory.equipped.off_hand == stack->instance_id) {
    actor.inventory.equipped.off_hand.clear();
  }
  if (actor.inventory.equipped.armor == stack->instance_id) {
    actor.inventory.equipped.armor.clear();
  }
  add_item(dest->inventory, items_, stack->item_id, stack->quantity);
  const std::string gone = stack->instance_id;
  actor.inventory.items.erase(
      std::remove_if(actor.inventory.items.begin(), actor.inventory.items.end(),
                     [&](const ItemStack& item) { return item.instance_id == gone; }),
      actor.inventory.items.end());
  recompute_loadout(actor, items_, bus_);
  recompute_loadout(*dest, items_, bus_);
  log_line(actor.name + " gives an item to " + dest->name);
  IntentResult result;
  result.ok = true;
  return result;
}

namespace {
thread_local bool collecting_nearby_drops = false;
}

IntentResult Encounter::resolve_pickup_drop(Actor& actor, const Intent& intent) {
  if (mode_ == PlayMode::Combat && actor.in_combat) {
    return reject("inventory management is blocked during combat");
  }
  if (intent.target_id.empty() && intent.action_id == "collect_all") {
    if (!actor.conscious()) return reject("You cannot collect loot right now.");
    std::vector<std::string> ids;
    for (const WorldDrop& drop : drops_) {
      const GridPos cell{drop.x, drop.y};
      const int distance = grid_distance_feet(actor.position, cell);
      if (distance <= 30 &&
          (distance <= 10 || line_of_sight(map_, actor.world, cell_center_feet(cell)))) {
        ids.push_back(drop.id);
      }
    }
    if (ids.empty()) return reject("There are no visible drops within 30 ft.");
    collecting_nearby_drops = true;
    IntentResult result;
    result.ok = true;
    for (const std::string& id : ids) {
      Intent pickup;
      pickup.type = IntentType::PickupDrop;
      pickup.actor_id = actor.id;
      pickup.target_id = id;
      const IntentResult picked = resolve_pickup_drop(actor, pickup);
      if (!picked.ok) {
        result = picked;
        break;
      }
    }
    collecting_nearby_drops = false;
    return result;
  }
  const std::string drop_id = intent.target_id.empty() ? intent.action_id : intent.target_id;
  auto it = std::find_if(drops_.begin(), drops_.end(),
                         [&](const WorldDrop& drop) { return drop.id == drop_id; });
  if (it == drops_.end()) {
    return reject("unknown loot drop");
  }
  if (!collecting_nearby_drops && grid_distance_feet(actor.position, GridPos{it->x, it->y}) > 10) {
    return reject("loot is too far away");
  }
  for (const ItemStack& stack : it->items) {
    add_item(actor.inventory, items_, stack.item_id, stack.quantity);
  }
  if (it->gold_copper > 0) {
    split_gold_among_party(actor, it->gold_copper, "loot");
  }
  auto describe_drop = [&](const WorldDrop& d) {
    std::string text;
    auto append = [&](const std::string& part) {
      if (!text.empty()) text += ", ";
      text += part;
    };
    for (const ItemStack& stack : d.items) {
      const ItemDef* def = find_item(items_, stack.item_id);
      std::string name = def != nullptr && !def->name.empty() ? def->name : stack.item_id;
      if (stack.quantity > 1) name += " x" + std::to_string(stack.quantity);
      append(name);
    }
    if (d.gold_copper > 0) append(format_coins(d.gold_copper));
    return text.empty() ? std::string("") : ": " + text;
  };
  log_line(actor.name + " picks up loot" + describe_drop(*it));
  GameplayEvent event;
  event.key = "loot";
  event.source_id = actor.id;
  event.x_feet = actor.world.x;
  event.y_feet = actor.world.y;
  emit_gameplay(std::move(event));
  drops_.erase(it);
  IntentResult result;
  result.ok = true;
  return result;
}

void Encounter::apply_immersion_overlay(const ImmersionDef& overlay) {
  immersion_ = merge_immersion(immersion_, overlay);
}

int Encounter::save_aura_bonus(const Actor& saver) const {
  int bonus = 0;
  for (const Actor& other : actors_) {
    if (!other.conscious() || !other.has_feature("aura_of_protection")) {
      continue;
    }
    if (other.side != saver.side) {
      continue;
    }
    if (grid_distance_feet(other.position, saver.position) > 10) {
      continue;
    }
    bonus = std::max(bonus, std::max(1, other.abilities.modifier(Ability::Charisma)));
  }
  return bonus;
}

bool Encounter::aura_blocks_condition(const Actor& target, Condition condition) const {
  for (const Actor& other : actors_) {
    if (!other.conscious() || other.side != target.side) {
      continue;
    }
    if (grid_distance_feet(other.position, target.position) > 10) {
      continue;
    }
    if (condition == Condition::Frightened && other.has_feature("aura_of_courage")) {
      return true;
    }
    if (condition == Condition::Charmed && other.has_feature("aura_of_devotion")) {
      return true;
    }
  }
  if (target.raging && (target.has_feature("mindless_rage") ||
                        (target.has_feature("rage") && target.level >= 6 &&
                         target.class_name.find("arbarian") != std::string::npos)) &&
      (condition == Condition::Frightened || condition == Condition::Charmed)) {
    return true;
  }
  return false;
}

void Encounter::apply_save_auras(const Actor& saver, CheckResult& save) const {
  const int bonus = save_aura_bonus(saver);
  if (bonus > 0) {
    save.total += bonus;
    save.success = save.total >= save.dc;
  }
  Actor& mutable_saver = const_cast<Actor&>(saver);
  if (mutable_saver.resistance_ready) {
    mutable_saver.resistance_ready = false;
    save.total += dice_.roll("1d4").total;
    save.success = save.total >= save.dc;
  }
}

IntentResult Encounter::resolve_feature(Actor& actor, const Intent& intent) {
  std::string feature = intent.action_id;
  if (feature == "use_feature") {
    feature.clear();
  }
  if (feature == "stillness_of_mind") {
    if (!actor.has_feature("stillness_of_mind")) {
      return reject("Stillness of Mind is not available");
    }
    if (!actor.action_available) {
      return reject("no action remaining");
    }
    actor.action_available = false;
    remove_condition(actor.conditions, Condition::Charmed);
    remove_condition(actor.conditions, Condition::Frightened);
    actor.charmed_by.clear();
    actor.fear_source_id.clear();
    log_line(actor.name + " uses Stillness of Mind");
  } else if (feature == "wholeness_of_body") {
    if (!actor.has_feature("wholeness_of_body") || !actor.wholeness_available) {
      return reject("Wholeness of Body is not available");
    }
    if (!actor.action_available) {
      return reject("no action remaining");
    }
    actor.action_available = false;
    actor.wholeness_available = false;
    apply_healing(actor, actor.level * 3, actor.id);
    log_line(actor.name + " uses Wholeness of Body");
  } else if (feature == "divine_intervention") {
    if (!actor.has_feature("divine_intervention") || !actor.divine_intervention_available) {
      return reject("Divine Intervention is not available");
    }
    if (!actor.action_available) {
      return reject("no action remaining");
    }
    actor.action_available = false;
    const int roll = dice_.roll("1d100").total;
    if (roll <= actor.level) {
      actor.divine_intervention_available = false;
      for (Actor& ally : actors_) {
        if (ally.side == actor.side && ally.conscious() &&
            grid_distance_feet(actor.position, ally.position) <= 30) {
          apply_healing(ally, dice_.roll("2d10").total + actor.level, actor.id);
        }
      }
      log_line(actor.name + " calls on Divine Intervention and it succeeds");
    } else {
      log_line(actor.name + " calls on Divine Intervention and it fails");
    }
  } else if (feature == "indomitable") {
    if (!actor.has_feature("indomitable") || actor.indomitable_remaining <= 0) {
      return reject("Indomitable is not available");
    }
    if (!actor.last_save_failed) {
      return reject("Indomitable needs a failed save");
    }
    actor.indomitable_remaining -= 1;
    const int natural = dice_.roll("1d20").total;
    actor.last_save_total += natural - actor.last_save_natural;
    actor.last_save_natural = natural;
    actor.last_save_failed = actor.last_save_total < actor.last_save_dc;
    log_line(actor.name + " uses Indomitable and rolls " + std::to_string(actor.last_save_total) +
             " vs DC " + std::to_string(actor.last_save_dc) +
             (actor.last_save_failed ? " FAIL" : " SUCCESS"));
  } else if (feature == "countercharm") {
    if (!actor.has_feature("countercharm")) {
      return reject("Countercharm is not available");
    }
    if (!actor.action_available) {
      return reject("no action remaining");
    }
    actor.action_available = false;
    for (Actor& ally : actors_) {
      if (ally.side == actor.side && ally.conscious() &&
          grid_distance_feet(actor.position, ally.position) <= 30) {
        ally.countercharm_active = true;
      }
    }
    log_line(actor.name + " begins a Countercharm");
  } else if (feature == "dark_ones_own_luck") {
    if (!actor.has_feature("dark_ones_own_luck") || !actor.dark_ones_luck_available) {
      return reject("Dark One's Own Luck is not available");
    }
    actor.dark_ones_luck_available = false;
    const int luck = dice_.roll("1d10").total;
    if (actor.last_save_failed) {
      actor.last_save_total += luck;
      actor.last_save_failed = actor.last_save_total < actor.last_save_dc;
    }
    log_line(actor.name + " uses Dark One's Own Luck and adds " + std::to_string(luck));
  } else if (feature == "fiendish_resilience") {
    if (!actor.has_feature("fiendish_resilience")) {
      return reject("Fiendish Resilience is not available");
    }
    actor.chosen_resistance = intent.target_id.empty() ? "fire" : intent.target_id;
    seed_class_resources(actor);
    log_line(actor.name + " gains Fiendish Resilience");
  } else if (feature == "font_of_magic") {
    const int slot = intent.slot_level > 0 ? intent.slot_level : 1;
    const int cost = slot <= 1 ? 2 : slot == 2 ? 3 : slot == 3 ? 5 : slot == 4 ? 6 : slot == 5 ? 7 : 0;
    if (!actor.has_feature("font_of_magic") || cost <= 0 || actor.sorcery_points < cost) {
      return reject("Font of Magic cannot create that slot");
    }
    actor.sorcery_points -= cost;
    if (static_cast<int>(actor.slots_remaining.size()) <= slot) {
      actor.slots_remaining.resize(static_cast<std::size_t>(slot) + 1, 0);
    }
    actor.slots_remaining[static_cast<std::size_t>(slot)] += 1;
    log_line(actor.name + " creates a level " + std::to_string(slot) + " spell slot");
  } else if (feature == "empowered_spell") {
    if (!actor.has_feature("metamagic") || actor.sorcery_points < 1) {
      return reject("Empowered Spell is not available");
    }
    actor.sorcery_points -= 1;
    actor.empowered_spell_armed = true;
    log_line(actor.name + " readies Empowered Spell");
  } else {
    return reject("unknown class feature");
  }
  IntentResult result;
  result.ok = true;
  return result;
}


void Encounter::add_elevation_cells(const std::vector<std::tuple<int, int, int>>& cells) {
  for (const auto& [x, y, feet] : cells) {
    GridPos pos{x, y};
    if (map_.in_bounds(pos)) {
      map_.set_elevation(pos, feet);
    }
  }
}

int Encounter::high_ground_modifier(const Actor& attacker, const Actor& target) const {
  if (rules_.high_ground_bonus <= 0) {
    return 0;
  }
  const int diff = map_.elevation_at(attacker.position) - map_.elevation_at(target.position);
  if (diff >= 5) {
    return rules_.high_ground_bonus;
  }
  if (diff <= -5) {
    return -rules_.high_ground_bonus;
  }
  return 0;
}

MovePreview Encounter::preview_move(const std::string& actor_id, GridPos goal) const {
  MovePreview out;
  const Actor* actor = find_actor(actor_id);
  if (actor == nullptr || !actor->alive()) {
    out.error = "unknown or dead actor";
    return out;
  }
  out.movement_remaining = actor->movement_remaining;
  out.dash_available =
      actor->action_available ||
      (actor->bonus_available && actor->has_feature("cunning_action"));
  if (!map_.in_bounds(goal) || map_.is_blocked(goal)) {
    out.error = "destination is blocked";
    return out;
  }
  if (goal == actor->position) {
    out.ok = true;
    out.in_range = true;
    return out;
  }
  PathQuery query = path_query_for(*actor, goal);
  const int dash_budget = actor->movement_remaining + actor->speed;
  query.movement_remaining = std::max(dash_budget, map_.width * map_.height * kFeetPerSquare);
  PathResult path = find_path(map_, query);
  if (!path.ok) {
    out.error = "no path to destination";
    return out;
  }
  out.ok = true;
  out.steps = path.steps;
  out.cost_feet = path.cost_feet;
  out.in_range = path.cost_feet <= actor->movement_remaining;
  out.dash_reachable = !out.in_range && out.dash_available && path.cost_feet <= dash_budget;
  out.out_of_range = !out.in_range && !out.dash_reachable;

  if (!actor->disengaged && !out.steps.empty()) {
    GridPos prev = actor->position;
    for (const GridPos& step : out.steps) {
      for (const Actor& other : actors_) {
        if (other.id == actor->id || !other.conscious() || !hostile(*actor, other) ||
            !other.reaction_available || other.surprised) {
          continue;
        }
        int reach = 5;
        for (const WeaponAttack& atk : other.attacks) {
          if (atk.kind != "ranged" && atk.reach_feet > reach) {
            reach = atk.reach_feet;
          }
        }
        if (grid_distance_feet(other.position, prev) <= reach &&
            grid_distance_feet(other.position, step) > reach) {
          out.provokes_oa = true;
          if (std::find(out.oa_reactors.begin(), out.oa_reactors.end(), other.id) ==
              out.oa_reactors.end()) {
            out.oa_reactors.push_back(other.id);
          }
        }
      }
      prev = step;
    }
  }
  return out;
}

std::optional<GridPos> Encounter::spell_approach(const std::string& actor_id,
                                                 const std::string& spell_id,
                                                 const std::string& target_id) const {
  if (mode_ != PlayMode::Combat || finished_ || pending_.active) {
    return std::nullopt;
  }
  const Actor* actor = find_actor(actor_id);
  const Actor* target = find_actor(target_id);
  const Spell* spell = find_spell(spell_id);
  if (actor == nullptr || target == nullptr || spell == nullptr || !actor->conscious() ||
      !target->alive() || actor == target || !actor->armor_proficient ||
      !knows_spell(*actor, spell->id)) {
    return std::nullopt;
  }
  if (!spell->area.empty() && lower_copy(spell->area) != "none") {
    return std::nullopt;
  }
  const bool bonus = is_bonus_casting(*spell);
  if ((bonus && !actor->bonus_available) || (!bonus && !actor->action_available)) {
    return std::nullopt;
  }
  if (spell->level > 0) {
    const int slot = choose_slot_level(*actor, *spell, 0);
    if (slot <= 0 || static_cast<std::size_t>(slot) >= actor->slots_remaining.size() ||
        actor->slots_remaining[static_cast<std::size_t>(slot)] <= 0) {
      return std::nullopt;
    }
  }
  const int range = parse_range_feet(*spell);
  if (range <= 0) {
    return std::nullopt;
  }
  const std::string resolution = lower_copy(spell->resolution);
  const bool needs_sight =
      !spell->ignore_cover && (resolution == "spell_attack" || resolution == "auto");
  const bool ranged = range > 5 && !(resolution == "spell_attack" && spell->attack_kind == "melee");
  auto valid = [&](GridPos cell) {
    if (grid_distance_feet(cell, target->position) > range) {
      return false;
    }
    return !needs_sight || cover_from_obstacles(map_, cell, target->position) != Cover::Total;
  };
  if (valid(actor->position)) {
    return std::nullopt;
  }

  auto cells = reachable(actor_id);
  std::stable_sort(cells.begin(), cells.end(),
                   [](const auto& a, const auto& b) { return a.second < b.second; });
  std::optional<GridPos> best;
  int best_score = std::numeric_limits<int>::max();
  for (const auto& [cell, cost] : cells) {
    if (cell == actor->position || cell == target->position || cost > actor->movement_remaining ||
        cost >= best_score || !valid(cell)) {
      continue;
    }
    bool blocked = false;
    int penalty = 0;
    for (const Actor& other : actors_) {
      if (other.id != actor->id && other.alive() && other.position == cell) {
        blocked = true;
      }
      if (ranged && other.conscious() && hostile(*actor, other) &&
          grid_distance_feet(cell, other.position) <= 5) {
        penalty = 20;
      }
    }
    if (!spell->ignore_cover) {
      const Cover target_cover = cover_from_obstacles(map_, cell, target->position);
      if (target_cover == Cover::Half) {
        penalty += 10;
      } else if (target_cover == Cover::ThreeQuarters) {
        penalty += 25;
      }
    }
    if (blocked || cost + penalty >= best_score) {
      continue;
    }
    const MovePreview move = preview_move(actor_id, cell);
    if (!move.ok || !move.in_range || move.provokes_oa) {
      continue;
    }
    bool unsafe = false;
    for (const GridPos& step : move.steps) {
      if (surfaces_.at(step) != nullptr) {
        unsafe = true;
      }
      for (const TrapRuntime& trap : traps_) {
        if (trap.detected && !trap.disarmed && !trap.triggered) {
          for (const auto& entry : trap.def.cells) {
            if (entry.first == step.x && entry.second == step.y) {
              unsafe = true;
            }
          }
        }
      }
    }
    if (!unsafe) {
      best = cell;
      best_score = cost + penalty;
    }
  }
  return best;
}

AttackPreview Encounter::preview_attack(const std::string& actor_id,
                                        const std::string& target_id,
                                        const std::string& attack_name) const {
  AttackPreview out;
  const Actor* attacker = find_actor(actor_id);
  const Actor* target = find_actor(target_id);
  if (attacker == nullptr || target == nullptr || !attacker->alive() || !target->alive()) {
    out.error = "invalid attacker or target";
    return out;
  }
  out.distance_feet = grid_distance_feet(attacker->position, target->position);
  const Cover cov = cover_from_obstacles(map_, attacker->position, target->position);
  out.cover = cover_name(cov);
  out.cover_ac_bonus = cover_ac_bonus(cov);
  out.high_ground_bonus = high_ground_modifier(*attacker, *target);

  auto calc_hit_pct = [](int bonus, int ac, int crit_on, RollMode mode) -> std::pair<int, int> {
    int hits = 0;
    int crits = 0;
    for (int face = 1; face <= 20; ++face) {
      if (face == 1) {
        continue;
      }
      const bool is_crit = face >= crit_on;
      if (is_crit) {
        crits += 1;
      }
      if (is_crit || face + bonus >= ac) {
        hits += 1;
      }
    }
    const double p = static_cast<double>(hits) / 20.0;
    const double pc = static_cast<double>(crits) / 20.0;
    double eff_p = p;
    double eff_pc = pc;
    if (mode == RollMode::Advantage) {
      eff_p = 1.0 - (1.0 - p) * (1.0 - p);
      eff_pc = 1.0 - (1.0 - pc) * (1.0 - pc);
    } else if (mode == RollMode::Disadvantage) {
      eff_p = p * p;
      eff_pc = pc * pc;
    }
    return {static_cast<int>(std::lround(eff_p * 100.0)),
            static_cast<int>(std::lround(eff_pc * 100.0))};
  };

  auto fill_damage_range = [&](const std::string& notation, int flat_extra) {
    out.damage_dice = notation;
    if (notation.empty()) {
      return;
    }
    try {
      const DiceExpr expr = parse_dice(notation);
      out.min_damage = std::max(0, expr.count + expr.modifier + flat_extra);
      out.max_damage = std::max(0, expr.count * expr.sides + expr.modifier + flat_extra);
    } catch (...) {
    }
  };

  // Check if attack_name refers to a known spell first.
  auto spell_it = spells_.find(attack_name);
  if (spell_it != spells_.end()) {
    const Spell& spell = spell_it->second;
    out.ok = true;
    out.range_feet = spell.range_feet > 0 ? spell.range_feet : 5;
    out.in_range = out.distance_feet <= out.range_feet;
    if (!out.in_range) {
      out.reasons.push_back("Out of range");
    }
    const std::string dmg = current_spell_damage(*attacker, spell, spell.level);
    fill_damage_range(dmg, 0);
    out.damage_type = spell.damage_type;
    if (spell.resolution == "save") {
      out.is_save = true;
      out.save_ability = spell.save_ability;
      out.save_dc = attacker->spellcasting.save_dc;
      Ability ab = Ability::Dexterity;
      try {
        ab = parse_ability(spell.save_ability);
      } catch (...) {
      }
      int save_mod = target->abilities.modifier(ab);
      if (target->proficient_in_save(ab)) {
        save_mod += proficiency_bonus(target->level);
      }
      if (!spell.ignore_cover && ab == Ability::Dexterity) {
        save_mod += cover_save_bonus(cov);
      }
      int fails = 0;
      for (int face = 1; face <= 20; ++face) {
        if (face + save_mod < out.save_dc) {
          fails += 1;
        }
      }
      out.hit_chance = static_cast<int>(std::lround((static_cast<double>(fails) / 20.0) * 100.0));
      out.crit_chance = 0;
      return out;
    }
    if (spell.resolution == "auto" || spell.resolution == "heal" || spell.resolution == "buff") {
      out.hit_chance = 100;
      out.crit_chance = 0;
      return out;
    }
    WeaponAttack dummy;
    dummy.kind = spell.attack_kind.empty() ? "ranged" : spell.attack_kind;
    dummy.range_normal = out.range_feet;
    dummy.range_long = out.range_feet;
    const RollMode mode = attack_roll_mode(*attacker, *target, dummy, true);
    out.advantage = mode == RollMode::Advantage;
    out.disadvantage = mode == RollMode::Disadvantage;
    out.attack_bonus = attacker->spellcasting.attack_bonus + out.high_ground_bonus;
    out.target_ac = effective_armor_class(*attacker, *target, spell.ignore_cover);
    if (cov == Cover::Total && !spell.ignore_cover) {
      out.hit_chance = 0;
      out.in_range = false;
      out.reasons.push_back("Total Cover");
      return out;
    }
    auto [hp, cp] = calc_hit_pct(out.attack_bonus, out.target_ac, 20, mode);
    out.hit_chance = hp;
    out.crit_chance = cp;
    if (out.high_ground_bonus > 0) {
      out.reasons.push_back("+" + std::to_string(out.high_ground_bonus) + " High Ground");
    } else if (out.high_ground_bonus < 0) {
      out.reasons.push_back(std::to_string(out.high_ground_bonus) + " Low Ground");
    }
    if (!spell.ignore_cover && out.cover_ac_bonus > 0) {
      out.reasons.push_back(std::string(cov == Cover::Half ? "Half Cover (+2 AC)" : "3/4 Cover (+5 AC)"));
    }
    if (out.advantage) out.reasons.push_back("Advantage");
    if (out.disadvantage) out.reasons.push_back("Disadvantage");
    return out;
  }

  // Otherwise resolve weapon attack.
  const WeaponAttack* chosen = nullptr;
  for (const WeaponAttack& atk : attacker->attacks) {
    if (attack_name.empty() || atk.name == attack_name) {
      chosen = &atk;
      break;
    }
  }
  if (chosen == nullptr) {
    out.error = "unknown attack";
    return out;
  }
  out.ok = true;
  out.range_feet = chosen->kind == "ranged"
                       ? (chosen->range_long > 0 ? chosen->range_long : chosen->range_normal)
                       : (chosen->reach_feet > 0 ? chosen->reach_feet : 5);
  out.in_range = out.distance_feet <= out.range_feet;
  if (!out.in_range) {
    out.reasons.push_back("Out of range");
  }
  if (cov == Cover::Total) {
    out.in_range = false;
    out.hit_chance = 0;
    out.reasons.push_back("Total Cover");
    return out;
  }
  const RollMode mode = attack_roll_mode(*attacker, *target, *chosen, false);
  out.advantage = mode == RollMode::Advantage;
  out.disadvantage = mode == RollMode::Disadvantage;
  out.attack_bonus = weapon_attack_bonus(*attacker, *chosen) + out.high_ground_bonus;
  out.target_ac = effective_armor_class(*attacker, *target, false);
  const int crit_on = attacker->has_feature("improved_critical") ? 19 : 20;
  auto [hp, cp] = calc_hit_pct(out.attack_bonus, out.target_ac, crit_on, mode);
  out.hit_chance = hp;
  out.crit_chance = cp;
  const int extra_dmg = rage_damage_bonus(*attacker) + favored_enemy_bonus(*attacker, *target);
  fill_damage_range(chosen->damage, extra_dmg);
  out.damage_type = damage_type_name(chosen->damage_type);

  if (out.high_ground_bonus > 0) {
    out.reasons.push_back("+" + std::to_string(out.high_ground_bonus) + " High Ground");
  } else if (out.high_ground_bonus < 0) {
    out.reasons.push_back(std::to_string(out.high_ground_bonus) + " Low Ground");
  }
  if (out.cover_ac_bonus > 0) {
    out.reasons.push_back(std::string(cov == Cover::Half ? "Half Cover (+2 AC)" : "3/4 Cover (+5 AC)"));
  }
  if (out.advantage) out.reasons.push_back("Advantage");
  if (out.disadvantage) out.reasons.push_back("Disadvantage");
  return out;
}


void Encounter::create_surface(const std::string& surface_id, const std::vector<GridPos>& cells,
                               int duration_rounds, int save_dc, const std::string& source_id) {
  if (surfaces_.definitions().empty()) {
    surfaces_.set_definitions(default_surface_defs());
  }
  SurfaceChangeResult res =
      surfaces_.apply_surface(map_, surface_id, cells, duration_rounds, save_dc, source_id);
  auto sync_diff = [&](GridPos pos) {
    if (!map_.in_bounds(pos)) return;
    const std::size_t i = static_cast<std::size_t>(map_.index(pos));
    const bool base = i < base_difficult_.size() && base_difficult_[i] != 0;
    map_.set_difficult(pos, base || surfaces_.is_difficult(pos));
  };
  for (const ActiveSurfaceCell& c : res.created) {
    sync_diff({c.x, c.y});
    emit_runtime_signal("combat.surface_created", c.surface_id,
                        std::to_string(c.x) + "," + std::to_string(c.y));
  }
  for (const ActiveSurfaceCell& c : res.changed) {
    sync_diff({c.x, c.y});
    emit_runtime_signal("combat.surface_changed", c.surface_id,
                        std::to_string(c.x) + "," + std::to_string(c.y));
  }
  for (const GridPos& pos : res.cleared) {
    sync_diff(pos);
    emit_runtime_signal("combat.surface_cleared", "",
                        std::to_string(pos.x) + "," + std::to_string(pos.y));
  }
  for (const SurfaceBurst& burst : res.bursts) {
    for (Actor& actor : actors_) {
      if (!actor.alive() || actor.position != burst.pos) {
        continue;
      }
      int dmg = dice_.roll(burst.damage).total;
      if (!burst.save_ability.empty()) {
        CheckRequest req;
        req.scores = actor.abilities;
        req.ability = parse_ability(burst.save_ability);
        req.dc = burst.save_dc;
        req.level = actor.level;
        req.proficient = actor.proficient_in_save(req.ability);
        CheckResult save = saving_throw(dice_, req, bus_);
        if (save.success) {
          dmg /= 2;
        }
      }
      if (dmg > 0) {
        DamageType dt = DamageType::Fire;
        try {
          dt = parse_damage_type(burst.damage_type);
        } catch (...) {
        }
        apply_damage(actor, dmg, dt, false, burst.source_id);
      }
    }
  }
  check_finished();
}

void Encounter::clear_surface(const std::vector<GridPos>& cells) {
  auto removed = surfaces_.clear_cells(cells);
  for (const GridPos& pos : removed) {
    if (map_.in_bounds(pos)) {
      const std::size_t i = static_cast<std::size_t>(map_.index(pos));
      const bool base = i < base_difficult_.size() && base_difficult_[i] != 0;
      map_.set_difficult(pos, base);
    }
    emit_runtime_signal("combat.surface_cleared", "",
                        std::to_string(pos.x) + "," + std::to_string(pos.y));
  }
}

void Encounter::tick_surfaces() {
  auto expired = surfaces_.tick_round();
  for (const GridPos& pos : expired) {
    if (map_.in_bounds(pos)) {
      const std::size_t i = static_cast<std::size_t>(map_.index(pos));
      const bool base = i < base_difficult_.size() && base_difficult_[i] != 0;
      map_.set_difficult(pos, base);
    }
    emit_runtime_signal("combat.surface_cleared", "",
                        std::to_string(pos.x) + "," + std::to_string(pos.y));
  }
}

void Encounter::apply_surface_effect_to(Actor& actor) {
  if (!actor.alive()) {
    return;
  }
  const ActiveSurfaceCell* cell = surfaces_.at(actor.position);
  if (cell == nullptr) {
    return;
  }
  const SurfaceDef* def = surfaces_.find_def(cell->surface_id);
  if (def == nullptr) {
    return;
  }
  bool saved = false;
  if (!def->save_ability.empty()) {
    CheckRequest req;
    req.scores = actor.abilities;
    req.ability = parse_ability(def->save_ability);
    req.dc = cell->save_dc > 0 ? cell->save_dc : def->save_dc;
    req.level = actor.level;
    req.proficient = actor.proficient_in_save(req.ability);
    CheckResult save = saving_throw(dice_, req, bus_);
    saved = save.success;
    log_line(actor.name + (saved ? " succeeds on " : " fails ") + def->name + " save");
    if (!saved && !def->condition_on_fail.empty()) {
      try {
        add_condition(actor.conditions, parse_condition(def->condition_on_fail));
        log_line(actor.name + " becomes " + def->condition_on_fail + " from " + def->name);
      } catch (...) {
      }
    }
  }
  if (!def->damage.empty()) {
    int dmg = dice_.roll(def->damage).total;
    if (saved) {
      dmg = def->half_on_save ? (dmg / 2) : 0;
    }
    if (dmg > 0) {
      DamageType dt = DamageType::Fire;
      try {
        dt = parse_damage_type(def->damage_type);
      } catch (...) {
      }
      apply_damage(actor, dmg, dt, false, cell->source_id);
    }
  }
}

}  // namespace hexcore

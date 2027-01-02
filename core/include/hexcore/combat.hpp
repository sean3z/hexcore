// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"
#include "hexcore/check.hpp"
#include "hexcore/content.hpp"
#include "hexcore/models.hpp"
#include "hexcore/cover.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/grid.hpp"
#include "hexcore/immersion.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/modifier.hpp"
#include "hexcore/narrative.hpp"
#include "hexcore/rest.hpp"
#include "hexcore/shop.hpp"
#include "hexcore/rules.hpp"
#include "hexcore/sounds.hpp"
#include "hexcore/spell_vfx.hpp"
#include "hexcore/surface.hpp"
#include "hexcore/vision.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <unordered_set>
#include <vector>

namespace hexcore {

enum class PlayMode { Exploration, Combat };

enum class IntentType {
  Move,
  Attack,
  CastSpell,
  Dash,
  Disengage,
  Dodge,
  SecondWind,
  Stand,
  EndTurn,
  ExploreMove,
  SelectLeader,
  ClaimControl,
  SetFollow,
  Hide,
  Unhide,
  ActionSurge,
  ChannelDivinity,
  ArcaneRecovery,
  ShortRest,
  LongRest,
  SpendHitDie,
  React,
  DeclineReaction,
  OpenContainer,
  TakeItem,
  EquipItem,
  UnequipItem,
  UseItem,
  TransferItem,
  PickupDrop,
  StartDialogue,
  ChooseDialogue,
  EndDialogue,
  Search,
  DisarmTrap,
  LegendaryAction,
  Rage,
  RecklessAttack,
  LayOnHands,
  BardicInspiration,
  StunningStrike,
  ShopBuy,
  ShopSell,
  GiveGold,
  CloseShop,
  RestReady,
  RestDecline,
  RestCancel,
  RestHitDice,
  OpenDoor,
  CloseDoor,
  Help,
  Ready,
  Shove,
  Grapple,
  OffhandAttack,
  Attune,
  SpendInspiration,
  GrantInspiration,
  Jump,
  Climb,
  Swim,
  Fall,
  BreathWeapon,
  UseFeature,
  SmokeClear,
  Throw
};

// Client-submitted intent. The host validates and resolves it.
struct Intent {
  IntentType type = IntentType::EndTurn;
  std::string actor_id;
  std::string target_id;
  std::string action_id;
  std::string player_id;
  GridPos destination;
  GridPos aim;
  float dest_x_feet = 0.0f;
  float dest_y_feet = 0.0f;
  bool world_destination = false;
  std::vector<std::string> missile_targets;
  std::vector<std::string> bless_targets;
  int slot_level = 0;
  bool ritual = false;
  int hit_dice = 1;
  std::string item_instance;
  std::string slot;
  int quantity = 1;
  int copper = 0;
};

struct IntentResult {
  bool ok = false;
  std::string error;
  bool needs_reaction = false;
};

struct PendingReaction {
  bool active = false;
  std::string reactor_id;
  std::string kind;  // opportunity_attack, shield
  std::string trigger_id;
  std::string attack_name;
  GridPos from;
  GridPos to;
};

struct CombatLogLine {
  std::uint64_t sequence = 0;
  std::string text;
};

enum class FogState { Unseen = 0, Explored = 1, Visible = 2 };

struct TrapRuntime {
  EncounterTrap def;
  bool detected = false;
  bool disarmed = false;
  bool triggered = false;
  bool warned = false;
  bool crossing_allowed = false;
};

struct AreaDoorRuntime {
  EncounterDoor def;
  bool closed = true;
  bool locked = false;
  bool revealed = false;
};

struct AreaDoorSaveState {
  std::string id;
  bool closed = true;
  bool locked = false;
  bool revealed = false;
};

struct NoticeResult {
  bool noticed = false;
  bool rolled = false;
  int perception = 0;
  int stealth_total = 0;
  std::string observer_id;
  std::string subject_id;
};

struct MovePreview {
  bool ok = false;
  std::vector<GridPos> steps;
  int cost_feet = 0;
  int movement_remaining = 0;
  bool in_range = false;
  bool dash_reachable = false;
  bool dash_available = false;
  bool out_of_range = false;
  bool provokes_oa = false;
  std::vector<std::string> oa_reactors;
  std::string error;
};

struct AttackPreview {
  bool ok = false;
  bool in_range = false;
  bool is_save = false;
  int distance_feet = 0;
  int range_feet = 5;
  int hit_chance = 0;
  int crit_chance = 5;
  int attack_bonus = 0;
  int target_ac = 10;
  int min_damage = 0;
  int max_damage = 0;
  std::string damage_dice;
  std::string damage_type;
  std::string cover = "none";
  int cover_ac_bonus = 0;
  int high_ground_bonus = 0;
  bool advantage = false;
  bool disadvantage = false;
  std::string save_ability;
  int save_dc = 0;
  std::vector<std::string> reasons;
  std::string error;
};

// Host-authoritative encounter. Networking is not implemented; clients would
// submit Intent values and the host would resolve them.
class Encounter {
 public:
  Encounter(DiceEngine& dice, EventBus* bus = nullptr);

  void load_from_data_root(const std::string& data_root);
  void load_from_data_root(const std::string& data_root,
                           const std::string& encounter_relative,
                           std::uint64_t procedural_seed = 0);
  void start();
  void start_exploration();
  void start_in_place_combat(const std::string& reason, int radius_feet = 0);
  void apply_combat_grid(const GridMap& grid);
  void setup_single_player(const std::string& player_id, const std::string& leader_id);

  IntentResult submit(const Intent& intent);
  bool run_ai_if_needed();
  void advance_exploration(float seconds);
  bool evaluate_notice();

  const GridMap& map() const { return map_; }
  void add_blocked_cells(const std::vector<GridPos>& cells);
  void add_elevation_cells(const std::vector<std::tuple<int, int, int>>& cells);
  int high_ground_modifier(const Actor& attacker, const Actor& target) const;
  MovePreview preview_move(const std::string& actor_id, GridPos goal) const;
  AttackPreview preview_throw(const std::string& actor_id, const std::string& target_id,
                              const std::string& item_ref) const;
  AttackPreview preview_attack(const std::string& actor_id, const std::string& target_id,
                               const std::string& attack_name = {}) const;
  std::optional<GridPos> spell_approach(const std::string& actor_id, const std::string& spell_id,
                                        const std::string& target_id) const;
  const std::vector<Actor>& actors() const { return actors_; }
  const std::vector<std::string>& turn_order() const { return turn_order_; }
  const std::vector<CombatLogLine>& combat_log() const { return combat_log_; }
  const std::vector<GameplayEvent>& gameplay_events() const;
  const std::vector<SpellEvent>& spell_events() const { return spell_events_; }
  const std::vector<LingerZone>& linger_zones() const { return linger_zones_; }
  const SurfaceLayer& surfaces() const { return surfaces_; }
  void create_surface(const std::string& surface_id, const std::vector<GridPos>& cells,
                      int duration_rounds = 0, int save_dc = 0,
                      const std::string& source_id = {});
  void clear_surface(const std::vector<GridPos>& cells);
  void tick_surfaces();
  void apply_surface_effect_to(Actor& actor);
  const SoundMap& sound_map() const { return sound_map_; }
  void emit_gameplay(GameplayEvent event) const;
  ResolvedSpellVfx spell_vfx_for(const std::string& spell_id) const;
  std::vector<GridPos> preview_spell_area(const std::string& spell_id, GridPos origin, GridPos aim) const;
  const DiceEngine& dice() const { return dice_; }
  const std::vector<LightSource>& lights() const { return lights_; }
  AmbientLight ambient() const { return ambient_; }
  PlayMode mode() const { return mode_; }
  const std::string& leader_id() const { return leader_id_; }
  const std::vector<std::string>& deferred_join_ids() const { return deferred_join_ids_; }
  int join_radius_feet() const { return join_radius_feet_; }
  int notice_radius_feet() const { return notice_radius_feet_; }
  int effective_notice_radius_feet() const;
  bool has_line_of_sight(const std::string& attacker_id, const std::string& target_id) const;
  const std::string& encounter_id() const { return encounter_id_; }
  const std::string& encounter_name() const { return encounter_name_; }
  const std::string& region_name() const { return region_name_; }
  const std::string& current_sub_area_id() const { return current_sub_area_id_; }
  const std::string& current_sub_area_name() const { return current_sub_area_name_; }
  bool in_interior() const { return in_interior_; }
  const std::vector<std::string>& active_roof_groups() const { return active_roof_groups_; }
  const std::vector<SubAreaDef>& sub_areas() const { return sub_areas_; }
  void register_sub_area(const SubAreaDef& area);
  void evaluate_sub_areas();
  const std::string& formation() const { return formation_; }
  void set_formation(const std::string& formation);
  const std::string& map_scene() const { return map_scene_; }
  const std::optional<GeneratedDungeon>& generated_dungeon() const { return generated_dungeon_; }
  const ImmersionDef& immersion() const { return immersion_; }
  void apply_immersion_overlay(const ImmersionDef& overlay);
  void apply_rest_overlay(const std::string& rest, const RestInterrupt& interrupt);
  void set_connected_players(const std::vector<std::string>& players,
                             const std::string& host_player_id);
  const std::vector<std::string>& connected_players() const { return connected_players_; }
  const RestState& rest() const { return rest_; }
  const std::string& rest_permission() const { return rest_permission_; }
  int hours_since_long_rest() const { return hours_since_long_rest_; }
  void set_hours_since_long_rest(int hours) { hours_since_long_rest_ = hours; }
  // Advances the in-game rest clock. Hours at or below zero are ignored.
  void advance_time(int hours);
  void set_rest_permission_for_test(const std::string& rest) { rest_permission_ = rest; }
  int pending_xp_share() const { return pending_xp_share_; }
  bool xp_ready() const { return xp_ready_; }
  void mark_xp_claimed() { xp_ready_ = false; }
  bool combat_active() const { return mode_ == PlayMode::Combat && !turn_order_.empty(); }
  bool actor_in_combat(const std::string& actor_id) const;
  WorldPos combat_zone_center() const { return zone_center_; }
  std::vector<WorldPos> combat_zone_anchors() const;

  int round() const { return round_; }
  int turn_index() const { return turn_index_; }
  bool started() const { return started_; }
  bool finished() const { return finished_; }
  std::string winner() const { return winner_; }
  const Actor* current_actor() const;
  Actor* find_actor(const std::string& id);
  const Actor* find_actor(const std::string& id) const;
  void replace_party_character(const std::string& actor_id, const Character& character);
  void apply_leveled_character(const std::string& actor_id, const Character& character, int xp);
  std::vector<Actor> party_members() const;
  void install_carried_party(const std::vector<Actor>& party, GridPos anchor);
  void set_actor_hp(const std::string& actor_id, int hp);
  void filter_class_spells();
  bool encounter_cleared() const;

  std::vector<std::pair<GridPos, int>> reachable(const std::string& actor_id) const;
  void apply_condition_for_test(const std::string& actor_id, Condition condition,
                                const std::string& source_id = {});
  void set_hp_for_test(const std::string& actor_id, int hp);
  void break_concentration_for_test(const std::string& actor_id);
  void set_world_for_test(const std::string& actor_id, WorldPos world);
  void set_prompt_reactions(bool enabled) { prompt_reactions_ = enabled; }
  bool prompt_reactions() const { return prompt_reactions_; }
  const PendingReaction& pending_reaction() const { return pending_; }
  const RulesConfig& rules() const { return rules_; }
  const ItemCatalog& items() const { return items_; }
  const ShopView& shop() const { return shop_; }
  const std::unordered_map<std::string, ShopDef>& shops() const { return shops_; }
  const std::unordered_map<std::string, std::vector<ShopStockRuntime>>& shop_stock() const {
    return shop_stock_;
  }
  void restore_shop_stock(
      const std::unordered_map<std::string, std::vector<ShopStockRuntime>>& stock);
  const std::vector<ContainerState>& containers() const { return containers_; }
  const std::vector<WorldDrop>& drops() const { return drops_; }
  ContainerState* find_container(const std::string& id);
  const ContainerState* find_container(const std::string& id) const;
  void restore_containers(const std::vector<ContainerState>& containers);
  void restore_drops(const std::vector<WorldDrop>& drops);
  void apply_inventory(Actor& actor, const Inventory& inventory);
  Cover cover_against(const std::string& attacker_id, const std::string& target_id) const;
  int effective_armor_class(const Actor& attacker, const Actor& target,
                            bool ignore_cover) const;

  bool can_see(const Actor& viewer, const Actor& target) const;
  bool can_see_point(const Actor& viewer, WorldPos point) const;
  Obscurement obscurement_of(const Actor& viewer, const Actor& target) const;
  LightLevel light_at_actor(const Actor& actor) const;
  LightLevel perceived_light_of(const Actor& viewer, const Actor& target) const;
  bool party_can_see_actor(const Actor& target) const;
  FogState party_fog_at(GridPos cell) const;
  std::uint64_t fog_revision() const;
  bool shared_party_vision() const { return rules_.shared_party_vision; }
  void set_shared_party_vision(bool enabled) { rules_.shared_party_vision = enabled; }
  std::string vision_owner_of(const Actor& actor) const;
  bool actor_contributes_vision_to(const Actor& viewer, const std::string& player_id) const;
  bool player_can_see_actor(const std::string& player_id, const Actor& target) const;
  FogState player_fog_at(const std::string& player_id, GridPos cell) const;
  void assign_control_ai(const std::string& actor_id);
  void restore_player_control(const std::string& actor_id, const std::string& player_id);
  NoticeResult notice_check(const Actor& observer, Actor& subject);
  RollMode attack_mode_for_test(const std::string& attacker_id,
                                const std::string& target_id,
                                const std::string& attack_name) const;
  const NarrativeState& narrative() const { return narrative_; }
  NarrativeState& narrative() { return narrative_; }
  const DialogueView& dialogue() const { return narrative_.dialogue; }
  std::vector<std::string> take_pending_door_unlocks();
  void note_room_entered(const std::string& room_id);
  void refresh_npc_hostility();
  void restore_npc_runtime();
  void capture_npc_runtime();
  void apply_narrative_state(const NarrativeState& state);
  const std::unordered_map<std::string, QuestDef>& quests() const { return quest_defs_; }
  const std::vector<TrapRuntime>& traps() const { return traps_; }
  std::vector<TrapRuntime>& traps() { return traps_; }
  void restore_traps(const std::vector<TrapRuntime>& traps);
  const std::vector<AreaDoorRuntime>& area_doors() const { return area_doors_; }
  void restore_area_doors(const std::vector<AreaDoorSaveState>& doors);
  std::vector<AreaDoorSaveState> capture_area_doors() const;
  bool cell_hidden_by_closed_door(GridPos cell) const;
  bool actor_hidden_by_closed_door(const Actor& actor) const;
  const AreaDoorRuntime* area_door_at(GridPos cell) const;
  bool open_area_door(const std::string& door_id, Actor* opener);
  bool close_area_door(const std::string& door_id, Actor* closer);
  void detect_traps_passive();
  const EncounterLair& lair() const { return lair_; }
  int legendary_remaining_of(const std::string& actor_id) const;
  bool legendary_window_open() const { return legendary_window_open_; }
  const std::string& legendary_window_ended_id() const { return legendary_window_ended_id_; }
  int initiative_of(const std::string& actor_id) const;
  bool lair_used_this_round() const { return lair_used_this_round_; }
  void note(const std::string& text);
  IntentResult force_area_door(Actor& actor, const std::string& door_id, const std::string& method);

 private:
  void begin_turn();
  void end_turn();
  void check_finished();
  IntentResult reject(const std::string& error) const;
  IntentResult resolve_move(Actor& actor, const Intent& intent);
  IntentResult resolve_attack(Actor& actor, const Intent& intent, bool opportunity);
  IntentResult resolve_cast(Actor& actor, const Intent& intent);
  IntentResult resolve_dash(Actor& actor);
  IntentResult resolve_disengage(Actor& actor);
  IntentResult resolve_dodge(Actor& actor);
  IntentResult resolve_second_wind(Actor& actor);
  IntentResult resolve_stand(Actor& actor);
  IntentResult resolve_explore_move(Actor& actor, const Intent& intent);
  IntentResult resolve_select_leader(const Intent& intent);
  IntentResult resolve_claim_control(const Intent& intent);
  IntentResult resolve_set_follow(Actor& actor, const Intent& intent);
  IntentResult resolve_hide(Actor& actor, bool hide);
  IntentResult resolve_breath_weapon(Actor& actor, const Intent& intent);
  IntentResult resolve_feature(Actor& actor, const Intent& intent);
  int save_aura_bonus(const Actor& saver) const;
  bool aura_blocks_condition(const Actor& target, Condition condition) const;
  void apply_save_auras(const Actor& saver, CheckResult& save) const;
  IntentResult resolve_action_surge(Actor& actor);
  IntentResult resolve_channel_divinity(Actor& actor);
  IntentResult resolve_arcane_recovery(Actor& actor, const Intent& intent);
  IntentResult resolve_short_rest(Actor& actor, const Intent& intent);
  IntentResult resolve_long_rest(Actor& actor, const Intent& intent);
  IntentResult resolve_spend_hit_die(Actor& actor, const Intent& intent);
  IntentResult resolve_rest_ready(Actor& actor, const Intent& intent);
  IntentResult resolve_rest_decline(Actor& actor, const Intent& intent);
  IntentResult resolve_rest_cancel(Actor& actor, const Intent& intent);
  IntentResult resolve_rest_hit_dice(Actor& actor, const Intent& intent);
  IntentResult propose_rest(Actor& actor, const Intent& intent, const std::string& kind);
  IntentResult begin_rest();
  IntentResult finish_short_rest();
  IntentResult finish_long_rest();
  IntentResult cancel_rest(const std::string& reason);
  bool rest_ready_needed() const;
  bool all_rest_ready() const;
  bool all_hit_dice_submitted() const;
  void maybe_interrupt_rest();
  void spawn_interrupt_encounter(const std::string& encounter_ref);
  IntentResult resolve_reaction(const Intent& intent, bool accept);
  IntentResult resolve_open_container(Actor& actor, const Intent& intent);
  IntentResult resolve_take_item(Actor& actor, const Intent& intent);
  IntentResult resolve_equip(Actor& actor, const Intent& intent);
  IntentResult resolve_unequip(Actor& actor, const Intent& intent);
  IntentResult resolve_use_item(Actor& actor, const Intent& intent);
  IntentResult resolve_transfer_item(Actor& actor, const Intent& intent);
  IntentResult resolve_pickup_drop(Actor& actor, const Intent& intent);
  IntentResult resolve_start_dialogue(Actor& actor, const Intent& intent);
  IntentResult resolve_choose_dialogue(Actor& actor, const Intent& intent);
  IntentResult resolve_end_dialogue(Actor& actor, const Intent& intent);
  IntentResult resolve_shop_buy(Actor& actor, const Intent& intent);
  IntentResult resolve_shop_sell(Actor& actor, const Intent& intent);
  IntentResult resolve_give_gold(Actor& actor, const Intent& intent);
  IntentResult resolve_close_shop(Actor& actor, const Intent& intent);
  void open_shop(Actor& actor, const std::string& shop_id);
  void close_shop();
  void refresh_shop_view(const Actor& actor);
  void grant_gold(Actor& actor, int copper, const std::string& reason);
  bool spend_gold(Actor& actor, int copper, const std::string& reason);
  void apply_gold_effect(Actor& speaker, const DialogueEffect& effect, bool give);
  void split_gold_among_party(Actor& picker, int copper, const std::string& source);
  IntentResult resolve_open_door(Actor& actor, const Intent& intent);
  IntentResult resolve_close_door(Actor& actor, const Intent& intent);
  IntentResult resolve_search(Actor& actor, const Intent& intent);
  IntentResult resolve_disarm_trap(Actor& actor, const Intent& intent);
  IntentResult resolve_legendary_action(Actor& actor, const Intent& intent);
  void load_hazards(const EncounterDef& def);
  void load_area_doors(const EncounterDef& def);
  void apply_area_door_blocks();
  void fire_door_open_hooks(Actor& actor, const AreaDoorRuntime& door);
  void begin_dialogue_with(Actor& actor, const std::string& npc_id, bool ignore_range);
  void spawn_encounter_enemies(const std::string& encounter_ref);
  void trigger_traps_at(Actor& actor);
  void maybe_legendary_actions(const Actor* ended);
  void maybe_lair_action(const Actor* ended);
  void maybe_lair_at_round_start();
  void fire_lair_action();
  void close_legendary_window_and_advance();
  bool player_legendary_pending(const Actor* ended) const;
  bool take_legendary_option(Actor& actor, const LegendaryOption& option);
  void apply_save_effect(Actor& target, const std::string& save, int dc, const std::string& damage,
                         const std::string& damage_type, bool half_on_save,
                         const std::string& condition, const std::string& source);
  bool apply_legendary_resistance(Actor& actor, CheckResult& save);
  int skill_bonus(const Actor& actor, const std::string& skill) const;
  bool actor_proficient_in_skill(const Actor& actor, const std::string& skill) const;
  void load_narrative_content(const std::string& data_root, const std::string& schema_root);
  void apply_dialogue_effects(Actor& actor, const std::vector<DialogueEffect>& effects);
  void enter_dialogue_node(Actor& actor, const std::string& node_id);
  void refresh_dialogue_view(const Actor& actor);
  void refresh_collect_objectives();
  void refresh_flag_objectives();
  void maybe_advance_quests(Actor* actor);
  void start_quest(const std::string& quest_id);
  void advance_quest(const std::string& quest_id);
  void bump_objective(const std::string& kind, const std::string& target);
  void make_npc_hostile(Actor& npc, const std::string& reason);
  void close_dialogue();
  std::string item_display_name(const std::string& item_id) const;
  const DialogueDef* find_dialogue(const std::string& id) const;
  const QuestDef* find_quest(const std::string& id) const;
  const QuestStage* current_stage(const QuestDef& quest, const QuestProgress& progress) const;
  void seed_actor_inventory(Actor& actor, const Character& character);
  void maybe_drop_loot(Actor& target);
  bool inventory_intent_allowed(const Actor& actor, IntentType type) const;
  void determine_surprise();
  void emit_spell_event(SpellEvent event);
  void tick_linger_zones();
  void apply_spell_effects(Actor& actor, const Spell& spell, const Intent& intent, int slot_level);
  void apply_failed_save_effect(Actor& caster, Actor& target, const Spell& spell);
  void apply_srd_failed_save(Actor& caster, Actor& target, const Spell& spell);
  void apply_srd_buff(Actor& actor, Actor& target, const Spell& spell, int slot_level);
  void tick_spell_effects(Actor& actor);
  void apply_linger_effects();
  IntentResult resolve_help(Actor& actor, const Intent& intent);
  IntentResult resolve_ready(Actor& actor);
  IntentResult resolve_shove(Actor& actor, const Intent& intent);
  IntentResult resolve_throw(Actor& actor, const Intent& intent);
  IntentResult resolve_grapple(Actor& actor, const Intent& intent);
  IntentResult resolve_offhand(Actor& actor, const Intent& intent);
  IntentResult resolve_attune(Actor& actor, const Intent& intent);
  IntentResult resolve_inspiration(Actor& actor, bool grant);
  IntentResult resolve_travel(Actor& actor, const Intent& intent);
  int carried_weight(const Actor& actor) const;
  int carry_capacity(const Actor& actor) const;
  int encumbered_speed(const Actor& actor) const;
  void apply_lingering_injury(Actor& target);
  bool item_attuned_and_carried(const Actor& actor, const std::string& item_id) const;
  int magic_item_ac_bonus(const Actor& actor) const;
  void refresh_follow_lingers();
  void expire_lingers_for(const std::string& caster_id, const std::string& spell_id,
                          const std::string& reason);
  void maybe_create_linger(Actor& actor, const Spell& spell, GridPos origin, GridPos aim,
                           const std::vector<GridPos>& cells);
  void end_concentration(Actor& actor, const std::string& reason);
  void check_concentration_after_damage(Actor& target, int applied);
  void apply_on_hit_rider(Actor& attacker, Actor& target, const WeaponAttack& attack);
  bool offer_or_take_opportunity(Actor& reactor, Actor& mover, GridPos from, GridPos to);
  bool offer_or_take_shield(Actor& target, Actor& attacker, int attack_total, int natural,
                            bool opportunity, const WeaponAttack& attack);
  void finish_pending_hit(bool shielded);
  void continue_paused_move();
  bool should_prompt(const Actor& reactor) const;
  int choose_slot_level(const Actor& actor, const Spell& spell, int requested) const;
  bool knows_spell(const Actor& actor, const std::string& spell_id) const;
  void apply_class_resources(Actor& actor);
  void recharge_short_rest(Actor& actor);
  void recharge_long_rest(Actor& actor);
  bool flanking_advantage(const Actor& attacker, const Actor& target) const;
  std::string current_spell_damage(const Actor& caster, const Spell& spell, int slot_level) const;
  IntentResult authorize_intent(const Actor& actor, const Intent& intent) const;
  void resolve_opportunity_attacks(Actor& mover, GridPos from, GridPos to);
  void resolve_weapon_hit(Actor& attacker, Actor& target, const WeaponAttack& attack,
                          bool opportunity);
  void apply_damage(Actor& target, int amount, DamageType type, bool critical,
                    const std::string& source_id);
  void apply_healing(Actor& target, int amount, const std::string& source_id);
  void drop_to_zero(Actor& target, int leftover, bool critical);
  RollMode attack_roll_mode(const Actor& attacker, const Actor& target,
                            const WeaponAttack& attack, bool spell_attack) const;
  int roll_damage_notation(const std::string& notation, bool critical);
  int roll_weapon_damage(const Actor& attacker, const WeaponAttack& attack, bool critical);
  bool can_see_placeholder(const Actor& actor) const;
  PathQuery path_query_for(const Actor& actor, GridPos goal) const;
  const WeaponAttack* find_attack(const Actor& actor, const std::string& name) const;
  const Spell* find_spell(const std::string& id) const;
  bool hostile(const Actor& a, const Actor& b) const;
  void log_line(const std::string& text);
  void note_kill(const std::string& actor_id);
  bool adjacent_hostile(const Actor& actor) const;
  Actor* nearest_hostile(const Actor& actor);
  void refresh_death_state(Actor& actor);

  void sync_all_world_from_grid();
  void snap_all_to_grid();
  void enter_combat(const std::string& reason);
  void enter_exploration_after_combat();
  void refresh_follow_targets();
  void refresh_explore_paths();
  void update_party_fog();
  void join_combatant(Actor& actor, const std::string& reason);
  void try_join_from_roam();
  bool inside_join_radius(const Actor& actor) const;
  bool aware_of_combat(const Actor& actor) const;
  bool should_join_combat(const Actor& actor) const;
  void insert_initiative(Actor& actor);
  void refresh_zone_center();
  bool in_encounter_awareness(const Actor& actor) const;
  bool player_controls(const Actor& actor, const std::string& player_id) const;
  WorldPos follow_slot(const Actor& follower, const Actor& target) const;
  void move_along_path(Actor& actor, float feet);
  TrapRuntime* known_trap_at(const Actor& actor, GridPos cell);
  std::vector<Actor*> claimed_party_actors();

  DiceEngine& dice_;
  EventBus* bus_ = nullptr;
  GridMap map_;
  std::vector<Actor> actors_;
  std::unordered_map<std::string, Spell> spells_;
  std::unordered_map<std::string, ClassDef> classes_;
  std::unordered_map<std::string, RaceDef> races_;
  ModelCatalog models_;
  ItemCatalog items_;
  std::vector<ContainerState> containers_;
  std::vector<WorldDrop> drops_;
  std::unordered_map<std::string, std::string> creature_loot_;
  int next_drop_ = 1;
  void apply_visuals(Actor& actor);
  RulesConfig rules_;
  bool prompt_reactions_ = false;
  PendingReaction pending_;
  struct PausedMove {
    bool active = false;
    std::string mover_id;
    std::vector<GridPos> steps;
    std::size_t next_index = 0;
    int cost_feet = 0;
    GridPos destination;
    bool step_reactions_resolved = false;
  } paused_move_;
  struct PausedHit {
    bool active = false;
    std::string attacker_id;
    std::string target_id;
    WeaponAttack attack;
    bool opportunity = false;
    bool spell_attack = false;
    std::string spell_id;
    int attack_total = 0;
    int natural = 0;
    bool crit = false;
  } paused_hit_;
  bool protection_pending_accept_ = false;
  bool paused_cast_cancelled_ = false;
  bool paused_cast_resume_ = false;
  bool hellish_resolving_ = false;
  Intent paused_cast_{};
  void finish_paused_cast();
  void recover_ammunition();
  std::vector<std::string> turn_order_;
  std::vector<CombatLogLine> combat_log_;
  mutable std::vector<GameplayEvent> gameplay_events_;
  std::vector<SpellEvent> spell_events_;
  std::vector<LingerZone> linger_zones_;
  SurfaceLayer surfaces_;
  std::vector<char> base_difficult_;
  int next_linger_id_ = 1;
  SoundMap sound_map_;
  mutable std::size_t dice_sound_seen_ = 0;
  void sync_dice_sound_events() const;
  std::vector<LightSource> lights_;
  std::vector<char> party_explored_;
  mutable std::vector<FogState> party_fog_cache_;
  mutable std::uint64_t party_fog_key_ = 0;
  mutable bool party_fog_valid_ = false;
  std::uint64_t party_explored_key_ = 0;
  bool party_explored_valid_ = false;
  mutable std::uint64_t fog_revision_ = 0;
  std::uint64_t compute_fog_key() const;
  void ensure_party_fog_cache() const;
  std::unordered_map<std::string, std::vector<char>> player_explored_;
  std::vector<std::string> deferred_join_ids_;
  std::vector<std::string> pending_round_joins_;
  AmbientLight ambient_ = AmbientLight::Bright;
  PlayMode mode_ = PlayMode::Combat;
  std::string leader_id_;
  bool combat_from_exploration_ = false;
  int join_radius_feet_ = 30;
  int notice_radius_feet_ = 35;
  std::string encounter_id_;
  std::string encounter_name_;
  std::string region_name_;
  std::string current_sub_area_id_;
  std::string current_sub_area_name_;
  bool in_interior_ = false;
  std::vector<std::string> active_roof_groups_;
  std::vector<SubAreaDef> sub_areas_;
  std::string formation_ = "wedge";
  std::string map_scene_;
  std::optional<GeneratedDungeon> generated_dungeon_;
  ImmersionDef immersion_;
  std::string rest_permission_ = "short";
  RestInterrupt rest_interrupt_;
  RestState rest_;
  int hours_since_long_rest_ = 24;
  std::vector<std::string> connected_players_;
  std::string host_player_id_;
  std::string data_root_;
  NarrativeState narrative_;
  std::unordered_map<std::string, DialogueDef> dialogues_;
  std::unordered_map<std::string, QuestDef> quest_defs_;
  std::unordered_map<std::string, ShopDef> shops_;
  std::unordered_map<std::string, std::vector<ShopStockRuntime>> shop_stock_;
  ShopView shop_;
  std::unordered_map<std::string, NpcDef> npc_defs_;
  bool advancing_quests_ = false;
  std::vector<EncounterTrigger> triggers_;
  std::unordered_set<std::string> fired_region_triggers_;
  int pending_xp_share_ = 0;
  bool xp_ready_ = false;
  std::vector<TrapRuntime> traps_;
  std::vector<AreaDoorRuntime> area_doors_;
  EncounterLair lair_;
  std::string last_lair_action_;
  bool lair_used_this_round_ = false;
  bool legendary_window_open_ = false;
  std::string legendary_window_ended_id_;
  bool trigger_enabled(const std::string& kind) const;
  void evaluate_region_triggers();
  void award_pending_xp();
  WorldPos zone_center_{};
  std::unordered_map<std::string, int> initiative_totals_;
  std::unordered_map<std::string, int> initiative_dex_;
  int round_ = 0;
  int turn_index_ = 0;
  bool started_ = false;
  bool finished_ = false;
  std::string winner_;
};

IntentType parse_intent_type(std::string_view text);
const char* intent_type_name(IntentType type);
const char* play_mode_name(PlayMode mode);
const char* control_kind_name(ControlKind kind);

}  // namespace hexcore

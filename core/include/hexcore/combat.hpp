// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"
#include "hexcore/check.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/grid.hpp"
#include "hexcore/modifier.hpp"
#include "hexcore/vision.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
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
  Unhide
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
};

struct IntentResult {
  bool ok = false;
  std::string error;
};

struct CombatLogLine {
  std::uint64_t sequence = 0;
  std::string text;
};

enum class FogState { Unseen = 0, Explored = 1, Visible = 2 };

struct NoticeResult {
  bool noticed = false;
  bool rolled = false;
  int perception = 0;
  int stealth_total = 0;
  std::string observer_id;
  std::string subject_id;
};

// Host-authoritative encounter. Networking is not implemented; clients would
// submit Intent values and the host would resolve them.
class Encounter {
 public:
  Encounter(DiceEngine& dice, EventBus* bus = nullptr);

  void load_from_data_root(const std::string& data_root);
  void load_from_data_root(const std::string& data_root,
                           const std::string& encounter_relative);
  void start();
  void start_exploration();
  void setup_single_player(const std::string& player_id, const std::string& leader_id);

  IntentResult submit(const Intent& intent);
  bool run_ai_if_needed();
  void advance_exploration(float seconds);
  bool evaluate_notice();

  const GridMap& map() const { return map_; }
  const std::vector<Actor>& actors() const { return actors_; }
  const std::vector<std::string>& turn_order() const { return turn_order_; }
  const std::vector<CombatLogLine>& combat_log() const { return combat_log_; }
  const DiceEngine& dice() const { return dice_; }
  const std::vector<LightSource>& lights() const { return lights_; }
  AmbientLight ambient() const { return ambient_; }
  PlayMode mode() const { return mode_; }
  const std::string& leader_id() const { return leader_id_; }
  const std::vector<std::string>& deferred_join_ids() const { return deferred_join_ids_; }
  int join_radius_feet() const { return join_radius_feet_; }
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

  std::vector<std::pair<GridPos, int>> reachable(const std::string& actor_id) const;
  void apply_condition_for_test(const std::string& actor_id, Condition condition,
                                const std::string& source_id = {});
  void set_hp_for_test(const std::string& actor_id, int hp);
  void set_world_for_test(const std::string& actor_id, WorldPos world);

  bool can_see(const Actor& viewer, const Actor& target) const;
  bool can_see_point(const Actor& viewer, WorldPos point) const;
  Obscurement obscurement_of(const Actor& viewer, const Actor& target) const;
  LightLevel light_at_actor(const Actor& actor) const;
  LightLevel perceived_light_of(const Actor& viewer, const Actor& target) const;
  bool party_can_see_actor(const Actor& target) const;
  FogState party_fog_at(GridPos cell) const;
  NoticeResult notice_check(const Actor& observer, Actor& subject);
  RollMode attack_mode_for_test(const std::string& attacker_id,
                                const std::string& target_id,
                                const std::string& attack_name) const;

 private:
  void log_line(const std::string& text);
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
  bool can_see_placeholder(const Actor& actor) const;
  PathQuery path_query_for(const Actor& actor, GridPos goal) const;
  const WeaponAttack* find_attack(const Actor& actor, const std::string& name) const;
  const Spell* find_spell(const std::string& id) const;
  bool hostile(const Actor& a, const Actor& b) const;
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
  std::vector<Actor*> claimed_party_actors();

  DiceEngine& dice_;
  EventBus* bus_ = nullptr;
  GridMap map_;
  std::vector<Actor> actors_;
  std::unordered_map<std::string, Spell> spells_;
  std::vector<std::string> turn_order_;
  std::vector<CombatLogLine> combat_log_;
  std::vector<LightSource> lights_;
  std::vector<char> party_explored_;
  std::vector<std::string> deferred_join_ids_;
  AmbientLight ambient_ = AmbientLight::Bright;
  PlayMode mode_ = PlayMode::Combat;
  std::string leader_id_;
  bool combat_from_exploration_ = false;
  int join_radius_feet_ = 30;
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

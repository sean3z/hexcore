// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"
#include "hexcore/check.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/grid.hpp"
#include "hexcore/modifier.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace hexcore {

enum class IntentType {
  Move,
  Attack,
  CastSpell,
  Dash,
  Disengage,
  Dodge,
  SecondWind,
  Stand,
  EndTurn
};

// Client-submitted intent. The host validates and resolves it.
struct Intent {
  IntentType type = IntentType::EndTurn;
  std::string actor_id;
  std::string target_id;
  std::string action_id;
  GridPos destination;
  GridPos aim;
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

// Host-authoritative encounter. Networking is not implemented; clients would
// submit Intent values and the host would resolve them in turn order.
class Encounter {
 public:
  Encounter(DiceEngine& dice, EventBus* bus = nullptr);

  void load_from_data_root(const std::string& data_root);
  void start();

  IntentResult submit(const Intent& intent);
  bool run_ai_if_needed();

  const GridMap& map() const { return map_; }
  const std::vector<Actor>& actors() const { return actors_; }
  const std::vector<std::string>& turn_order() const { return turn_order_; }
  const std::vector<CombatLogLine>& combat_log() const { return combat_log_; }
  const DiceEngine& dice() const { return dice_; }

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

  DiceEngine& dice_;
  EventBus* bus_ = nullptr;
  GridMap map_;
  std::vector<Actor> actors_;
  std::unordered_map<std::string, Spell> spells_;
  std::vector<std::string> turn_order_;
  std::vector<CombatLogLine> combat_log_;
  int round_ = 0;
  int turn_index_ = 0;
  bool started_ = false;
  bool finished_ = false;
  std::string winner_;
};

IntentType parse_intent_type(std::string_view text);
const char* intent_type_name(IntentType type);

}  // namespace hexcore

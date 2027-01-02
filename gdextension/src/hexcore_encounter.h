// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"

#include <memory>

namespace godot {

class HexcoreEncounter : public RefCounted {
  GDCLASS(HexcoreEncounter, RefCounted)

 protected:
  static void _bind_methods();

 public:
  HexcoreEncounter();

  void bind_live();
  hexcore::DiceEngine* dice_engine();
  hexcore::Encounter* encounter_ptr();

  Dictionary start_sample(const String& data_root, int64_t seed);
  Dictionary start_encounter(const String& data_root, const String& encounter_path, int64_t seed);
  Dictionary start_campaign(const String& data_root, const String& campaign_path, int64_t seed);
  Dictionary continue_game(const String& data_root, const String& save_path, int64_t seed);
  Dictionary start_default_combat(const String& data_root, int64_t seed);
  Dictionary start_combat_sample(const String& data_root, int64_t seed);
  Dictionary save_game(const String& path);
  Dictionary load_game(const String& path);
  bool has_campaign() const;
  Dictionary claim_xp();
  Dictionary apply_party_sheets(const Array& paths);
  Dictionary apply_leveled_sheet(const String& actor_id, const String& sheet_json);
  Dictionary get_state() const;
  Array get_reachable(const String& actor_id) const;
  Dictionary submit_move(const String& actor_id, int x, int y);
  Dictionary submit_explore_move(const String& actor_id, const String& player_id,
                                 double x_feet, double y_feet);
  Dictionary submit_attack(const String& actor_id, const String& target_id,
                           const String& attack_name);
  Dictionary submit_cast(const String& actor_id, const String& spell_id,
                         const String& target_id, int aim_x, int aim_y);
  Dictionary submit_cast_slot(const String& actor_id, const String& spell_id,
                              const String& target_id, int aim_x, int aim_y, int slot_level);
  Dictionary submit_simple(const String& actor_id, const String& action);
  Dictionary submit_intent_dict(const Dictionary& intent);
  Dictionary force_door(const String& door_id, const String& method, const String& actor_id);
  void set_connected_players(const PackedStringArray& players, const String& host_player_id);
  Dictionary submit_reaction(const String& actor_id, bool accept);
  Dictionary get_cover(const String& attacker_id, const String& target_id) const;
  Dictionary spell_approach(const String& actor_id, const String& spell_id,
                            const String& target_id) const;
  bool has_line_of_sight(const String& attacker_id, const String& target_id) const;
  Dictionary preview_move(const String& actor_id, int x, int y) const;
  Dictionary preview_attack(const String& actor_id, const String& target_id,
                            const String& attack_name) const;
  Dictionary submit_shove(const String& actor_id, const String& target_id);
  Dictionary submit_throw(const String& actor_id, const String& target_id, const String& item_ref);
  Dictionary preview_throw(const String& actor_id, const String& target_id, const String& item_ref) const;
  Dictionary submit_jump(const String& actor_id, int x, int y);
  void add_elevation_cells(const Array& cells);
  void register_sub_area(const Dictionary& area);
  Dictionary get_location() const;
  Dictionary dev_enter_room(const String& room_id);
  Array get_active_chunks(double chunk_size_feet, int radius_chunks) const;
  void set_formation(const String& formation);
  Dictionary submit_select_leader(const String& actor_id, const String& player_id);
  Dictionary submit_claim(const String& actor_id, const String& player_id);
  Dictionary advance_time(int64_t hours);
  Dictionary advance_exploration(double seconds);
  Dictionary run_ai();
  Array get_combat_log() const;
  Array get_dice_log() const;
  Array get_gameplay_events() const;
  Array get_spell_events() const;
  Array get_linger_zones() const;
  Array get_surfaces() const;
  void create_surface(const String& surface_id, const Array& cells,
                      int duration_rounds, int save_dc);
  void clear_surface(const Array& cells);
  Dictionary resolve_spell_vfx(const String& spell_id) const;
  Array spell_area_cells(const String& spell_id, int origin_x, int origin_y, int aim_x, int aim_y) const;
  Dictionary resolve_sound(const Dictionary& event) const;
  Array registered_areas() const;
  void fire_trigger(const String& trigger_id, const String& detail);
  void open_door(const String& door_id);
  void close_door(const String& door_id);
  void request_transition(const String& link_id, const String& target_area);
  Dictionary start_in_place_combat(const String& reason, int radius_feet);
  Dictionary derive_grid(double min_x, double min_z, double max_x, double max_z);
  void add_blocked_cells(const Array& cells);

 private:
  Dictionary result_dict(const hexcore::IntentResult& result) const;
  Dictionary fail(const String& error) const;

  std::unique_ptr<hexcore::DiceEngine> dice_;
  std::unique_ptr<hexcore::Encounter> encounter_;
  std::unique_ptr<hexcore::CampaignSession> campaign_;
  hexcore::CreationCatalog catalog_;
  bool live_ = false;
  std::string data_root_;
  bool catalog_loaded_ = false;
  void emit_live_signals();
  std::string last_emitted_room_;
  std::string last_emitted_sub_area_;
  bool last_emitted_interior_ = false;
  std::string last_econ_actor_;
  bool last_econ_action_ = false;
  bool last_econ_bonus_ = false;
  bool last_econ_reaction_ = false;
  int last_econ_move_ = -1;
  int last_econ_speed_ = -1;
  mutable const hexcore::Encounter* cached_fog_encounter_ = nullptr;
  mutable std::uint64_t cached_fog_revision_ = 0;
  mutable std::string cached_fog_room_;
  mutable std::string cached_fog_encounter_id_;
  mutable Array cached_fog_;
};

}  // namespace godot

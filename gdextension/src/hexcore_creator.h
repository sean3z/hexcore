// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>

#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"

#include <memory>

namespace godot {

class HexcoreCreator : public RefCounted {
  GDCLASS(HexcoreCreator, RefCounted)

 protected:
  static void _bind_methods();

 public:
  HexcoreCreator();

  void bind_live();

  Dictionary load_catalog(const String& data_root, int64_t seed);
  Array list_races() const;
  Array list_classes() const;
  Array list_backgrounds() const;
  Dictionary get_race(const String& race_id) const;
  Dictionary get_class(const String& class_id) const;
  Dictionary get_background(const String& background_id) const;
  Array list_spells(const String& class_id, int spell_level) const;
  Dictionary get_spell(const String& spell_id) const;
  Dictionary roll_ability_scores();
  Dictionary validate_draft(const Dictionary& draft) const;
  Dictionary build_character(const Dictionary& draft);
  Dictionary award_xp(const Dictionary& sheet, int xp) const;
  Dictionary validate_level_up(const Dictionary& sheet, const Dictionary& choice) const;
  Dictionary apply_level_up(const Dictionary& sheet, const Dictionary& choice);
  String sheet_to_json(const Dictionary& sheet) const;
  Dictionary sheet_from_json(const String& json) const;
  Dictionary save_sheet(const Dictionary& sheet, const String& path) const;
  Dictionary load_sheet(const String& path) const;
  String draft_to_json(const Dictionary& draft) const;
  int xp_for_level(int level) const;
  bool feats_enabled() const;
  bool multiclassing_enabled() const;

 private:
  Dictionary fail(const String& error) const;
  hexcore::CreationDraft draft_from_dict(const Dictionary& draft) const;
  Dictionary draft_to_dict(const hexcore::CreationDraft& draft) const;
  hexcore::CharacterSheet sheet_from_dict(const Dictionary& sheet) const;
  Dictionary sheet_to_dict(const hexcore::CharacterSheet& sheet) const;
  hexcore::LevelUpChoice choice_from_dict(const Dictionary& choice) const;
  Dictionary result_dict(const hexcore::CreationResult& result) const;

  hexcore::CreationCatalog catalog_;
  std::unique_ptr<hexcore::DiceEngine> dice_;
  bool loaded_ = false;
  bool live_ = false;
};

}  // namespace godot

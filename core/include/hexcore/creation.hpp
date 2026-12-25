// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/rules.hpp"

#include <ryml.hpp>

#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

inline constexpr int kCreationMaxLevel = 20;
inline constexpr int kPointBuyBudget = 27;
inline constexpr int kStandardArray[6] = {15, 14, 13, 12, 10, 8};

enum class AbilityMethod { StandardArray, PointBuy, Rolled };

struct CreationCatalog {
  RulesConfig rules;
  std::unordered_map<std::string, RaceDef> races;
  std::unordered_map<std::string, BackgroundDef> backgrounds;
  std::unordered_map<std::string, ClassDef> classes;
  std::unordered_map<std::string, Spell> spells;
  ItemCatalog items;
};

struct CreationDraft {
  std::string name;
  std::string race;
  std::string subrace;
  std::string class_id;
  std::string background;
  AbilityMethod ability_method = AbilityMethod::StandardArray;
  AbilityScores abilities;  // assigned scores before racial bonuses
  std::vector<int> rolled_scores;
  std::vector<Ability> flexible_abilities;  // half-elf +1 picks
  std::vector<std::string> skills;
  std::vector<std::string> racial_skills;
  std::vector<std::string> expertise;
  std::vector<int> equipment_choices;  // option index per starting_equipment bundle
  std::vector<std::string> equipment_picks;  // resolved item ids, including martial_weapon picks
  std::string fighting_style;
  std::string subclass;
  std::vector<std::string> cantrips;
  std::vector<std::string> spells;  // spellbook (wizard) or prepared (cleric)
  std::string racial_cantrip;
  std::vector<std::string> languages;
  std::string tool_choice;
};

struct ClassLevel {
  std::string class_id;
  std::string subclass;
  int level = 1;
};

struct CharacterSheet {
  int schema_version = 1;
  std::string id;
  std::string name;
  std::string race;
  std::string subrace;
  std::string class_id;
  std::string subclass;
  std::vector<ClassLevel> classes;
  std::string background;
  int level = 1;
  int xp = 0;
  AbilityMethod ability_method = AbilityMethod::StandardArray;
  AbilityScores base_abilities;
  AbilityScores abilities;
  std::vector<std::string> skills;
  std::vector<std::string> expertise;
  std::vector<Ability> save_proficiencies;
  std::vector<std::string> armor_proficiencies;
  std::vector<std::string> weapon_proficiencies;
  std::vector<std::string> tool_proficiencies;
  std::vector<std::string> languages;
  std::vector<std::string> equipment;
  Inventory inventory;
  std::string fighting_style;
  std::vector<std::string> features;
  std::vector<std::string> traits;
  std::vector<std::string> cantrips;
  std::vector<std::string> spells;
  std::vector<std::string> spellbook;
  std::vector<std::string> domain_spells;
  int hit_die = 8;
  int max_hp = 1;
  int hp = 1;
  int armor_class = 10;
  std::string armor_note;
  int speed = 30;
  int darkvision_feet = 0;
  std::string size = "Medium";
  int proficiency_bonus = 2;
  std::vector<int> spell_slots;
  std::string spellcasting_ability;
  int spell_save_dc = 0;
  int spell_attack_bonus = 0;
  int sneak_attack_dice = 0;
  std::vector<int> hp_rolls;
  std::string feat;
};

struct CreationResult {
  bool ok = false;
  std::vector<std::string> errors;
  CharacterSheet sheet;
};

struct LevelUpChoice {
  bool roll_hp = false;
  std::string class_id;  // empty keeps the current class; a new id multiclasses
  std::string subclass;
  bool take_feat = false;
  std::string feat;
  Ability asi_one = Ability::Strength;
  int asi_one_amount = 0;  // 2 for +2, or 0 if using two +1s
  Ability asi_two = Ability::Dexterity;
  int asi_two_amount = 0;
  std::vector<std::string> new_cantrips;
  std::vector<std::string> new_spells;
  std::vector<std::string> prepared_spells;
};

CreationCatalog load_creation_catalog(const std::string& data_root,
                                      const std::string& schema_root,
                                      const std::string& rules_path);

std::vector<int> roll_ability_scores(DiceEngine& dice);
int point_buy_cost(int score);
int xp_for_level(int level);
int level_for_xp(int xp);
int average_hp_gain(int hit_die);
const char* skill_ability(const std::string& skill);

CreationResult validate_draft(const CreationDraft& draft, const CreationCatalog& catalog);
CreationResult build_character(const CreationDraft& draft, const CreationCatalog& catalog,
                               DiceEngine* dice = nullptr);
CreationResult validate_sheet(CharacterSheet sheet, const CreationCatalog& catalog);
bool json_looks_like_sheet(const std::string& json);

CreationResult validate_level_up(const CharacterSheet& sheet, const LevelUpChoice& choice,
                                 const CreationCatalog& catalog);
CreationResult apply_level_up(CharacterSheet sheet, const LevelUpChoice& choice,
                              const CreationCatalog& catalog, DiceEngine& dice);
CreationResult award_xp(CharacterSheet sheet, int xp);

std::string sheet_to_json(const CharacterSheet& sheet);
CharacterSheet sheet_from_tree(ryml::ConstNodeRef root);
CharacterSheet sheet_from_json(const std::string& json);
void save_sheet_file(const CharacterSheet& sheet, const std::string& path);
CharacterSheet load_sheet_file(const std::string& path);

std::string draft_to_json(const CreationDraft& draft);
CreationDraft draft_from_json(const std::string& json);

Character character_from_sheet(const CharacterSheet& sheet, const CreationCatalog& catalog);

}  // namespace hexcore

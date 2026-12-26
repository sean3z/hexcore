// SPDX-License-Identifier: Apache-2.0
#include "hexcore/creation.hpp"

#include "hexcore/actor.hpp"
#include "hexcore/class_features.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/error.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/models.hpp"
#include "hexcore/pack.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_set>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string race_key(const RaceDef& race) {
  const std::string id = lower_copy(race.id);
  const auto pos = id.rfind('.');
  return pos == std::string::npos ? id : id.substr(pos + 1);
}

std::string class_key(const ClassDef& class_def) {
  return lower_copy(class_def.name);
}

std::string background_key(const BackgroundDef& background) {
  const std::string id = lower_copy(background.id);
  const auto pos = id.rfind('.');
  return pos == std::string::npos ? id : id.substr(pos + 1);
}

bool contains(const std::vector<std::string>& values, const std::string& needle) {
  const std::string key = lower_copy(needle);
  for (const std::string& value : values) {
    if (lower_copy(value) == key) {
      return true;
    }
  }
  return false;
}

void add_unique(std::vector<std::string>& values, const std::string& item) {
  if (!item.empty() && !contains(values, item)) {
    values.push_back(item);
  }
}

const RaceDef* find_race(const CreationCatalog& catalog, const std::string& id) {
  const std::string key = lower_copy(id);
  auto it = catalog.races.find(key);
  if (it != catalog.races.end()) {
    return &it->second;
  }
  for (const auto& entry : catalog.races) {
    if (lower_copy(entry.second.name) == key || race_key(entry.second) == key) {
      return &entry.second;
    }
  }
  return nullptr;
}

const SubraceDef* find_subrace(const RaceDef& race, const std::string& id) {
  if (id.empty()) {
    return nullptr;
  }
  const std::string key = lower_copy(id);
  for (const SubraceDef& subrace : race.subraces) {
    if (lower_copy(subrace.id) == key || lower_copy(subrace.name) == key) {
      return &subrace;
    }
  }
  return nullptr;
}

const ClassDef* find_class(const CreationCatalog& catalog, const std::string& id) {
  const std::string key = lower_copy(id);
  auto it = catalog.classes.find(key);
  if (it != catalog.classes.end()) {
    return &it->second;
  }
  for (const auto& entry : catalog.classes) {
    if (class_key(entry.second) == key || lower_copy(entry.second.id) == key) {
      return &entry.second;
    }
  }
  return nullptr;
}

const BackgroundDef* find_background(const CreationCatalog& catalog, const std::string& id) {
  const std::string key = lower_copy(id);
  auto it = catalog.backgrounds.find(key);
  if (it != catalog.backgrounds.end()) {
    return &it->second;
  }
  for (const auto& entry : catalog.backgrounds) {
    if (background_key(entry.second) == key || lower_copy(entry.second.name) == key) {
      return &entry.second;
    }
  }
  return nullptr;
}

const Spell* find_spell(const CreationCatalog& catalog, const std::string& id) {
  auto it = catalog.spells.find(id);
  if (it != catalog.spells.end()) {
    return &it->second;
  }
  const std::string key = lower_copy(id);
  for (const auto& entry : catalog.spells) {
    if (lower_copy(entry.first) == key || lower_copy(entry.second.name) == key) {
      return &entry.second;
    }
  }
  return nullptr;
}

std::vector<std::string> spells_for_class(const ClassDef& class_def, int spell_level) {
  for (const auto& row : class_def.spell_list) {
    if (row.first == spell_level) {
      return row.second;
    }
  }
  return {};
}

int table_at(const std::vector<int>& table, int level, int fallback = 0) {
  if (level < 1 || table.empty()) {
    return fallback;
  }
  const int index = std::min(level, static_cast<int>(table.size())) - 1;
  return table[static_cast<std::size_t>(index)];
}

int max_spell_level_for(const ClassDef& class_def, int level) {
  const std::vector<int> slots = spell_slots_for_class(class_def, level);
  int max_level = 0;
  for (int i = 1; i < static_cast<int>(slots.size()); ++i) {
    if (slots[static_cast<std::size_t>(i)] > 0) {
      max_level = i;
    }
  }
  return max_level;
}

bool is_standard_array(const AbilityScores& scores) {
  std::vector<int> values = {scores.strength,     scores.dexterity, scores.constitution,
                             scores.intelligence, scores.wisdom,    scores.charisma};
  std::vector<int> expected(std::begin(kStandardArray), std::end(kStandardArray));
  std::sort(values.begin(), values.end());
  std::sort(expected.begin(), expected.end());
  return values == expected;
}

int ability_sum_cost(const AbilityScores& scores) {
  return point_buy_cost(scores.strength) + point_buy_cost(scores.dexterity) +
         point_buy_cost(scores.constitution) + point_buy_cost(scores.intelligence) +
         point_buy_cost(scores.wisdom) + point_buy_cost(scores.charisma);
}

bool scores_in_point_buy_range(const AbilityScores& scores) {
  const int values[6] = {scores.strength,     scores.dexterity, scores.constitution,
                         scores.intelligence, scores.wisdom,    scores.charisma};
  for (int value : values) {
    if (value < 8 || value > 15) {
      return false;
    }
  }
  return true;
}

void apply_bonus(AbilityScores& scores, const AbilityScores& bonus) {
  scores.strength += bonus.strength;
  scores.dexterity += bonus.dexterity;
  scores.constitution += bonus.constitution;
  scores.intelligence += bonus.intelligence;
  scores.wisdom += bonus.wisdom;
  scores.charisma += bonus.charisma;
}

std::string json_escape(const std::string& text) {
  std::string out;
  out.push_back('"');
  for (char ch : text) {
    switch (ch) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      default:
        out.push_back(ch);
        break;
    }
  }
  out.push_back('"');
  return out;
}

void write_string_array(std::string& out, const std::vector<std::string>& values) {
  out += "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    out += json_escape(values[i]);
  }
  out += "]";
}

void write_int_array(std::string& out, const std::vector<int>& values) {
  out += "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    out += std::to_string(values[i]);
  }
  out += "]";
}

void write_abilities(std::string& out, const AbilityScores& scores) {
  out += "{\"str\":" + std::to_string(scores.strength) + ",\"dex\":" +
         std::to_string(scores.dexterity) + ",\"con\":" + std::to_string(scores.constitution) +
         ",\"int\":" + std::to_string(scores.intelligence) + ",\"wis\":" +
         std::to_string(scores.wisdom) + ",\"cha\":" + std::to_string(scores.charisma) + "}";
}

AbilityScores read_json_abilities(ryml::ConstNodeRef node) {
  AbilityScores scores;
  scores.set(Ability::Strength, yaml_io::require_int(node, "str"));
  scores.set(Ability::Dexterity, yaml_io::require_int(node, "dex"));
  scores.set(Ability::Constitution, yaml_io::require_int(node, "con"));
  scores.set(Ability::Intelligence, yaml_io::require_int(node, "int"));
  scores.set(Ability::Wisdom, yaml_io::require_int(node, "wis"));
  scores.set(Ability::Charisma, yaml_io::require_int(node, "cha"));
  return scores;
}

std::vector<std::string> read_json_strings(ryml::ConstNodeRef node) {
  std::vector<std::string> values;
  if (!node.readable() || !node.is_seq()) {
    return values;
  }
  for (ryml::ConstNodeRef child : node.children()) {
    if (child.has_val()) {
      values.push_back(yaml_io::as_string(child.val()));
    }
  }
  return values;
}

std::vector<int> read_json_ints(ryml::ConstNodeRef node) {
  std::vector<int> values;
  if (!node.readable() || !node.is_seq()) {
    return values;
  }
  for (ryml::ConstNodeRef child : node.children()) {
    if (child.has_val()) {
      values.push_back(yaml_io::parse_int_text(yaml_io::as_string(child.val()), "json"));
    }
  }
  return values;
}

const char* method_name(AbilityMethod method) {
  switch (method) {
    case AbilityMethod::StandardArray:
      return "standard_array";
    case AbilityMethod::PointBuy:
      return "point_buy";
    case AbilityMethod::Rolled:
      return "rolled";
  }
  return "standard_array";
}

AbilityMethod parse_method(const std::string& text) {
  const std::string key = lower_copy(text);
  if (key == "point_buy") {
    return AbilityMethod::PointBuy;
  }
  if (key == "rolled") {
    return AbilityMethod::Rolled;
  }
  return AbilityMethod::StandardArray;
}

struct WeaponInfo {
  std::string name;
  std::string kind;
  std::string damage;
  DamageType damage_type;
  bool finesse = false;
  int range_normal = 0;
  int range_long = 0;
};

WeaponInfo weapon_info(const std::string& id) {
  const std::string key = lower_copy(id);
  if (key == "longsword" || key == "martial_weapon") {
    return {"Longsword", "melee", "1d8", DamageType::Slashing, false, 0, 0};
  }
  if (key == "rapier") {
    return {"Rapier", "melee", "1d8", DamageType::Piercing, true, 0, 0};
  }
  if (key == "shortsword") {
    return {"Shortsword", "melee", "1d6", DamageType::Piercing, true, 0, 0};
  }
  if (key == "dagger") {
    return {"Dagger", "melee_or_ranged", "1d4", DamageType::Piercing, true, 20, 60};
  }
  if (key == "mace" || key == "simple_weapon") {
    return {"Mace", "melee", "1d6", DamageType::Bludgeoning, false, 0, 0};
  }
  if (key == "warhammer") {
    return {"Warhammer", "melee", "1d8", DamageType::Bludgeoning, false, 0, 0};
  }
  if (key == "quarterstaff" || key == "staff") {
    return {"Quarterstaff", "melee", "1d6", DamageType::Bludgeoning, false, 0, 0};
  }
  if (key == "handaxe") {
    return {"Handaxe", "melee_or_ranged", "1d6", DamageType::Slashing, false, 20, 60};
  }
  if (key == "spear") {
    return {"Spear", "melee_or_ranged", "1d6", DamageType::Piercing, false, 20, 60};
  }
  if (key == "longbow") {
    return {"Longbow", "ranged", "1d8", DamageType::Piercing, false, 150, 600};
  }
  if (key == "shortbow") {
    return {"Shortbow", "ranged", "1d6", DamageType::Piercing, false, 80, 320};
  }
  if (key == "light_crossbow") {
    return {"Light Crossbow", "ranged", "1d8", DamageType::Piercing, false, 80, 320};
  }
  return {};
}

bool is_weapon(const std::string& id) { return !weapon_info(id).name.empty(); }

std::vector<std::string> resolve_equipment(const CreationDraft& draft, const ClassDef& class_def,
                                           const BackgroundDef& background,
                                           std::vector<std::string>& errors) {
  std::vector<std::string> items = draft.equipment_picks;
  if (items.empty()) {
    if (draft.equipment_choices.size() != class_def.starting_equipment.size()) {
      errors.push_back("choose one option from each starting equipment bundle");
    } else {
      for (std::size_t i = 0; i < class_def.starting_equipment.size(); ++i) {
        const EquipmentBundle& bundle = class_def.starting_equipment[i];
        const int choice = draft.equipment_choices[i];
        if (choice < 0 || choice >= static_cast<int>(bundle.options.size())) {
          errors.push_back("invalid starting equipment choice");
          continue;
        }
        for (const std::string& item : bundle.options[static_cast<std::size_t>(choice)]) {
          if (item == "martial_weapon") {
            items.push_back("longsword");
          } else if (item == "simple_weapon") {
            items.push_back("mace");
          } else {
            items.push_back(item);
          }
        }
      }
    }
  }
  for (const std::string& item : background.equipment) {
    items.push_back(item);
  }
  return items;
}

Actor sheet_as_actor(const CharacterSheet& sheet) {
  Actor actor;
  actor.id = sheet.id;
  actor.name = sheet.name;
  actor.is_pc = true;
  actor.level = sheet.level;
  actor.abilities = sheet.abilities;
  actor.race = sheet.race;
  actor.class_name = sheet.class_id;
  actor.armor_proficiencies = sheet.armor_proficiencies;
  actor.weapon_proficiencies = sheet.weapon_proficiencies;
  actor.fighting_style = sheet.fighting_style;
  actor.speed = sheet.speed;
  actor.base_speed = sheet.speed;
  actor.inventory = sheet.inventory;
  return actor;
}

void sync_sheet_loadout(CharacterSheet& sheet, const CreationCatalog& catalog) {
  if (sheet.inventory.items.empty() && !sheet.equipment.empty()) {
    sheet.inventory = inventory_from_item_ids(sheet.equipment, catalog.items);
    auto_equip(sheet.inventory, catalog.items);
  }
  Actor actor = sheet_as_actor(sheet);
  recompute_loadout(actor, catalog.items, nullptr);
  sheet.armor_class = actor.armor_class;
  sheet.armor_note = actor.armor_note;
  sheet.inventory = actor.inventory;
}

int hp_per_level_bonus(const RaceDef& race, const SubraceDef* subrace) {
  return race.hp_per_level + (subrace == nullptr ? 0 : subrace->hp_per_level);
}

void ensure_class_levels(CharacterSheet& sheet) {
  if (sheet.classes.empty() && !sheet.class_id.empty()) {
    sheet.classes.push_back(ClassLevel{sheet.class_id, sheet.subclass, std::max(1, sheet.level)});
  }
  if (sheet.classes.size() == 1) {
    sheet.classes[0].class_id = sheet.class_id.empty() ? sheet.classes[0].class_id : sheet.class_id;
    sheet.classes[0].level = std::max(1, sheet.level);
    if (!sheet.subclass.empty()) {
      sheet.classes[0].subclass = sheet.subclass;
    }
  }
  int total = 0;
  for (ClassLevel& row : sheet.classes) {
    if (row.level < 1) {
      row.level = 1;
    }
    total += row.level;
    if (row.class_id == sheet.class_id) {
      sheet.subclass = row.subclass.empty() ? sheet.subclass : row.subclass;
    }
  }
  if (total > 0) {
    sheet.level = total;
  }
}

int class_level_of(const CharacterSheet& sheet, const std::string& class_id) {
  for (const ClassLevel& row : sheet.classes) {
    if (row.class_id == class_id) {
      return row.level;
    }
  }
  return sheet.class_id == class_id ? sheet.level : 0;
}

bool meets_multiclass_prereq(const AbilityScores& scores, const std::string& class_id) {
  const std::string key = lower_copy(class_id);
  if (key == "barbarian") {
    return scores.strength >= 13;
  }
  if (key == "bard" || key == "sorcerer" || key == "warlock") {
    return scores.charisma >= 13;
  }
  if (key == "cleric" || key == "druid") {
    return scores.wisdom >= 13;
  }
  if (key == "fighter") {
    return scores.strength >= 13 || scores.dexterity >= 13;
  }
  if (key == "monk") {
    return scores.dexterity >= 13 && scores.wisdom >= 13;
  }
  if (key == "paladin") {
    return scores.strength >= 13 && scores.charisma >= 13;
  }
  if (key == "ranger") {
    return scores.dexterity >= 13 && scores.wisdom >= 13;
  }
  if (key == "rogue") {
    return scores.dexterity >= 13;
  }
  if (key == "wizard") {
    return scores.intelligence >= 13;
  }
  return false;
}

void grant_multiclass_proficiencies(CharacterSheet& sheet, const ClassDef& class_def) {
  const std::string key = lower_copy(class_def.name);
  auto add_armor = [&](const char* item) { add_unique(sheet.armor_proficiencies, item); };
  auto add_weapon = [&](const char* item) { add_unique(sheet.weapon_proficiencies, item); };
  if (key == "barbarian") {
    add_armor("shields");
    add_weapon("simple");
    add_weapon("martial");
  } else if (key == "bard") {
    add_armor("light");
  } else if (key == "cleric" || key == "druid") {
    add_armor("light");
    add_armor("medium");
    add_armor("shields");
  } else if (key == "fighter" || key == "paladin" || key == "ranger") {
    add_armor("light");
    add_armor("medium");
    add_armor("shields");
    add_weapon("simple");
    add_weapon("martial");
  } else if (key == "monk") {
    add_weapon("simple");
    add_weapon("shortsword");
  } else if (key == "rogue") {
    add_armor("light");
    add_unique(sheet.tool_proficiencies, "thieves_tools");
  } else if (key == "warlock") {
    add_armor("light");
    add_weapon("simple");
  }
}

std::vector<int> multiclass_spell_slots(int caster_level) {
  static constexpr int kTable[21][9] = {
      {0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 2, 0, 0, 0, 0, 0, 0, 0}, {0, 3, 0, 0, 0, 0, 0, 0, 0},
      {0, 4, 2, 0, 0, 0, 0, 0, 0}, {0, 4, 3, 0, 0, 0, 0, 0, 0}, {0, 4, 3, 2, 0, 0, 0, 0, 0},
      {0, 4, 3, 3, 0, 0, 0, 0, 0}, {0, 4, 3, 3, 1, 0, 0, 0, 0}, {0, 4, 3, 3, 2, 0, 0, 0, 0},
      {0, 4, 3, 3, 3, 1, 0, 0, 0}, {0, 4, 3, 3, 3, 2, 0, 0, 0}, {0, 4, 3, 3, 3, 2, 1, 0, 0},
      {0, 4, 3, 3, 3, 2, 1, 0, 0}, {0, 4, 3, 3, 3, 2, 1, 1, 0}, {0, 4, 3, 3, 3, 2, 1, 1, 0},
      {0, 4, 3, 3, 3, 2, 1, 1, 1}, {0, 4, 3, 3, 3, 2, 1, 1, 1}, {0, 4, 3, 3, 3, 2, 1, 1, 1},
      {0, 4, 3, 3, 3, 3, 1, 1, 1}, {0, 4, 3, 3, 3, 3, 2, 1, 1}, {0, 4, 3, 3, 3, 3, 2, 2, 1},
  };
  const int index = std::max(0, std::min(20, caster_level));
  return std::vector<int>(std::begin(kTable[index]), std::end(kTable[index]));
}

int multiclass_caster_level(const CharacterSheet& sheet, const CreationCatalog& catalog) {
  int total = 0;
  for (const ClassLevel& row : sheet.classes) {
    const ClassDef* class_def = find_class(catalog, row.class_id);
    if (class_def == nullptr) {
      continue;
    }
    if (class_def->spellcasting == "full") {
      total += row.level;
    } else if (class_def->spellcasting == "half") {
      total += row.level / 2;
    }
  }
  return total;
}

void refresh_derived(CharacterSheet& sheet, const CreationCatalog& catalog) {
  ensure_class_levels(sheet);
  const ClassDef* class_def = find_class(catalog, sheet.class_id);
  sheet.proficiency_bonus = proficiency_bonus(std::max(1, std::min(20, sheet.level)));
  sync_sheet_loadout(sheet, catalog);
  if (class_def != nullptr) {
    if (sheet.classes.size() > 1) {
      const int caster = multiclass_caster_level(sheet, catalog);
      sheet.spell_slots = caster > 0 ? multiclass_spell_slots(caster) : spell_slots_for_class(*class_def, class_level_of(sheet, sheet.class_id));
      if (class_def->spellcasting == "pact" && caster == 0) {
        sheet.spell_slots = spell_slots_for_class(*class_def, class_level_of(sheet, sheet.class_id));
      }
    } else {
      sheet.spell_slots = spell_slots_for_class(*class_def, sheet.level);
    }
    sheet.hit_die = class_def->hit_die;
    const ClassDef* rogue = find_class(catalog, "rogue");
    const int rogue_level = class_level_of(sheet, "rogue");
    if (rogue != nullptr && rogue_level > 0 && !rogue->sneak_attack.empty()) {
      sheet.sneak_attack_dice = table_at(rogue->sneak_attack, rogue_level);
    } else if (!class_def->sneak_attack.empty()) {
      sheet.sneak_attack_dice = table_at(class_def->sneak_attack, sheet.level);
    }
    const ClassDef* caster_def = class_def;
    if (!class_casts_spells(*caster_def) || caster_def->spellcasting_ability.empty()) {
      for (const ClassLevel& row : sheet.classes) {
        const ClassDef* other = find_class(catalog, row.class_id);
        if (other != nullptr && class_casts_spells(*other) && !other->spellcasting_ability.empty()) {
          caster_def = other;
          break;
        }
      }
    }
    if (class_casts_spells(*caster_def) && !caster_def->spellcasting_ability.empty()) {
      const Ability ability = parse_ability(caster_def->spellcasting_ability);
      sheet.spellcasting_ability = caster_def->spellcasting_ability;
      sheet.spell_save_dc = 8 + sheet.proficiency_bonus + sheet.abilities.modifier(ability);
      sheet.spell_attack_bonus = sheet.proficiency_bonus + sheet.abilities.modifier(ability);
    }
  }
  if (sheet.hp > sheet.max_hp) {
    sheet.hp = sheet.max_hp;
  }
}

void collect_features(CharacterSheet& sheet, const ClassDef& class_def,
                     const CreationCatalog* catalog = nullptr) {
  ensure_class_levels(sheet);
  sheet.features.clear();
  if (sheet.classes.empty() || catalog == nullptr) {
    for (const auto& row : class_def.features_by_level) {
      if (row.first <= sheet.level) {
        for (const std::string& feature : row.second) {
          add_unique(sheet.features, feature);
        }
      }
    }
    return;
  }
  for (const ClassLevel& owned : sheet.classes) {
    const ClassDef* owned_def = find_class(*catalog, owned.class_id);
    if (owned_def == nullptr) {
      continue;
    }
    for (const auto& row : owned_def->features_by_level) {
      if (row.first <= owned.level) {
        for (const std::string& feature : row.second) {
          add_unique(sheet.features, feature);
        }
      }
    }
  }
}

std::vector<std::string> domain_spells_for(const ClassDef& class_def, int level) {
  std::vector<std::string> spells;
  for (const auto& row : class_def.domain_spells) {
    if (row.first <= level) {
      for (const std::string& spell : row.second) {
        add_unique(spells, spell);
      }
    }
  }
  return spells;
}

int prepared_count(const ClassDef& class_def, const AbilityScores& scores, int level) {
  if (class_def.spells_prepared_formula == "int_plus_level") {
    return std::max(1, scores.modifier(Ability::Intelligence) + level);
  }
  if (class_def.spells_prepared_formula == "wis_plus_level") {
    return std::max(1, scores.modifier(Ability::Wisdom) + level);
  }
  if (class_def.spells_prepared_formula == "cha_plus_level") {
    return std::max(1, scores.modifier(Ability::Charisma) + level);
  }
  if (class_def.spells_prepared_formula == "cha_plus_half_level") {
    return std::max(1, scores.modifier(Ability::Charisma) + std::max(1, level / 2));
  }
  if (class_def.spells_prepared_formula == "wis_plus_half_level") {
    return std::max(1, scores.modifier(Ability::Wisdom) + std::max(1, level / 2));
  }
  return 0;
}

void load_yaml_dir_races(CreationCatalog& catalog, const std::filesystem::path& dir,
                         const std::string& schema) {
  if (!std::filesystem::exists(dir)) {
    return;
  }
  for (const auto& entry : std::filesystem::directory_iterator(dir)) {
    if (entry.path().extension() != ".yaml") {
      continue;
    }
    RaceDef race = load_race_file(entry.path().string(), schema);
    catalog.races[race_key(race)] = std::move(race);
  }
}

}  // namespace

const char* skill_ability(const std::string& skill) {
  const std::string key = lower_copy(skill);
  if (key == "athletics") {
    return "str";
  }
  if (key == "acrobatics" || key == "sleight_of_hand" || key == "stealth") {
    return "dex";
  }
  if (key == "arcana" || key == "history" || key == "investigation" || key == "nature" ||
      key == "religion") {
    return "int";
  }
  if (key == "animal_handling" || key == "insight" || key == "medicine" || key == "perception" ||
      key == "survival") {
    return "wis";
  }
  if (key == "deception" || key == "intimidation" || key == "performance" || key == "persuasion") {
    return "cha";
  }
  return "";
}

int point_buy_cost(int score) {
  switch (score) {
    case 8:
      return 0;
    case 9:
      return 1;
    case 10:
      return 2;
    case 11:
      return 3;
    case 12:
      return 4;
    case 13:
      return 5;
    case 14:
      return 7;
    case 15:
      return 9;
    default:
      return 99;
  }
}

int xp_for_level(int level) {
  static constexpr int kXp[] = {0,     0,      300,    900,    2700,   6500,   14000,
                                23000, 34000,  48000,  64000,  85000,  100000, 120000,
                                140000, 165000, 195000, 225000, 265000, 305000, 355000};
  if (level < 1) {
    return 0;
  }
  if (level > 20) {
    return kXp[20];
  }
  return kXp[level];
}

int level_for_xp(int xp) {
  int level = 1;
  for (int candidate = 2; candidate <= kCreationMaxLevel; ++candidate) {
    if (xp >= xp_for_level(candidate)) {
      level = candidate;
    }
  }
  return level;
}

int average_hp_gain(int hit_die) { return hit_die / 2 + 1; }

std::vector<int> roll_ability_scores(DiceEngine& dice) {
  std::vector<int> scores;
  for (int i = 0; i < 6; ++i) {
    RollResult rolled = dice.roll("4d6");
    std::vector<int> faces = rolled.dice;
    std::sort(faces.begin(), faces.end());
    scores.push_back(faces[1] + faces[2] + faces[3]);
  }
  return scores;
}

CreationCatalog load_creation_catalog(const std::string& data_root, const std::string& schema_root,
                                      const std::string& rules_path) {
  const std::string play_root = play_data_root(data_root);
  const std::string play_schema =
      schema_root.empty()
          ? (std::filesystem::path(play_root).parent_path() / "schemas" / "v1").string()
          : schema_root;
  const std::string play_rules =
      rules_path.empty()
          ? (std::filesystem::path(play_root).parent_path() / "examples" / "rules.yaml").string()
          : rules_path;
  CreationCatalog catalog;
  const std::string rules_schema = play_schema + "/rules.schema.yaml";
  if (std::filesystem::exists(play_rules)) {
    catalog.rules = load_rules_file(play_rules, rules_schema);
  }
  const ModelCatalog models =
      load_model_catalog((std::filesystem::path(play_root) / "srd51").string(), play_schema);
  load_yaml_dir_races(catalog, std::filesystem::path(play_root) / "srd51" / "races",
                      play_schema + "/race.schema.yaml");
  for (auto& entry : catalog.races) {
    resolve_race_model(entry.second, models);
  }
  const auto backgrounds = std::filesystem::path(play_root) / "srd51" / "backgrounds";
  if (std::filesystem::exists(backgrounds)) {
    for (const auto& entry : std::filesystem::directory_iterator(backgrounds)) {
      if (entry.path().extension() != ".yaml") {
        continue;
      }
      BackgroundDef background =
          load_background_file(entry.path().string(), play_schema + "/background.schema.yaml");
      catalog.backgrounds[background_key(background)] = std::move(background);
    }
  }
  const auto classes = std::filesystem::path(play_root) / "srd51" / "classes";
  if (std::filesystem::exists(classes)) {
    for (const auto& entry : std::filesystem::directory_iterator(classes)) {
      if (entry.path().extension() != ".yaml") {
        continue;
      }
      ClassDef class_def = load_class_file(entry.path().string(), play_schema + "/class.schema.yaml");
      resolve_class_model(class_def, models);
      catalog.classes[class_key(class_def)] = std::move(class_def);
    }
  }
  const auto spells = std::filesystem::path(play_root) / "srd51" / "spells";
  if (std::filesystem::exists(spells)) {
    for (const auto& entry : std::filesystem::directory_iterator(spells)) {
      if (entry.path().extension() != ".yaml") {
        continue;
      }
      Spell spell = load_spell_file(entry.path().string(), play_schema + "/spell.schema.yaml");
      catalog.spells[spell.id] = std::move(spell);
    }
  }
  catalog.items = load_item_catalog(play_root, play_schema);
  return catalog;
}

CreationResult validate_draft(const CreationDraft& draft, const CreationCatalog& catalog) {
  CreationResult result;
  if (draft.name.empty()) {
    result.errors.push_back("name is required");
  }
  const RaceDef* race = find_race(catalog, draft.race);
  if (race == nullptr) {
    result.errors.push_back("unknown race");
  } else if (!race->subraces.empty() && find_subrace(*race, draft.subrace) == nullptr) {
    result.errors.push_back("subrace is required");
  } else if (race->subraces.empty() && !draft.subrace.empty()) {
    result.errors.push_back("this race has no subrace");
  }
  const ClassDef* class_def = find_class(catalog, draft.class_id);
  if (class_def == nullptr) {
    result.errors.push_back("unknown class");
  }
  const BackgroundDef* background = find_background(catalog, draft.background);
  if (background == nullptr) {
    result.errors.push_back("unknown background");
  }

  if (draft.ability_method == AbilityMethod::StandardArray) {
    if (!is_standard_array(draft.abilities)) {
      result.errors.push_back("standard array must assign 15, 14, 13, 12, 10, 8");
    }
  } else if (draft.ability_method == AbilityMethod::PointBuy) {
    if (!scores_in_point_buy_range(draft.abilities)) {
      result.errors.push_back("point buy scores must be between 8 and 15");
    } else if (ability_sum_cost(draft.abilities) != kPointBuyBudget) {
      result.errors.push_back("point buy must spend exactly 27 points");
    }
  } else {
    if (draft.rolled_scores.size() != 6) {
      result.errors.push_back("rolled scores must contain six values");
    } else {
      std::vector<int> assigned = {draft.abilities.strength,     draft.abilities.dexterity,
                                   draft.abilities.constitution, draft.abilities.intelligence,
                                   draft.abilities.wisdom,       draft.abilities.charisma};
      std::vector<int> rolled = draft.rolled_scores;
      std::sort(assigned.begin(), assigned.end());
      std::sort(rolled.begin(), rolled.end());
      if (assigned != rolled) {
        result.errors.push_back("assigned scores must match the rolled values");
      }
    }
  }

  if (race != nullptr && race->flexible_ability_count > 0) {
    if (static_cast<int>(draft.flexible_abilities.size()) != race->flexible_ability_count) {
      result.errors.push_back("choose two different ability scores for the racial bonus");
    } else {
      std::unordered_set<int> seen;
      for (Ability ability : draft.flexible_abilities) {
        if (ability == Ability::Charisma) {
          result.errors.push_back("half-elf +1 cannot be Charisma");
        }
        seen.insert(static_cast<int>(ability));
      }
      if (seen.size() != draft.flexible_abilities.size()) {
        result.errors.push_back("racial ability picks must be different");
      }
    }
  }

  if (class_def != nullptr && background != nullptr && race != nullptr) {
    std::vector<std::string> granted = race->skill_proficiencies;
    const SubraceDef* subrace = find_subrace(*race, draft.subrace);
    (void)subrace;
    for (const std::string& skill : background->skills) {
      add_unique(granted, skill);
    }
    if (static_cast<int>(draft.skills.size()) != class_def->skill_choice_count) {
      result.errors.push_back("wrong number of class skill picks");
    }
    std::unordered_set<std::string> skill_seen;
    for (const std::string& skill : draft.skills) {
      if (!contains(class_def->skill_choices, skill)) {
        result.errors.push_back("skill is not on the class list: " + skill);
      }
      if (contains(granted, skill)) {
        result.errors.push_back("skill already granted: " + skill);
      }
      if (!skill_seen.insert(lower_copy(skill)).second) {
        result.errors.push_back("duplicate skill pick");
      }
      if (skill_ability(skill)[0] == '\0') {
        result.errors.push_back("unknown skill: " + skill);
      }
    }
    const int racial_skill_need = race->skill_choice_count;
    if (static_cast<int>(draft.racial_skills.size()) != racial_skill_need) {
      result.errors.push_back("wrong number of racial skill picks");
    }
    for (const std::string& skill : draft.racial_skills) {
      if (skill_ability(skill)[0] == '\0') {
        result.errors.push_back("unknown racial skill: " + skill);
      }
      if (contains(granted, skill) || contains(draft.skills, skill)) {
        result.errors.push_back("racial skill already granted: " + skill);
      }
    }

    std::vector<std::string> proficient_skills = granted;
    for (const std::string& skill : draft.skills) {
      add_unique(proficient_skills, skill);
    }
    for (const std::string& skill : draft.racial_skills) {
      add_unique(proficient_skills, skill);
    }
    if (class_def->expertise_count > 0) {
      if (static_cast<int>(draft.expertise.size()) != class_def->expertise_count) {
        result.errors.push_back("rogue expertise requires two proficient skills");
      }
      for (const std::string& skill : draft.expertise) {
        if (!contains(proficient_skills, skill)) {
          result.errors.push_back("expertise requires proficiency: " + skill);
        }
      }
    } else if (!draft.expertise.empty()) {
      result.errors.push_back("this class does not grant expertise at level 1");
    }

    if (!class_def->fighting_styles.empty()) {
      if (!contains(class_def->fighting_styles, draft.fighting_style)) {
        result.errors.push_back("choose a fighting style");
      }
    } else if (!draft.fighting_style.empty()) {
      result.errors.push_back("this class has no fighting style");
    }

    if (class_def->subclass_level == 1) {
      if (!contains(class_def->subclasses, draft.subclass)) {
        result.errors.push_back("choose a subclass");
      }
    } else if (!draft.subclass.empty()) {
      result.errors.push_back("subclass is chosen at a later level");
    }

    std::vector<std::string> equipment_errors;
    resolve_equipment(draft, *class_def, *background, equipment_errors);
    result.errors.insert(result.errors.end(), equipment_errors.begin(), equipment_errors.end());

    if (class_casts_spells(*class_def) &&
        (table_at(class_def->cantrips_known, 1) > 0 || max_spell_level_for(*class_def, 1) > 0)) {
      const int cantrips_needed = table_at(class_def->cantrips_known, 1);
      if (static_cast<int>(draft.cantrips.size()) != cantrips_needed) {
        result.errors.push_back("wrong number of cantrips");
      }
      const auto cantrip_list = spells_for_class(*class_def, 0);
      std::unordered_set<std::string> cantrip_seen;
      for (const std::string& id : draft.cantrips) {
        const Spell* spell = find_spell(catalog, id);
        if (spell == nullptr || spell->level != 0 || !contains(cantrip_list, spell->id)) {
          result.errors.push_back("invalid cantrip: " + id);
        }
        if (spell != nullptr && !cantrip_seen.insert(spell->id).second) {
          result.errors.push_back("duplicate cantrip");
        }
      }
      AbilityScores preview = draft.abilities;
      apply_bonus(preview, race->ability_bonuses);
      if (find_subrace(*race, draft.subrace) != nullptr) {
        apply_bonus(preview, find_subrace(*race, draft.subrace)->ability_bonuses);
      }
      if (class_def->name == "Wizard") {
        const int book = table_at(class_def->spellbook_spells, 1, 6);
        if (static_cast<int>(draft.spells.size()) != book) {
          result.errors.push_back("wizard spellbook must contain 6 first-level spells");
        }
        const auto list = spells_for_class(*class_def, 1);
        for (const std::string& id : draft.spells) {
          const Spell* spell = find_spell(catalog, id);
          if (spell == nullptr || spell->level != 1 || !contains(list, spell->id)) {
            result.errors.push_back("invalid wizard spell: " + id);
          }
        }
      } else {
        const int prepared = prepared_count(*class_def, preview, 1);
        if (static_cast<int>(draft.spells.size()) != prepared) {
          result.errors.push_back("wrong number of prepared spells");
        }
        const int max_level = max_spell_level_for(*class_def, 1);
        for (const std::string& id : draft.spells) {
          const Spell* spell = find_spell(catalog, id);
          bool on_list = false;
          if (spell != nullptr) {
            for (int lvl = 1; lvl <= max_level; ++lvl) {
              if (contains(spells_for_class(*class_def, lvl), spell->id)) {
                on_list = true;
              }
            }
          }
          if (spell == nullptr || spell->level < 1 || !on_list) {
            result.errors.push_back("invalid prepared spell: " + id);
          }
        }
      }
    } else if (!draft.cantrips.empty() || !draft.spells.empty()) {
      result.errors.push_back("this class does not cast spells at level 1");
    }

    const SubraceDef* chosen = find_subrace(*race, draft.subrace);
    if (chosen != nullptr && !chosen->cantrip_ability.empty()) {
      const Spell* spell = find_spell(catalog, draft.racial_cantrip);
      if (spell == nullptr || spell->level != 0) {
        result.errors.push_back("high elf requires a wizard cantrip");
      }
    } else if (!draft.racial_cantrip.empty()) {
      result.errors.push_back("this race does not grant a cantrip");
    }
  }

  result.ok = result.errors.empty();
  return result;
}

CreationResult build_character(const CreationDraft& draft, const CreationCatalog& catalog,
                               DiceEngine* dice) {
  CreationDraft resolved = draft;
  if (resolved.ability_method == AbilityMethod::Rolled && resolved.rolled_scores.empty()) {
    if (dice == nullptr) {
      CreationResult failed;
      failed.errors.push_back("rolled scores require the host dice");
      return failed;
    }
    resolved.rolled_scores = roll_ability_scores(*dice);
  }
  CreationResult result = validate_draft(resolved, catalog);
  if (!result.ok) {
    return result;
  }

  const RaceDef& race = *find_race(catalog, resolved.race);
  const SubraceDef* subrace = find_subrace(race, resolved.subrace);
  const ClassDef& class_def = *find_class(catalog, resolved.class_id);
  const BackgroundDef& background = *find_background(catalog, resolved.background);

  CharacterSheet sheet;
  sheet.id = "pc." + lower_copy(resolved.name);
  sheet.name = resolved.name;
  sheet.race = race_key(race);
  sheet.subrace = subrace == nullptr ? "" : subrace->id;
  sheet.class_id = class_key(class_def);
  sheet.subclass = resolved.subclass;
  sheet.background = background_key(background);
  sheet.level = 1;
  sheet.xp = 0;
  sheet.ability_method = resolved.ability_method;
  sheet.base_abilities = resolved.abilities;
  sheet.abilities = resolved.abilities;
  apply_bonus(sheet.abilities, race.ability_bonuses);
  if (subrace != nullptr) {
    apply_bonus(sheet.abilities, subrace->ability_bonuses);
  }
  for (Ability ability : resolved.flexible_abilities) {
    sheet.abilities.set(ability, sheet.abilities.score(ability) + race.flexible_ability_bonus);
  }

  sheet.skills = race.skill_proficiencies;
  for (const std::string& skill : background.skills) {
    add_unique(sheet.skills, skill);
  }
  for (const std::string& skill : resolved.skills) {
    add_unique(sheet.skills, skill);
  }
  for (const std::string& skill : resolved.racial_skills) {
    add_unique(sheet.skills, skill);
  }
  sheet.expertise = resolved.expertise;
  sheet.save_proficiencies = class_def.saving_throws;
  sheet.armor_proficiencies = class_def.armor_proficiencies;
  sheet.weapon_proficiencies = class_def.weapon_proficiencies;
  for (const std::string& item : race.weapon_proficiencies) {
    add_unique(sheet.weapon_proficiencies, item);
  }
  if (subrace != nullptr) {
    for (const std::string& item : subrace->weapon_proficiencies) {
      add_unique(sheet.weapon_proficiencies, item);
    }
    for (const std::string& item : subrace->armor_proficiencies) {
      add_unique(sheet.armor_proficiencies, item);
    }
  }
  sheet.tool_proficiencies = class_def.tool_proficiencies;
  if (!resolved.tool_choice.empty()) {
    add_unique(sheet.tool_proficiencies, resolved.tool_choice);
  }
  sheet.languages = race.languages;
  for (const std::string& language : resolved.languages) {
    add_unique(sheet.languages, language);
  }
  std::vector<std::string> equipment_errors;
  sheet.equipment = resolve_equipment(resolved, class_def, background, equipment_errors);
  sheet.fighting_style = resolved.fighting_style;
  sheet.traits = race.traits;
  if (subrace != nullptr) {
    for (const std::string& trait : subrace->traits) {
      add_unique(sheet.traits, trait);
    }
  }
  add_unique(sheet.features, background.feature);
  sheet.classes = {ClassLevel{sheet.class_id, sheet.subclass, 1}};
  collect_features(sheet, class_def, &catalog);
  sheet.cantrips = resolved.cantrips;
  if (!resolved.racial_cantrip.empty()) {
    add_unique(sheet.cantrips, resolved.racial_cantrip);
  }
  if (class_def.name == "Wizard") {
    sheet.spellbook = resolved.spells;
    const int prepared = prepared_count(class_def, sheet.abilities, 1);
    sheet.spells = resolved.spells;
    if (static_cast<int>(sheet.spells.size()) > prepared) {
      sheet.spells.resize(static_cast<std::size_t>(prepared));
    }
  } else {
    sheet.spells = resolved.spells;
  }
  sheet.domain_spells = domain_spells_for(class_def, 1);
  for (const std::string& spell : sheet.domain_spells) {
    add_unique(sheet.spells, spell);
  }
  sheet.hit_die = class_def.hit_die;
  const int con = sheet.abilities.modifier(Ability::Constitution);
  const int racial_hp = hp_per_level_bonus(race, subrace);
  sheet.max_hp = std::max(1, class_def.hit_die + con + racial_hp);
  sheet.hp = sheet.max_hp;
  sheet.hp_rolls.push_back(class_def.hit_die);
  sheet.speed = race.speed;
  {
    const ItemDef* mail = find_item(catalog.items, "chain_mail");
    if (contains(sheet.equipment, "chain_mail") && mail != nullptr &&
        sheet.abilities.strength < mail->strength_requirement &&
        lower_copy(sheet.race).find("dwarf") == std::string::npos) {
      sheet.speed = std::max(0, sheet.speed - 10);
    }
  }
  sheet.darkvision_feet = race.darkvision_feet;
  sheet.size = race.size;
  refresh_derived(sheet, catalog);
  result.sheet = sheet;
  result.ok = true;
  return result;
}

CreationResult validate_level_up(const CharacterSheet& sheet, const LevelUpChoice& choice,
                                 const CreationCatalog& catalog) {
  CreationResult result;
  CharacterSheet probe = sheet;
  ensure_class_levels(probe);
  if (probe.level >= kCreationMaxLevel) {
    result.errors.push_back("characters cannot level past 20");
  }
  if (probe.xp < xp_for_level(probe.level + 1) && probe.level + 1 <= kCreationMaxLevel) {
    result.errors.push_back("not enough experience to level up");
  }
  const std::string advancing =
      choice.class_id.empty() ? probe.class_id : lower_copy(choice.class_id);
  const ClassDef* class_def = find_class(catalog, advancing);
  if (class_def == nullptr) {
    result.errors.push_back("unknown class");
    return result;
  }
  const int current_class_level = class_level_of(probe, advancing);
  const bool new_class = current_class_level == 0;
  if (new_class) {
    if (!catalog.rules.multiclassing) {
      result.errors.push_back("multiclassing is disabled in rules.yaml");
      return result;
    }
    if (!meets_multiclass_prereq(probe.abilities, probe.class_id) ||
        !meets_multiclass_prereq(probe.abilities, advancing)) {
      result.errors.push_back("multiclass ability prerequisites are not met");
    }
  }
  const int next = current_class_level + 1;
  if (class_def->subclass_level == next) {
    if (!contains(class_def->subclasses, choice.subclass)) {
      result.errors.push_back("choose a subclass");
    }
  } else if (!choice.subclass.empty() && choice.subclass != probe.subclass &&
             choice.subclass != [&] {
               for (const ClassLevel& row : probe.classes) {
                 if (row.class_id == advancing) {
                   return row.subclass;
                 }
               }
               return std::string();
             }()) {
    result.errors.push_back("subclass is not chosen at this level");
  }
  const bool asi = std::find(class_def->asi_levels.begin(), class_def->asi_levels.end(), next) !=
                   class_def->asi_levels.end();
  if (asi) {
    if (choice.take_feat) {
      if (!catalog.rules.feats) {
        result.errors.push_back("feats are disabled in rules.yaml");
      } else if (choice.feat != "grappler") {
        result.errors.push_back("unknown feat");
      }
    } else {
      const bool two = choice.asi_one_amount == 1 && choice.asi_two_amount == 1 &&
                       choice.asi_one != choice.asi_two;
      const bool one = choice.asi_one_amount == 2 && choice.asi_two_amount == 0;
      if (!two && !one) {
        result.errors.push_back("ASI must be +2 to one score or +1 to two scores");
      }
    }
  } else if (choice.take_feat || choice.asi_one_amount != 0 || choice.asi_two_amount != 0) {
    result.errors.push_back("no ability score improvement at this level");
  }

  if (class_casts_spells(*class_def)) {
    const int cantrips_now = new_class ? 0 : table_at(class_def->cantrips_known, current_class_level);
    const int cantrips_next = table_at(class_def->cantrips_known, next);
    const int gained = std::max(0, cantrips_next - cantrips_now);
    int racial_cantrips = 0;
    const RaceDef* race = find_race(catalog, sheet.race);
    if (race != nullptr) {
      const SubraceDef* subrace = find_subrace(*race, sheet.subrace);
      if (subrace != nullptr && !subrace->cantrip_ability.empty()) {
        racial_cantrips = 1;
      }
    }
    if (static_cast<int>(choice.new_cantrips.size()) != gained) {
      result.errors.push_back("wrong number of new cantrips");
    }
    for (const std::string& id : choice.new_cantrips) {
      const Spell* spell = find_spell(catalog, id);
      if (spell == nullptr || spell->level != 0 || contains(sheet.cantrips, id)) {
        result.errors.push_back("invalid new cantrip");
      }
    }
    (void)racial_cantrips;
    if (class_def->name == "Wizard") {
      const int book_now = new_class ? 0 : table_at(class_def->spellbook_spells, current_class_level);
      const int book_next = table_at(class_def->spellbook_spells, next);
      if (static_cast<int>(choice.new_spells.size()) != book_next - book_now) {
        result.errors.push_back("wizard adds two spells to the spellbook");
      }
      const int max_level = max_spell_level_for(*class_def, next);
      for (const std::string& id : choice.new_spells) {
        const Spell* spell = find_spell(catalog, id);
        if (spell == nullptr || spell->level < 1 || spell->level > max_level ||
            contains(sheet.spellbook, id)) {
          result.errors.push_back("invalid spellbook addition");
        }
      }
    }
  } else if (!choice.new_cantrips.empty() || !choice.new_spells.empty()) {
    result.errors.push_back("this class does not learn spells on level up");
  }

  result.ok = result.errors.empty();
  return result;
}

CreationResult apply_level_up(CharacterSheet sheet, const LevelUpChoice& choice,
                              const CreationCatalog& catalog, DiceEngine& dice) {
  CreationResult checked = validate_level_up(sheet, choice, catalog);
  if (!checked.ok) {
    return checked;
  }
  ensure_class_levels(sheet);
  const std::string advancing =
      choice.class_id.empty() ? sheet.class_id : lower_copy(choice.class_id);
  const ClassDef& class_def = *find_class(catalog, advancing);
  const RaceDef* race = find_race(catalog, sheet.race);
  const SubraceDef* subrace = race == nullptr ? nullptr : find_subrace(*race, sheet.subrace);
  const int next = sheet.level + 1;
  int gain = 0;
  if (choice.roll_hp) {
    const int rolled = dice.roll_die(class_def.hit_die);
    sheet.hp_rolls.push_back(rolled);
    gain = rolled;
  } else {
    gain = average_hp_gain(class_def.hit_die);
    sheet.hp_rolls.push_back(gain);
  }
  gain += sheet.abilities.modifier(Ability::Constitution);
  if (race != nullptr) {
    gain += hp_per_level_bonus(*race, subrace);
  }
  gain = std::max(1, gain);
  bool found_class = false;
  for (ClassLevel& row : sheet.classes) {
    if (row.class_id == advancing) {
      row.level += 1;
      if (!choice.subclass.empty()) {
        row.subclass = choice.subclass;
      }
      found_class = true;
      break;
    }
  }
  if (!found_class) {
    sheet.classes.push_back(ClassLevel{advancing, choice.subclass, 1});
    grant_multiclass_proficiencies(sheet, class_def);
  }
  sheet.level = next;
  sheet.max_hp += gain;
  sheet.hp = sheet.max_hp;
  if (!choice.subclass.empty() && advancing == sheet.class_id) {
    sheet.subclass = choice.subclass;
  }
  if (choice.take_feat) {
    sheet.feat = choice.feat;
    add_unique(sheet.features, choice.feat);
  } else if (choice.asi_one_amount == 2) {
    sheet.abilities.set(choice.asi_one,
                        std::min(20, sheet.abilities.score(choice.asi_one) + 2));
    sheet.base_abilities.set(choice.asi_one,
                             std::min(20, sheet.base_abilities.score(choice.asi_one) + 2));
  } else if (choice.asi_one_amount == 1) {
    sheet.abilities.set(choice.asi_one,
                        std::min(20, sheet.abilities.score(choice.asi_one) + 1));
    sheet.abilities.set(choice.asi_two,
                        std::min(20, sheet.abilities.score(choice.asi_two) + 1));
  }
  for (const std::string& id : choice.new_cantrips) {
    add_unique(sheet.cantrips, id);
  }
  for (const std::string& id : choice.new_spells) {
    add_unique(sheet.spellbook, id);
  }
  if (!choice.prepared_spells.empty()) {
    sheet.spells = choice.prepared_spells;
  } else if (class_def.name == "Wizard") {
    const int prepared = prepared_count(class_def, sheet.abilities, sheet.level);
    sheet.spells.clear();
    for (const std::string& id : sheet.spellbook) {
      const Spell* spell = find_spell(catalog, id);
      if (spell != nullptr && spell->level <= max_spell_level_for(class_def, sheet.level)) {
        sheet.spells.push_back(id);
      }
      if (static_cast<int>(sheet.spells.size()) >= prepared) {
        break;
      }
    }
  } else if (class_casts_spells(class_def)) {
    // Keep previous prepared list; domain spells refresh below.
    if (sheet.spells.empty()) {
      const int prepared = prepared_count(class_def, sheet.abilities, sheet.level);
      const int max_level = max_spell_level_for(class_def, sheet.level);
      for (int lvl = 1; lvl <= max_level; ++lvl) {
        for (const std::string& id : spells_for_class(class_def, lvl)) {
          add_unique(sheet.spells, id);
          if (static_cast<int>(sheet.spells.size()) >= prepared) {
            break;
          }
        }
        if (static_cast<int>(sheet.spells.size()) >= prepared) {
          break;
        }
      }
    }
  }
  sheet.domain_spells = domain_spells_for(class_def, sheet.level);
  for (const std::string& spell : sheet.domain_spells) {
    add_unique(sheet.spells, spell);
  }
  collect_features(sheet, class_def, &catalog);
  refresh_derived(sheet, catalog);
  CreationResult result;
  result.ok = true;
  result.sheet = sheet;
  return result;
}

bool json_looks_like_sheet(const std::string& json) {
  return json.find("\"max_hp\"") != std::string::npos &&
         json.find("\"level\"") != std::string::npos;
}

CreationResult validate_sheet(CharacterSheet sheet, const CreationCatalog& catalog) {
  CreationResult result;
  if (sheet.name.empty()) {
    result.errors.push_back("name is required");
  }
  if (find_race(catalog, sheet.race) == nullptr) {
    result.errors.push_back("unknown race");
  }
  if (find_class(catalog, sheet.class_id) == nullptr) {
    result.errors.push_back("unknown class");
  }
  if (!sheet.background.empty() && find_background(catalog, sheet.background) == nullptr) {
    result.errors.push_back("unknown background");
  }
  if (sheet.level < 1 || sheet.level > kCreationMaxLevel) {
    result.errors.push_back("level must be between 1 and 20");
  }
  if (sheet.max_hp < 1) {
    result.errors.push_back("max_hp must be positive");
  }
  if (sheet.hp < 0) {
    result.errors.push_back("hp must be non-negative");
  }
  if (!result.errors.empty()) {
    return result;
  }
  sync_sheet_loadout(sheet, catalog);
  if (sheet.hp > sheet.max_hp) {
    sheet.hp = sheet.max_hp;
  }
  refresh_derived(sheet, catalog);
  result.ok = true;
  result.sheet = std::move(sheet);
  return result;
}

CreationResult award_xp(CharacterSheet sheet, int xp) {
  CreationResult result;
  if (xp < 0) {
    result.errors.push_back("xp must be non-negative");
    return result;
  }
  sheet.xp += xp;
  result.ok = true;
  result.sheet = sheet;
  return result;
}

std::string sheet_to_json(const CharacterSheet& sheet) {
  std::string out = "{";
  out += "\"schema_version\":" + std::to_string(sheet.schema_version) + ",";
  out += "\"id\":" + json_escape(sheet.id) + ",";
  out += "\"name\":" + json_escape(sheet.name) + ",";
  out += "\"race\":" + json_escape(sheet.race) + ",";
  out += "\"subrace\":" + json_escape(sheet.subrace) + ",";
  out += "\"class\":" + json_escape(sheet.class_id) + ",";
  out += "\"subclass\":" + json_escape(sheet.subclass) + ",";
  out += "\"background\":" + json_escape(sheet.background) + ",";
  out += "\"level\":" + std::to_string(sheet.level) + ",";
  out += "\"xp\":" + std::to_string(sheet.xp) + ",";
  out += "\"ability_method\":" + json_escape(method_name(sheet.ability_method)) + ",";
  out += "\"base_abilities\":";
  write_abilities(out, sheet.base_abilities);
  out += ",\"abilities\":";
  write_abilities(out, sheet.abilities);
  out += ",\"skills\":";
  write_string_array(out, sheet.skills);
  out += ",\"expertise\":";
  write_string_array(out, sheet.expertise);
  out += ",\"languages\":";
  write_string_array(out, sheet.languages);
  out += ",\"equipment\":";
  write_string_array(out, sheet.equipment);
  out += ",\"inventory\":" + inventory_to_json(sheet.inventory);
  out += ",\"fighting_style\":" + json_escape(sheet.fighting_style) + ",";
  out += "\"features\":";
  write_string_array(out, sheet.features);
  out += ",\"traits\":";
  write_string_array(out, sheet.traits);
  out += ",\"cantrips\":";
  write_string_array(out, sheet.cantrips);
  out += ",\"spells\":";
  write_string_array(out, sheet.spells);
  out += ",\"spellbook\":";
  write_string_array(out, sheet.spellbook);
  out += ",\"domain_spells\":";
  write_string_array(out, sheet.domain_spells);
  out += ",\"hit_die\":" + std::to_string(sheet.hit_die) + ",";
  out += "\"max_hp\":" + std::to_string(sheet.max_hp) + ",";
  out += "\"hp\":" + std::to_string(sheet.hp) + ",";
  out += "\"armor_class\":" + std::to_string(sheet.armor_class) + ",";
  out += "\"armor_note\":" + json_escape(sheet.armor_note) + ",";
  out += "\"speed\":" + std::to_string(sheet.speed) + ",";
  out += "\"darkvision_feet\":" + std::to_string(sheet.darkvision_feet) + ",";
  out += "\"size\":" + json_escape(sheet.size) + ",";
  out += "\"proficiency_bonus\":" + std::to_string(sheet.proficiency_bonus) + ",";
  out += "\"spell_slots\":";
  write_int_array(out, sheet.spell_slots);
  out += ",\"spellcasting_ability\":" + json_escape(sheet.spellcasting_ability) + ",";
  out += "\"spell_save_dc\":" + std::to_string(sheet.spell_save_dc) + ",";
  out += "\"spell_attack_bonus\":" + std::to_string(sheet.spell_attack_bonus) + ",";
  out += "\"sneak_attack_dice\":" + std::to_string(sheet.sneak_attack_dice) + ",";
  out += "\"hp_rolls\":";
  write_int_array(out, sheet.hp_rolls);
  out += ",\"feat\":" + json_escape(sheet.feat);
  out += ",\"classes\":[";
  for (std::size_t i = 0; i < sheet.classes.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    out += "{\"class\":" + json_escape(sheet.classes[i].class_id) +
           ",\"subclass\":" + json_escape(sheet.classes[i].subclass) +
           ",\"level\":" + std::to_string(sheet.classes[i].level) + "}";
  }
  out += "]}";
  return out;
}

bool sheet_scalar_is_string(ryml::ConstNodeRef node) {
  if (!node.has_val()) {
    return false;
  }
  if (node.is_val_dquo() || node.is_val_squo()) {
    return true;
  }
  const std::string text = yaml_io::as_string(node.val());
  if (text == "true" || text == "false" || text == "True" || text == "False" || text == "null" ||
      text == "~" || text == "Null" || text == "NULL") {
    return false;
  }
  if (text.empty()) {
    return true;
  }
  std::size_t index = 0;
  if (text[0] == '-' || text[0] == '+') {
    index = 1;
  }
  bool digits = false;
  bool dot = false;
  for (; index < text.size(); ++index) {
    const char ch = text[index];
    if (ch >= '0' && ch <= '9') {
      digits = true;
      continue;
    }
    if (ch == '.' && !dot) {
      dot = true;
      continue;
    }
    return true;
  }
  return !digits;
}

std::string require_sheet_string(ryml::ConstNodeRef root, const char* key) {
  const auto child = yaml_io::require_child(root, key);
  if (!sheet_scalar_is_string(child)) {
    throw Error(std::string("character sheet field must be a string: ") + key);
  }
  return yaml_io::as_string(child.val());
}

std::string optional_sheet_string(ryml::ConstNodeRef root, const char* key) {
  if (!yaml_io::has_child(root, key)) {
    return {};
  }
  const auto child = root[ryml::to_csubstr(key)];
  if (!sheet_scalar_is_string(child)) {
    throw Error(std::string("character sheet field must be a string: ") + key);
  }
  return yaml_io::as_string(child.val());
}

CharacterSheet sheet_from_tree(ryml::ConstNodeRef root) {
  if (!root.readable() || !root.is_map()) {
    throw Error("character sheet must be a map");
  }
  CharacterSheet sheet;
  sheet.schema_version = yaml_io::optional_int(root, "schema_version", 1);
  sheet.id = optional_sheet_string(root, "id");
  sheet.name = require_sheet_string(root, "name");
  sheet.race = require_sheet_string(root, "race");
  sheet.subrace = optional_sheet_string(root, "subrace");
  sheet.class_id = require_sheet_string(root, "class");
  sheet.subclass = optional_sheet_string(root, "subclass");
  sheet.background = optional_sheet_string(root, "background");
  sheet.level = yaml_io::require_int(root, "level");
  sheet.xp = yaml_io::optional_int(root, "xp", 0);
  sheet.ability_method = parse_method(
      yaml_io::has_child(root, "ability_method") ? optional_sheet_string(root, "ability_method")
                                                : "standard_array");
  sheet.base_abilities = read_json_abilities(yaml_io::require_child(root, "base_abilities"));
  sheet.abilities = read_json_abilities(yaml_io::require_child(root, "abilities"));
  if (yaml_io::has_child(root, "skills")) {
    sheet.skills = read_json_strings(root["skills"]);
  }
  if (yaml_io::has_child(root, "expertise")) {
    sheet.expertise = read_json_strings(root["expertise"]);
  }
  if (yaml_io::has_child(root, "languages")) {
    sheet.languages = read_json_strings(root["languages"]);
  }
  if (yaml_io::has_child(root, "equipment")) {
    sheet.equipment = read_json_strings(root["equipment"]);
  }
  if (yaml_io::has_child(root, "inventory")) {
    std::ostringstream inventory_json;
    inventory_json << root["inventory"];
    sheet.inventory = inventory_from_json(inventory_json.str());
  }
  sheet.fighting_style = optional_sheet_string(root, "fighting_style");
  if (yaml_io::has_child(root, "features")) {
    sheet.features = read_json_strings(root["features"]);
  }
  if (yaml_io::has_child(root, "traits")) {
    sheet.traits = read_json_strings(root["traits"]);
  }
  if (yaml_io::has_child(root, "cantrips")) {
    sheet.cantrips = read_json_strings(root["cantrips"]);
  }
  if (yaml_io::has_child(root, "spells")) {
    sheet.spells = read_json_strings(root["spells"]);
  }
  if (yaml_io::has_child(root, "spellbook")) {
    sheet.spellbook = read_json_strings(root["spellbook"]);
  }
  if (yaml_io::has_child(root, "domain_spells")) {
    sheet.domain_spells = read_json_strings(root["domain_spells"]);
  }
  sheet.hit_die = yaml_io::optional_int(root, "hit_die", 8);
  sheet.max_hp = yaml_io::optional_int(root, "max_hp", 1);
  sheet.hp = yaml_io::optional_int(root, "hp", sheet.max_hp);
  sheet.armor_class = yaml_io::optional_int(root, "armor_class", 10);
  sheet.armor_note = optional_sheet_string(root, "armor_note");
  sheet.speed = yaml_io::optional_int(root, "speed", 30);
  sheet.darkvision_feet = yaml_io::optional_int(root, "darkvision_feet", 0);
  sheet.size = yaml_io::has_child(root, "size") ? optional_sheet_string(root, "size") : "Medium";
  sheet.proficiency_bonus = yaml_io::optional_int(root, "proficiency_bonus", 2);
  if (yaml_io::has_child(root, "spell_slots")) {
    sheet.spell_slots = read_json_ints(root["spell_slots"]);
  }
  sheet.spellcasting_ability = optional_sheet_string(root, "spellcasting_ability");
  sheet.spell_save_dc = yaml_io::optional_int(root, "spell_save_dc", 0);
  sheet.spell_attack_bonus = yaml_io::optional_int(root, "spell_attack_bonus", 0);
  sheet.sneak_attack_dice = yaml_io::optional_int(root, "sneak_attack_dice", 0);
  if (yaml_io::has_child(root, "hp_rolls")) {
    sheet.hp_rolls = read_json_ints(root["hp_rolls"]);
  }
  sheet.feat = optional_sheet_string(root, "feat");
  if (yaml_io::has_child(root, "classes") && root["classes"].is_seq()) {
    for (const auto child : root["classes"].children()) {
      ClassLevel row;
      row.class_id = yaml_io::optional_string(child, "class");
      row.subclass = yaml_io::optional_string(child, "subclass");
      row.level = yaml_io::optional_int(child, "level", 1);
      if (!row.class_id.empty()) {
        sheet.classes.push_back(row);
      }
    }
  }
  ensure_class_levels(sheet);
  return sheet;
}

CharacterSheet sheet_from_json(const std::string& json) {
  auto document = yaml_io::parse_yaml(json);
  return sheet_from_tree(document.tree.rootref());
}

void save_sheet_file(const CharacterSheet& sheet, const std::string& path) {
  std::ofstream out(path);
  if (!out) {
    throw Error("failed to write character file: " + path);
  }
  const std::string json = sheet_to_json(sheet);
  out.write(json.data(), static_cast<std::streamsize>(json.size()));
}

CharacterSheet load_sheet_file(const std::string& path) {
  return sheet_from_json(yaml_io::read_file(path));
}

std::string draft_to_json(const CreationDraft& draft) {
  std::string out = "{";
  out += "\"name\":" + json_escape(draft.name) + ",";
  out += "\"race\":" + json_escape(draft.race) + ",";
  out += "\"subrace\":" + json_escape(draft.subrace) + ",";
  out += "\"class\":" + json_escape(draft.class_id) + ",";
  out += "\"background\":" + json_escape(draft.background) + ",";
  out += "\"ability_method\":" + json_escape(method_name(draft.ability_method)) + ",";
  out += "\"abilities\":";
  write_abilities(out, draft.abilities);
  out += ",\"rolled_scores\":";
  write_int_array(out, draft.rolled_scores);
  out += ",\"skills\":";
  write_string_array(out, draft.skills);
  out += ",\"racial_skills\":";
  write_string_array(out, draft.racial_skills);
  out += ",\"expertise\":";
  write_string_array(out, draft.expertise);
  out += ",\"equipment_choices\":";
  write_int_array(out, draft.equipment_choices);
  out += ",\"equipment_picks\":";
  write_string_array(out, draft.equipment_picks);
  out += ",\"fighting_style\":" + json_escape(draft.fighting_style) + ",";
  out += "\"subclass\":" + json_escape(draft.subclass) + ",";
  out += "\"cantrips\":";
  write_string_array(out, draft.cantrips);
  out += ",\"spells\":";
  write_string_array(out, draft.spells);
  out += ",\"racial_cantrip\":" + json_escape(draft.racial_cantrip) + ",";
  out += "\"languages\":";
  write_string_array(out, draft.languages);
  out += ",\"tool_choice\":" + json_escape(draft.tool_choice) + ",";
  out += "\"flexible_abilities\":[";
  for (std::size_t i = 0; i < draft.flexible_abilities.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    out += json_escape(ability_abbrev(draft.flexible_abilities[i]));
  }
  out += "]}";
  return out;
}

CreationDraft draft_from_json(const std::string& json) {
  auto document = yaml_io::parse_yaml(json);
  const auto root = document.tree.rootref();
  CreationDraft draft;
  draft.name = yaml_io::optional_string(root, "name");
  draft.race = yaml_io::optional_string(root, "race");
  draft.subrace = yaml_io::optional_string(root, "subrace");
  draft.class_id = yaml_io::optional_string(root, "class");
  draft.background = yaml_io::optional_string(root, "background");
  draft.ability_method = parse_method(yaml_io::optional_string(root, "ability_method", "standard_array"));
  if (yaml_io::has_child(root, "abilities")) {
    draft.abilities = read_json_abilities(root["abilities"]);
  }
  if (yaml_io::has_child(root, "rolled_scores")) {
    draft.rolled_scores = read_json_ints(root["rolled_scores"]);
  }
  if (yaml_io::has_child(root, "skills")) {
    draft.skills = read_json_strings(root["skills"]);
  }
  if (yaml_io::has_child(root, "racial_skills")) {
    draft.racial_skills = read_json_strings(root["racial_skills"]);
  }
  if (yaml_io::has_child(root, "expertise")) {
    draft.expertise = read_json_strings(root["expertise"]);
  }
  if (yaml_io::has_child(root, "equipment_choices")) {
    draft.equipment_choices = read_json_ints(root["equipment_choices"]);
  }
  if (yaml_io::has_child(root, "equipment_picks")) {
    draft.equipment_picks = read_json_strings(root["equipment_picks"]);
  }
  draft.fighting_style = yaml_io::optional_string(root, "fighting_style");
  draft.subclass = yaml_io::optional_string(root, "subclass");
  if (yaml_io::has_child(root, "cantrips")) {
    draft.cantrips = read_json_strings(root["cantrips"]);
  }
  if (yaml_io::has_child(root, "spells")) {
    draft.spells = read_json_strings(root["spells"]);
  }
  draft.racial_cantrip = yaml_io::optional_string(root, "racial_cantrip");
  if (yaml_io::has_child(root, "languages")) {
    draft.languages = read_json_strings(root["languages"]);
  }
  draft.tool_choice = yaml_io::optional_string(root, "tool_choice");
  if (yaml_io::has_child(root, "flexible_abilities")) {
    for (const std::string& text : read_json_strings(root["flexible_abilities"])) {
      draft.flexible_abilities.push_back(parse_ability(text));
    }
  }
  return draft;
}

Character character_from_sheet(const CharacterSheet& sheet, const CreationCatalog& catalog) {
  Character character;
  character.schema_version = 1;
  character.id = sheet.id;
  character.name = sheet.name;
  character.race = sheet.race;
  character.class_name = sheet.class_id;
  character.subclass = sheet.subclass;
  character.level = sheet.level;
  character.size = sheet.size;
  character.armor_class = sheet.armor_class;
  character.armor_note = sheet.armor_note;
  character.equipment = sheet.equipment;
  character.armor_proficiencies = sheet.armor_proficiencies;
  character.weapon_proficiencies = sheet.weapon_proficiencies;
  character.fighting_style = sheet.fighting_style;
  character.equipped_main_hand.clear();
  character.equipped_off_hand.clear();
  character.equipped_armor.clear();
  if (const ItemStack* main = find_stack(sheet.inventory, sheet.inventory.equipped.main_hand)) {
    character.equipped_main_hand = main->item_id;
  }
  if (const ItemStack* off = find_stack(sheet.inventory, sheet.inventory.equipped.off_hand)) {
    character.equipped_off_hand = off->item_id;
  }
  if (const ItemStack* armor = find_stack(sheet.inventory, sheet.inventory.equipped.armor)) {
    character.equipped_armor = armor->item_id;
  }
  character.hit_points = sheet.max_hp;
  character.hit_dice = std::to_string(sheet.level) + "d" + std::to_string(sheet.hit_die);
  character.speed_walk = sheet.speed;
  character.abilities = sheet.abilities;
  character.save_proficiencies = sheet.save_proficiencies;
  character.features = sheet.features;
  character.traits = sheet.traits;
  character.sneak_attack_dice = sheet.sneak_attack_dice;
  character.skills = sheet.skills;
  character.darkvision_feet = sheet.darkvision_feet;
  character.perception_proficient = contains(sheet.skills, "perception");
  character.stealth_proficient = contains(sheet.skills, "stealth");
  const int prof = sheet.proficiency_bonus;
  character.perception_bonus =
      sheet.abilities.modifier(Ability::Wisdom) + (character.perception_proficient ? prof : 0);
  character.stealth_bonus =
      sheet.abilities.modifier(Ability::Dexterity) + (character.stealth_proficient ? prof : 0);
  if (contains(sheet.expertise, "perception")) {
    character.perception_bonus += prof;
  }
  if (contains(sheet.expertise, "stealth")) {
    character.stealth_bonus += prof;
  }
  character.passive_perception = 10 + character.perception_bonus;
  Actor loadout = sheet_as_actor(sheet);
  recompute_loadout(loadout, catalog.items, nullptr);
  character.attacks = loadout.attacks;
  character.armor_class = loadout.armor_class;
  character.armor_note = loadout.armor_note;
  if (!sheet.spellcasting_ability.empty()) {
    character.spellcasting.present = true;
    character.spellcasting.ability = parse_ability(sheet.spellcasting_ability);
    character.spellcasting.save_dc = sheet.spell_save_dc;
    character.spellcasting.attack_bonus = sheet.spell_attack_bonus;
    character.spellcasting.slots = sheet.spell_slots;
    character.spellcasting.spells = sheet.cantrips;
    for (const std::string& spell : sheet.spells) {
      add_unique(character.spellcasting.spells, spell);
    }
  }
  (void)catalog;
  return character;
}

}  // namespace hexcore

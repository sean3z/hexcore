// SPDX-License-Identifier: Apache-2.0
#include "hexcore_creator.h"

#include "hexcore/ability.hpp"
#include "hexcore/error.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/runtime.hpp"
#include "hexcore/files.hpp"

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <filesystem>

using namespace godot;

namespace {

std::string utf8(const String& text) { return std::string(text.utf8().get_data()); }

Array string_array(const std::vector<std::string>& values) {
  Array out;
  for (const std::string& value : values) {
    out.push_back(String(value.c_str()));
  }
  return out;
}

std::vector<std::string> to_strings(const Array& values) {
  std::vector<std::string> out;
  for (int i = 0; i < values.size(); ++i) {
    out.push_back(utf8(String(values[i])));
  }
  return out;
}

std::vector<int> to_ints(const Array& values) {
  std::vector<int> out;
  for (int i = 0; i < values.size(); ++i) {
    out.push_back(static_cast<int>(values[i]));
  }
  return out;
}

Dictionary abilities_dict(const hexcore::AbilityScores& scores) {
  Dictionary out;
  out["str"] = scores.strength;
  out["dex"] = scores.dexterity;
  out["con"] = scores.constitution;
  out["int"] = scores.intelligence;
  out["wis"] = scores.wisdom;
  out["cha"] = scores.charisma;
  return out;
}

hexcore::AbilityScores abilities_from_dict(const Dictionary& values) {
  hexcore::AbilityScores scores;
  scores.strength = static_cast<int>(values.get("str", 10));
  scores.dexterity = static_cast<int>(values.get("dex", 10));
  scores.constitution = static_cast<int>(values.get("con", 10));
  scores.intelligence = static_cast<int>(values.get("int", 10));
  scores.wisdom = static_cast<int>(values.get("wis", 10));
  scores.charisma = static_cast<int>(values.get("cha", 10));
  return scores;
}

}  // namespace

void HexcoreCreator::_bind_methods() {
  ADD_SIGNAL(MethodInfo("quest_started", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("quest_advanced", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("quest_completed", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("rest_started", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("rest_completed", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ADD_SIGNAL(MethodInfo("time_advanced", PropertyInfo(Variant::STRING, "subject"),
                        PropertyInfo(Variant::STRING, "detail")));
  ClassDB::bind_method(D_METHOD("load_catalog", "data_root", "seed"), &HexcoreCreator::load_catalog);
  ClassDB::bind_method(D_METHOD("list_races"), &HexcoreCreator::list_races);
  ClassDB::bind_method(D_METHOD("list_classes"), &HexcoreCreator::list_classes);
  ClassDB::bind_method(D_METHOD("list_backgrounds"), &HexcoreCreator::list_backgrounds);
  ClassDB::bind_method(D_METHOD("get_race", "race_id"), &HexcoreCreator::get_race);
  ClassDB::bind_method(D_METHOD("get_class", "class_id"), &HexcoreCreator::get_class);
  ClassDB::bind_method(D_METHOD("get_background", "background_id"), &HexcoreCreator::get_background);
  ClassDB::bind_method(D_METHOD("list_spells", "class_id", "spell_level"),
                       &HexcoreCreator::list_spells);
  ClassDB::bind_method(D_METHOD("get_spell", "spell_id"), &HexcoreCreator::get_spell);
  ClassDB::bind_method(D_METHOD("roll_ability_scores"), &HexcoreCreator::roll_ability_scores);
  ClassDB::bind_method(D_METHOD("validate_draft", "draft"), &HexcoreCreator::validate_draft);
  ClassDB::bind_method(D_METHOD("build_character", "draft"), &HexcoreCreator::build_character);
  ClassDB::bind_method(D_METHOD("award_xp", "sheet", "xp"), &HexcoreCreator::award_xp);
  ClassDB::bind_method(D_METHOD("validate_level_up", "sheet", "choice"),
                       &HexcoreCreator::validate_level_up);
  ClassDB::bind_method(D_METHOD("apply_level_up", "sheet", "choice"), &HexcoreCreator::apply_level_up);
  ClassDB::bind_method(D_METHOD("sheet_to_json", "sheet"), &HexcoreCreator::sheet_to_json);
  ClassDB::bind_method(D_METHOD("sheet_from_json", "json"), &HexcoreCreator::sheet_from_json);
  ClassDB::bind_method(D_METHOD("save_sheet", "sheet", "path"), &HexcoreCreator::save_sheet);
  ClassDB::bind_method(D_METHOD("load_sheet", "path"), &HexcoreCreator::load_sheet);
  ClassDB::bind_method(D_METHOD("draft_to_json", "draft"), &HexcoreCreator::draft_to_json);
  ClassDB::bind_method(D_METHOD("xp_for_level", "level"), &HexcoreCreator::xp_for_level);
  ClassDB::bind_method(D_METHOD("feats_enabled"), &HexcoreCreator::feats_enabled);
  ClassDB::bind_method(D_METHOD("multiclassing_enabled"), &HexcoreCreator::multiclassing_enabled);
}

HexcoreCreator::HexcoreCreator() = default;

Dictionary HexcoreCreator::fail(const String& error) const {
  Dictionary result;
  result["ok"] = false;
  result["error"] = error;
  return result;
}

void HexcoreCreator::bind_live() { live_ = true; }

namespace {
void sync_live_creator(bool live, hexcore::CreationCatalog& catalog, bool& loaded) {
  if (!live) {
    return;
  }
  if (hexcore::live_runtime().catalog_loaded()) {
    catalog = hexcore::live_runtime().catalog();
    loaded = true;
  }
}

hexcore::DiceEngine* creator_dice(bool live, std::unique_ptr<hexcore::DiceEngine>& dice) {
  if (live) {
    return &hexcore::live_runtime().dice();
  }
  return dice.get();
}
}  // namespace

Dictionary HexcoreCreator::load_catalog(const String& data_root, int64_t seed) {
  try {
    const std::string play_root = hexcore::play_data_root(utf8(data_root));
    const std::filesystem::path root(play_root);
    const std::string schema_root = hexcore::resolve_runtime_schema_root(play_root);
    const std::string rules_path = hexcore::resolve_rules_path(play_root);
    catalog_ = hexcore::load_creation_catalog(play_root, schema_root, rules_path);
    if (live_) {
      hexcore::live_runtime().reseed(static_cast<std::uint64_t>(seed));
      hexcore::live_runtime().load_catalog(play_root, schema_root, rules_path);
    } else {
      dice_ = std::make_unique<hexcore::DiceEngine>(static_cast<std::uint64_t>(seed));
    }
    loaded_ = true;
    Dictionary result;
    result["ok"] = true;
    result["races"] = list_races();
    result["classes"] = list_classes();
    result["backgrounds"] = list_backgrounds();
    result["feats"] = catalog_.rules.feats;
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Array HexcoreCreator::list_races() const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  Array out;
  try {
  for (const auto& entry : catalog_.races) {
    Dictionary item;
    item["id"] = String(entry.first.c_str());
    item["name"] = String(entry.second.name.c_str());
    Array subraces;
    for (const hexcore::SubraceDef& subrace : entry.second.subraces) {
      Dictionary row;
      row["id"] = String(subrace.id.c_str());
      row["name"] = String(subrace.name.c_str());
      subraces.push_back(row);
    }
    item["subraces"] = subraces;
    out.push_back(item);
  }
  return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return out;
  }
}

Array HexcoreCreator::list_classes() const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  Array out;
  try {
  for (const auto& entry : catalog_.classes) {
    Dictionary item;
    item["id"] = String(entry.first.c_str());
    item["name"] = String(entry.second.name.c_str());
    item["hit_die"] = entry.second.hit_die;
    item["subclass_level"] = entry.second.subclass_level;
    out.push_back(item);
  }
  return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return out;
  }
}

Array HexcoreCreator::list_backgrounds() const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  Array out;
  try {
  for (const auto& entry : catalog_.backgrounds) {
    Dictionary item;
    item["id"] = String(entry.first.c_str());
    item["name"] = String(entry.second.name.c_str());
    out.push_back(item);
  }
  return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return out;
  }
}

Dictionary HexcoreCreator::get_race(const String& race_id) const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  try {
  const std::string key = utf8(race_id);
  auto it = catalog_.races.find(key);
  if (it == catalog_.races.end()) {
    return fail("unknown race");
  }
  Dictionary out;
  out["ok"] = true;
  out["id"] = String(it->first.c_str());
  out["name"] = String(it->second.name.c_str());
  out["speed"] = it->second.speed;
  out["size"] = String(it->second.size.c_str());
  out["darkvision"] = it->second.darkvision_feet;
  out["skill_choice_count"] = it->second.skill_choice_count;
  out["skill_proficiencies"] = string_array(it->second.skill_proficiencies);
  out["flexible_ability_count"] = it->second.flexible_ability_count;
  Dictionary race_bonuses;
  race_bonuses["str"] = it->second.ability_bonuses.strength;
  race_bonuses["dex"] = it->second.ability_bonuses.dexterity;
  race_bonuses["con"] = it->second.ability_bonuses.constitution;
  race_bonuses["int"] = it->second.ability_bonuses.intelligence;
  race_bonuses["wis"] = it->second.ability_bonuses.wisdom;
  race_bonuses["cha"] = it->second.ability_bonuses.charisma;
  out["ability_bonuses"] = race_bonuses;
  out["model"] = String(it->second.model.c_str());
  out["model_scale"] = it->second.model_scale;
  out["model_width"] = it->second.model_width;
  out["model_tint"] = String(it->second.model_tint.c_str());
  Array subraces;
  for (const hexcore::SubraceDef& subrace : it->second.subraces) {
    Dictionary row;
    row["id"] = String(subrace.id.c_str());
    row["name"] = String(subrace.name.c_str());
    row["cantrip"] = !subrace.cantrip_ability.empty();
    Dictionary sub_bonuses;
    sub_bonuses["str"] = subrace.ability_bonuses.strength;
    sub_bonuses["dex"] = subrace.ability_bonuses.dexterity;
    sub_bonuses["con"] = subrace.ability_bonuses.constitution;
    sub_bonuses["int"] = subrace.ability_bonuses.intelligence;
    sub_bonuses["wis"] = subrace.ability_bonuses.wisdom;
    sub_bonuses["cha"] = subrace.ability_bonuses.charisma;
    row["ability_bonuses"] = sub_bonuses;
    subraces.push_back(row);
  }
  out["subraces"] = subraces;
  return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::get_class(const String& class_id) const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  try {
  const std::string key = utf8(class_id);
  auto it = catalog_.classes.find(key);
  if (it == catalog_.classes.end()) {
    return fail("unknown class");
  }
  Dictionary out;
  out["ok"] = true;
  out["id"] = String(it->first.c_str());
  out["name"] = String(it->second.name.c_str());
  out["hit_die"] = it->second.hit_die;
  out["skill_choices"] = string_array(it->second.skill_choices);
  out["skill_choice_count"] = it->second.skill_choice_count;
  out["expertise_count"] = it->second.expertise_count;
  out["fighting_styles"] = string_array(it->second.fighting_styles);
  out["subclass_level"] = it->second.subclass_level;
  out["subclasses"] = string_array(it->second.subclasses);
  out["spellcasting"] = String(it->second.spellcasting.c_str());
  out["spellcasting_ability"] = String(it->second.spellcasting_ability.c_str());
  out["spells_prepared_formula"] = String(it->second.spells_prepared_formula.c_str());
  out["model"] = String(it->second.model.c_str());
  out["model_tint"] = String(it->second.model_tint.c_str());
  Array keep;
  for (const std::string& piece : it->second.model_keep) {
    keep.push_back(String(piece.c_str()));
  }
  out["model_keep"] = keep;
  Array asi;
  for (int level : it->second.asi_levels) {
    asi.push_back(level);
  }
  out["asi_levels"] = asi;
  Array cantrips_known;
  for (int count : it->second.cantrips_known) {
    cantrips_known.push_back(count);
  }
  out["cantrips_known"] = cantrips_known;
  Array spellbook;
  for (int count : it->second.spellbook_spells) {
    spellbook.push_back(count);
  }
  out["spellbook_spells"] = spellbook;
  Array bundles;
  for (const hexcore::EquipmentBundle& bundle : it->second.starting_equipment) {
    Array options;
    for (const auto& option : bundle.options) {
      options.push_back(string_array(option));
    }
    bundles.push_back(options);
  }
  out["starting_equipment"] = bundles;
  return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::get_background(const String& background_id) const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  try {
    const std::string key = utf8(background_id);
    auto it = catalog_.backgrounds.find(key);
    if (it == catalog_.backgrounds.end()) {
      return fail("unknown background");
    }
    Dictionary out;
    out["ok"] = true;
    out["id"] = String(it->first.c_str());
    out["name"] = String(it->second.name.c_str());
    out["skills"] = string_array(it->second.skills);
    out["feature"] = String(it->second.feature.c_str());
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Array HexcoreCreator::list_spells(const String& class_id, int spell_level) const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  Array out;
  try {
    auto it = catalog_.classes.find(utf8(class_id));
    if (it == catalog_.classes.end()) {
      return out;
    }
    for (const auto& row : it->second.spell_list) {
      if (row.first != spell_level) {
        continue;
      }
      for (const std::string& id : row.second) {
        Dictionary item;
        item["id"] = String(id.c_str());
        auto spell = catalog_.spells.find(id);
        item["name"] = spell == catalog_.spells.end() ? String(id.c_str())
                                                      : String(spell->second.name.c_str());
        item["level"] = spell_level;
        out.push_back(item);
      }
    }
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return out;
  }
}

Dictionary HexcoreCreator::get_spell(const String& spell_id) const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  try {
    auto it = catalog_.spells.find(utf8(spell_id));
    if (it == catalog_.spells.end()) {
      return fail("unknown spell");
    }
    Dictionary out;
    out["ok"] = true;
    out["id"] = String(it->second.id.c_str());
    out["name"] = String(it->second.name.c_str());
    out["level"] = it->second.level;
    return out;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::roll_ability_scores() {
  hexcore::DiceEngine* dice = creator_dice(live_, dice_);
  if (dice == nullptr) {
    return fail("catalog not loaded");
  }
  try {
    const std::vector<int> scores = hexcore::roll_ability_scores(*dice);
    Dictionary result;
    result["ok"] = true;
    Array values;
    for (int score : scores) {
      values.push_back(score);
    }
    result["scores"] = values;
    result["log_size"] = static_cast<int64_t>(dice->log().size());
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

hexcore::CreationDraft HexcoreCreator::draft_from_dict(const Dictionary& draft) const {
  return hexcore::draft_from_json(utf8(draft_to_json(draft)));
}

Dictionary HexcoreCreator::draft_to_dict(const hexcore::CreationDraft& draft) const {
  Dictionary out;
  out["name"] = String(draft.name.c_str());
  out["race"] = String(draft.race.c_str());
  out["subrace"] = String(draft.subrace.c_str());
  out["class"] = String(draft.class_id.c_str());
  out["background"] = String(draft.background.c_str());
  return out;
}

String HexcoreCreator::draft_to_json(const Dictionary& draft) const {
  try {
  hexcore::CreationDraft value;
  value.name = utf8(String(draft.get("name", "")));
  value.race = utf8(String(draft.get("race", "")));
  value.subrace = utf8(String(draft.get("subrace", "")));
  value.class_id = utf8(String(draft.get("class", "")));
  value.background = utf8(String(draft.get("background", "")));
  const String method = String(draft.get("ability_method", "standard_array"));
  if (method == "point_buy") {
    value.ability_method = hexcore::AbilityMethod::PointBuy;
  } else if (method == "rolled") {
    value.ability_method = hexcore::AbilityMethod::Rolled;
  }
  value.abilities = abilities_from_dict(draft.get("abilities", Dictionary()));
  value.rolled_scores = to_ints(draft.get("rolled_scores", Array()));
  value.skills = to_strings(draft.get("skills", Array()));
  value.racial_skills = to_strings(draft.get("racial_skills", Array()));
  value.expertise = to_strings(draft.get("expertise", Array()));
  value.equipment_choices = to_ints(draft.get("equipment_choices", Array()));
  value.equipment_picks = to_strings(draft.get("equipment_picks", Array()));
  value.fighting_style = utf8(String(draft.get("fighting_style", "")));
  value.subclass = utf8(String(draft.get("subclass", "")));
  value.cantrips = to_strings(draft.get("cantrips", Array()));
  value.spells = to_strings(draft.get("spells", Array()));
  value.racial_cantrip = utf8(String(draft.get("racial_cantrip", "")));
  value.languages = to_strings(draft.get("languages", Array()));
  value.tool_choice = utf8(String(draft.get("tool_choice", "")));
  for (const std::string& text : to_strings(draft.get("flexible_abilities", Array()))) {
    value.flexible_abilities.push_back(hexcore::parse_ability(text));
  }
  return String(hexcore::draft_to_json(value).c_str());
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return String();
  }
}

Dictionary HexcoreCreator::validate_draft(const Dictionary& draft) const {
  try {
    const hexcore::CreationResult result =
        hexcore::validate_draft(hexcore::draft_from_json(utf8(draft_to_json(draft))), catalog_);
    return result_dict(result);
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::build_character(const Dictionary& draft) {
  try {
    const hexcore::CreationResult result = hexcore::build_character(
        hexcore::draft_from_json(utf8(draft_to_json(draft))), catalog_, creator_dice(live_, dice_));
    return result_dict(result);
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

hexcore::CharacterSheet HexcoreCreator::sheet_from_dict(const Dictionary& sheet) const {
  if (sheet.has("json")) {
    return hexcore::sheet_from_json(utf8(String(sheet["json"])));
  }
  return hexcore::sheet_from_json(utf8(sheet_to_json(sheet)));
}

Dictionary HexcoreCreator::sheet_to_dict(const hexcore::CharacterSheet& sheet) const {
  Dictionary out;
  out["ok"] = true;
  out["json"] = String(hexcore::sheet_to_json(sheet).c_str());
  out["id"] = String(sheet.id.c_str());
  out["name"] = String(sheet.name.c_str());
  out["race"] = String(sheet.race.c_str());
  out["subrace"] = String(sheet.subrace.c_str());
  out["class"] = String(sheet.class_id.c_str());
  out["subclass"] = String(sheet.subclass.c_str());
  out["background"] = String(sheet.background.c_str());
  out["level"] = sheet.level;
  out["xp"] = sheet.xp;
  out["abilities"] = abilities_dict(sheet.abilities);
  out["skills"] = string_array(sheet.skills);
  out["expertise"] = string_array(sheet.expertise);
  out["equipment"] = string_array(sheet.equipment);
  out["features"] = string_array(sheet.features);
  out["traits"] = string_array(sheet.traits);
  Array classes;
  for (const hexcore::ClassLevel& row : sheet.classes) {
    Dictionary item;
    item["class"] = String(row.class_id.c_str());
    item["subclass"] = String(row.subclass.c_str());
    item["level"] = row.level;
    classes.push_back(item);
  }
  out["classes"] = classes;
  out["cantrips"] = string_array(sheet.cantrips);
  out["spells"] = string_array(sheet.spells);
  out["spellbook"] = string_array(sheet.spellbook);
  out["max_hp"] = sheet.max_hp;
  out["hp"] = sheet.hp;
  out["armor_class"] = sheet.armor_class;
  out["speed"] = sheet.speed;
  out["proficiency_bonus"] = sheet.proficiency_bonus;
  out["hit_die"] = sheet.hit_die;
  Array slots;
  for (int slot : sheet.spell_slots) {
    slots.push_back(slot);
  }
  out["spell_slots"] = slots;
  out["sneak_attack_dice"] = sheet.sneak_attack_dice;
  out["fighting_style"] = String(sheet.fighting_style.c_str());
  return out;
}

String HexcoreCreator::sheet_to_json(const Dictionary& sheet) const {
  try {
    if (sheet.has("json")) {
      return String(sheet["json"]);
    }
    hexcore::CharacterSheet value = hexcore::sheet_from_json("{}");
    (void)value;
    // Rebuild from dictionary fields via JSON already stored after build.
    return String(sheet.get("json", "{}"));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return String();
  }
}

Dictionary HexcoreCreator::result_dict(const hexcore::CreationResult& result) const {
  Dictionary out;
  out["ok"] = result.ok;
  Array errors;
  for (const std::string& error : result.errors) {
    errors.push_back(String(error.c_str()));
  }
  out["errors"] = errors;
  if (!result.errors.empty()) {
    out["error"] = String(result.errors.front().c_str());
  }
  if (result.ok) {
    Dictionary sheet = sheet_to_dict(result.sheet);
    for (const Variant& key : sheet.keys()) {
      out[key] = sheet[key];
    }
    out["sheet"] = sheet;
  }
  return out;
}

Dictionary HexcoreCreator::award_xp(const Dictionary& sheet, int xp) const {
  try {
    return result_dict(hexcore::award_xp(hexcore::sheet_from_json(utf8(sheet_to_json(sheet))), xp));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

hexcore::LevelUpChoice HexcoreCreator::choice_from_dict(const Dictionary& choice) const {
  hexcore::LevelUpChoice value;
  value.class_id = utf8(String(choice.get("class_id", choice.get("class", ""))));
  value.roll_hp = static_cast<bool>(choice.get("roll_hp", false));
  value.subclass = utf8(String(choice.get("subclass", "")));
  value.take_feat = static_cast<bool>(choice.get("take_feat", false));
  value.feat = utf8(String(choice.get("feat", "")));
  value.asi_one = hexcore::parse_ability(utf8(String(choice.get("asi_one", "str"))));
  value.asi_one_amount = static_cast<int>(choice.get("asi_one_amount", 0));
  value.asi_two = hexcore::parse_ability(utf8(String(choice.get("asi_two", "dex"))));
  value.asi_two_amount = static_cast<int>(choice.get("asi_two_amount", 0));
  value.new_cantrips = to_strings(choice.get("new_cantrips", Array()));
  value.new_spells = to_strings(choice.get("new_spells", Array()));
  value.prepared_spells = to_strings(choice.get("prepared_spells", Array()));
  return value;
}

Dictionary HexcoreCreator::validate_level_up(const Dictionary& sheet, const Dictionary& choice) const {
  try {
    return result_dict(hexcore::validate_level_up(hexcore::sheet_from_json(utf8(sheet_to_json(sheet))),
                                                  choice_from_dict(choice), catalog_));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::apply_level_up(const Dictionary& sheet, const Dictionary& choice) {
  try {
    hexcore::DiceEngine* dice = creator_dice(live_, dice_);
    if (dice == nullptr) {
      return fail("catalog not loaded");
    }
    return result_dict(hexcore::apply_level_up(hexcore::sheet_from_json(utf8(sheet_to_json(sheet))),
                                               choice_from_dict(choice), catalog_, *dice));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::sheet_from_json(const String& json) const {
  try {
    return sheet_to_dict(hexcore::sheet_from_json(utf8(json)));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::save_sheet(const Dictionary& sheet, const String& path) const {
  try {
    const String resolved = ProjectSettings::get_singleton()->globalize_path(path);
    hexcore::save_sheet_file(hexcore::sheet_from_json(utf8(sheet_to_json(sheet))), utf8(resolved));
    Dictionary result;
    result["ok"] = true;
    result["path"] = path;
    result["resolved"] = resolved;
    return result;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

Dictionary HexcoreCreator::load_sheet(const String& path) const {
  try {
    const String resolved = ProjectSettings::get_singleton()->globalize_path(path);
    return sheet_to_dict(hexcore::load_sheet_file(utf8(resolved)));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return fail(String(ex.what()));
  }
}

int HexcoreCreator::xp_for_level(int level) const {
  try {
    return hexcore::xp_for_level(level);
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return 0;
  }
}

bool HexcoreCreator::feats_enabled() const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  try {
    return catalog_.rules.feats;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return false;
  }
}

bool HexcoreCreator::multiclassing_enabled() const {
  sync_live_creator(live_, const_cast<HexcoreCreator*>(this)->catalog_, const_cast<HexcoreCreator*>(this)->loaded_);
  try {
    return catalog_.rules.multiclassing;
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreCreator: ") + ex.what());
    return false;
  }
}

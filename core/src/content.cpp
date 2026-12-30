// SPDX-License-Identifier: Apache-2.0
#include "hexcore/content.hpp"

#include "hexcore/ability.hpp"
#include "hexcore/assets.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/error.hpp"
#include "hexcore/spell_vfx.hpp"
#include "yaml_io.hpp"

#include <filesystem>

#include <algorithm>
#include <cctype>
#include <limits>
#include <unordered_set>
#include <utility>

namespace hexcore {
namespace {

AbilityScores read_abilities(ryml::ConstNodeRef node) {
  AbilityScores scores;
  scores.set(Ability::Strength, yaml_io::require_int(node, "str"));
  scores.set(Ability::Dexterity, yaml_io::require_int(node, "dex"));
  scores.set(Ability::Constitution, yaml_io::require_int(node, "con"));
  scores.set(Ability::Intelligence, yaml_io::require_int(node, "int"));
  scores.set(Ability::Wisdom, yaml_io::require_int(node, "wis"));
  scores.set(Ability::Charisma, yaml_io::require_int(node, "cha"));
  return scores;
}

std::vector<std::string> read_string_seq(ryml::ConstNodeRef node) {
  if (!node.is_seq()) {
    throw Error("expected a sequence of strings");
  }
  std::vector<std::string> values;
  for (ryml::ConstNodeRef child : node.children()) {
    if (!child.has_val()) {
      throw Error("sequence entries must be strings");
    }
    values.push_back(yaml_io::as_string(child.val()));
  }
  return values;
}

std::vector<std::string> optional_string_seq(ryml::ConstNodeRef root, const char* key) {
  if (!yaml_io::has_child(root, key)) {
    return {};
  }
  return read_string_seq(root[ryml::to_csubstr(key)]);
}

std::vector<int> optional_int_seq(ryml::ConstNodeRef root, const char* key) {
  std::vector<int> values;
  if (!yaml_io::has_child(root, key)) {
    return values;
  }
  const auto node = root[ryml::to_csubstr(key)];
  if (!node.is_seq()) {
    throw Error(std::string(key) + " must be a sequence");
  }
  for (ryml::ConstNodeRef child : node.children()) {
    if (!child.has_val()) {
      throw Error(std::string(key) + " entries must be integers");
    }
    values.push_back(yaml_io::parse_int_text(yaml_io::as_string(child.val()), key));
  }
  return values;
}

AbilityScores read_bonus_map(ryml::ConstNodeRef node) {
  AbilityScores scores;
  scores.strength = 0;
  scores.dexterity = 0;
  scores.constitution = 0;
  scores.intelligence = 0;
  scores.wisdom = 0;
  scores.charisma = 0;
  if (!node.readable() || !node.is_map()) {
    return scores;
  }
  if (yaml_io::has_child(node, "str")) {
    scores.strength = yaml_io::optional_int(node, "str", 0);
  }
  if (yaml_io::has_child(node, "dex")) {
    scores.dexterity = yaml_io::optional_int(node, "dex", 0);
  }
  if (yaml_io::has_child(node, "con")) {
    scores.constitution = yaml_io::optional_int(node, "con", 0);
  }
  if (yaml_io::has_child(node, "int")) {
    scores.intelligence = yaml_io::optional_int(node, "int", 0);
  }
  if (yaml_io::has_child(node, "wis")) {
    scores.wisdom = yaml_io::optional_int(node, "wis", 0);
  }
  if (yaml_io::has_child(node, "cha")) {
    scores.charisma = yaml_io::optional_int(node, "cha", 0);
  }
  return scores;
}

std::vector<Ability> optional_ability_seq(ryml::ConstNodeRef root, const char* key) {
  std::vector<Ability> values;
  for (const std::string& text : optional_string_seq(root, key)) {
    values.push_back(parse_ability(text));
  }
  return values;
}

std::vector<std::pair<int, std::vector<std::string>>> read_level_map(ryml::ConstNodeRef root,
                                                                    const char* key) {
  std::vector<std::pair<int, std::vector<std::string>>> table;
  if (!yaml_io::has_child(root, key)) {
    return table;
  }
  const auto node = root[ryml::to_csubstr(key)];
  if (!node.is_map()) {
    throw Error(std::string(key) + " must be a map");
  }
  for (ryml::ConstNodeRef child : node.children()) {
    const int level = yaml_io::parse_int_text(yaml_io::as_string(child.key()), key);
    table.push_back({level, read_string_seq(child)});
  }
  return table;
}

std::vector<DamageType> read_damage_seq(ryml::ConstNodeRef node) {
  std::vector<DamageType> values;
  for (const std::string& text : read_string_seq(node)) {
    values.push_back(parse_damage_type(text));
  }
  return values;
}

std::vector<Condition> read_condition_seq(ryml::ConstNodeRef node) {
  std::vector<Condition> values;
  for (const std::string& text : read_string_seq(node)) {
    values.push_back(parse_condition(text));
  }
  return values;
}

void read_senses(ryml::ConstNodeRef root, int& darkvision_feet, int& view_distance_feet) {
  darkvision_feet = 0;
  view_distance_feet = kDefaultViewDistanceFeet;
  if (!yaml_io::has_child(root, "senses")) {
    return;
  }
  const auto senses = root["senses"];
  if (!senses.is_map()) {
    throw Error("senses must be a map");
  }
  darkvision_feet = yaml_io::optional_int(senses, "darkvision", 0);
  view_distance_feet =
      yaml_io::optional_int(senses, "view_distance", kDefaultViewDistanceFeet);
}

void read_skill_bonus(ryml::ConstNodeRef root, const char* skill, int& bonus, bool& proficient) {
  proficient = false;
  if (!yaml_io::has_child(root, "skills")) {
    return;
  }
  const auto skills = root["skills"];
  if (!skills.is_map()) {
    throw Error("skills must be a map");
  }
  if (!yaml_io::has_child(skills, skill)) {
    return;
  }
  bonus = yaml_io::optional_int(skills, skill, 0);
  proficient = true;
}

std::vector<Ability> read_save_proficiencies(ryml::ConstNodeRef node) {
  if (!node.is_map()) {
    throw Error("saving_throws must be a map");
  }
  std::vector<Ability> values;
  for (ryml::ConstNodeRef child : node.children()) {
    values.push_back(parse_ability(yaml_io::as_string(child.key())));
  }
  return values;
}

WeaponAttack read_attack(ryml::ConstNodeRef node) {
  WeaponAttack attack;
  attack.name = yaml_io::require_string(node, "name");
  attack.kind = yaml_io::optional_string(node, "kind", "melee");
  if (yaml_io::has_child(node, "bonus")) {
    const auto child = node["bonus"];
    if (!child.has_val()) {
      throw Error("attack bonus must be a string or integer");
    }
    attack.bonus = yaml_io::parse_signed_bonus(yaml_io::as_string(child.val()), "bonus");
    attack.bonus_set = true;
  }
  if (yaml_io::has_child(node, "ability")) {
    attack.ability = parse_ability(yaml_io::require_string(node, "ability"));
    attack.ability_set = true;
  }
  attack.proficient = yaml_io::optional_bool(node, "proficient", true);
  attack.finesse = yaml_io::optional_bool(node, "finesse", false);
  attack.reach_feet = yaml_io::optional_int(node, "reach", 5);
  attack.range_normal = yaml_io::optional_int(node, "range_normal", 0);
  attack.range_long = yaml_io::optional_int(node, "range_long", 0);
  attack.damage = yaml_io::require_string(node, "damage");
  attack.damage_type = parse_damage_type(yaml_io::require_string(node, "damage_type"));
  if (yaml_io::has_child(node, "on_hit")) {
    const auto rider = node["on_hit"];
    if (!rider.is_map()) {
      throw Error("on_hit must be a map");
    }
    attack.on_hit_save = yaml_io::optional_string(rider, "save");
    attack.on_hit_dc = yaml_io::optional_int(rider, "dc", 0);
    if (yaml_io::has_child(rider, "dc")) {
      yaml_io::require_range(rider, "dc", attack.on_hit_dc, 1, yaml_io::kMaxDc);
    }
    attack.on_hit_condition = yaml_io::optional_string(rider, "condition");
  }
  return attack;
}

bool known_skill_name(const std::string& skill) {
  std::string key = skill;
  for (char& ch : key) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return key == "athletics" || key == "acrobatics" || key == "sleight_of_hand" ||
         key == "sleight of hand" || key == "stealth" || key == "arcana" || key == "history" ||
         key == "investigation" || key == "nature" || key == "religion" ||
         key == "animal_handling" || key == "animal handling" || key == "insight" ||
         key == "medicine" || key == "perception" || key == "survival" || key == "deception" ||
         key == "intimidation" || key == "performance" || key == "persuasion";
}

void require_known_save(ryml::ConstNodeRef node, const char* key, const std::string& save) {
  try {
    (void)parse_ability(save);
  } catch (const std::exception&) {
    const auto child = yaml_io::has_child(node, key) ? node[ryml::to_csubstr(key)] : node;
    yaml_io::fail(child, key, "unknown save: " + save);
  }
}

void require_known_damage_type(ryml::ConstNodeRef node, const char* key,
                               const std::string& damage_type) {
  try {
    (void)parse_damage_type(damage_type);
  } catch (const std::exception&) {
    const auto child = yaml_io::has_child(node, key) ? node[ryml::to_csubstr(key)] : node;
    yaml_io::fail(child, key, "unknown damage_type: " + damage_type);
  }
}

void require_known_skill(ryml::ConstNodeRef node, const char* key, const std::string& skill) {
  if (!known_skill_name(skill)) {
    const auto child = yaml_io::has_child(node, key) ? node[ryml::to_csubstr(key)] : node;
    yaml_io::fail(child, key, "unknown skill: " + skill);
  }
}

void require_known_condition(ryml::ConstNodeRef node, const char* key,
                             const std::string& condition) {
  if (condition.empty()) {
    return;
  }
  try {
    (void)parse_condition(condition);
  } catch (const std::exception&) {
    const auto child = yaml_io::has_child(node, key) ? node[ryml::to_csubstr(key)] : node;
    yaml_io::fail(child, key, "unknown condition: " + condition);
  }
}

std::vector<WeaponAttack> read_attacks(ryml::ConstNodeRef root) {
  std::vector<WeaponAttack> attacks;
  if (!yaml_io::has_child(root, "attacks")) {
    return attacks;
  }
  const auto node = root["attacks"];
  if (!node.is_seq()) {
    throw Error("attacks must be a sequence");
  }
  for (ryml::ConstNodeRef child : node.children()) {
    attacks.push_back(read_attack(child));
  }
  return attacks;
}

Defenses read_defenses(ryml::ConstNodeRef root) {
  Defenses defenses;
  if (yaml_io::has_child(root, "damage_resistances")) {
    defenses.resistances = read_damage_seq(root["damage_resistances"]);
  }
  if (yaml_io::has_child(root, "damage_vulnerabilities")) {
    defenses.vulnerabilities = read_damage_seq(root["damage_vulnerabilities"]);
  }
  if (yaml_io::has_child(root, "damage_immunities")) {
    defenses.immunities = read_damage_seq(root["damage_immunities"]);
  }
  return defenses;
}

Spellcasting read_spellcasting(ryml::ConstNodeRef root) {
  Spellcasting casting;
  if (!yaml_io::has_child(root, "spellcasting")) {
    return casting;
  }
  const auto node = root["spellcasting"];
  if (!node.is_map()) {
    throw Error("spellcasting must be a map");
  }
  casting.present = true;
  casting.ability = parse_ability(yaml_io::require_string(node, "ability"));
  casting.save_dc = yaml_io::optional_int(node, "save_dc", 0);
  casting.attack_bonus = yaml_io::optional_int(node, "attack_bonus", 0);
  if (yaml_io::has_child(node, "slots")) {
    const auto slots = node["slots"];
    if (!slots.is_seq()) {
      throw Error("spell slots must be a sequence");
    }
    casting.slots.push_back(0);
    for (ryml::ConstNodeRef child : slots.children()) {
      if (!child.has_val()) {
        throw Error("spell slot entries must be integers");
      }
      casting.slots.push_back(
          yaml_io::parse_int_text(yaml_io::as_string(child.val()), "slots"));
    }
  }
  if (yaml_io::has_child(node, "spells")) {
    casting.spells = read_string_seq(node["spells"]);
  }
  return casting;
}

Creature creature_from_tree(ryml::ConstNodeRef root) {
  Creature creature;
  creature.schema_version = yaml_io::require_int(root, "schema_version");
  creature.id = yaml_io::require_string(root, "id");
  creature.name = yaml_io::require_string(root, "name");
  creature.size = yaml_io::require_string(root, "size");
  creature.type = yaml_io::require_string(root, "type");
  creature.subtype = yaml_io::optional_string(root, "subtype");
  creature.alignment = yaml_io::require_string(root, "alignment");
  creature.armor_class = yaml_io::require_int(root, "armor_class");
  yaml_io::require_range(root, "armor_class", creature.armor_class, 1, 40);
  creature.armor_note = yaml_io::optional_string(root, "armor_note");
  creature.loot_table = yaml_io::optional_string(root, "loot_table");
  creature.hit_points = yaml_io::require_int(root, "hit_points");
  yaml_io::require_range(root, "hit_points", creature.hit_points, 1, 100000);
  creature.hit_dice = yaml_io::require_string(root, "hit_dice");
  try {
    parse_hit_die_count(creature.hit_dice);
  } catch (const Error& ex) {
    yaml_io::fail(root["hit_dice"], "hit_dice", ex.detail().empty() ? ex.what() : ex.detail());
  }
  const auto speed = yaml_io::require_child(root, "speed");
  creature.speed_walk = yaml_io::require_int(speed, "walk");
  if (creature.speed_walk < 0) {
    yaml_io::fail(speed["walk"], "speed.walk", "speed must be non-negative");
  }
  creature.abilities = read_abilities(yaml_io::require_child(root, "abilities"));
  creature.passive_perception = yaml_io::require_int(root, "passive_perception");
  read_senses(root, creature.darkvision_feet, creature.view_distance_feet);
  read_skill_bonus(root, "perception", creature.perception_bonus,
                   creature.perception_proficient);
  read_skill_bonus(root, "stealth", creature.stealth_bonus, creature.stealth_proficient);
  if (!creature.perception_proficient) {
    creature.perception_bonus = creature.passive_perception - 10;
  }
  if (!creature.stealth_proficient) {
    creature.stealth_bonus = creature.abilities.modifier(Ability::Dexterity);
  }
  creature.challenge = yaml_io::require_string(root, "challenge");
  creature.xp = yaml_io::require_int(root, "xp");
  if (creature.xp < 0) {
    yaml_io::fail(root["xp"], "xp", "xp must be non-negative");
  }
  if (yaml_io::has_child(root, "languages")) {
    creature.languages = read_string_seq(root["languages"]);
  }
  if (yaml_io::has_child(root, "traits")) {
    const auto traits = root["traits"];
    if (!traits.is_seq()) {
      throw Error("traits must be a sequence");
    }
    for (ryml::ConstNodeRef trait : traits.children()) {
      NamedText entry;
      entry.name = yaml_io::require_string(trait, "name");
      entry.text = yaml_io::require_string(trait, "text");
      creature.traits.push_back(std::move(entry));
    }
  }
  if (yaml_io::has_child(root, "actions")) {
    const auto actions = root["actions"];
    if (!actions.is_seq()) {
      throw Error("actions must be a sequence");
    }
    for (ryml::ConstNodeRef action : actions.children()) {
      CreatureAction entry;
      entry.name = yaml_io::require_string(action, "name");
      entry.text = yaml_io::require_string(action, "text");
      entry.attack_bonus = yaml_io::optional_string(action, "attack_bonus");
      entry.damage = yaml_io::optional_string(action, "damage");
      creature.actions.push_back(std::move(entry));
    }
  }
  creature.attacks = read_attacks(root);
  for (const WeaponAttack& attack : creature.attacks) {
    require_content_dice(attack.damage, creature.id, "attack damage");
  }
  for (const CreatureAction& action : creature.actions) {
    if (!action.damage.empty()) {
      require_content_dice(action.damage, creature.id, "action damage");
    }
  }
  creature.defenses = read_defenses(root);
  if (yaml_io::has_child(root, "condition_immunities")) {
    creature.condition_immunities = read_condition_seq(root["condition_immunities"]);
  }
  if (yaml_io::has_child(root, "saving_throws")) {
    creature.save_proficiencies = read_save_proficiencies(root["saving_throws"]);
  }
  if (yaml_io::has_child(root, "legendary_actions")) {
    const auto legendary = root["legendary_actions"];
    if (!legendary.is_map()) {
      throw Error("legendary_actions must be a map");
    }
    creature.legendary.count = yaml_io::optional_int(legendary, "count", 0);
    if (creature.legendary.count < 0 || creature.legendary.count > 5) {
      yaml_io::fail(legendary, "legendary_actions.count",
                    "legendary action count must be between 0 and 5");
    }
    if (yaml_io::has_child(legendary, "options")) {
      const auto options = legendary["options"];
      if (!options.is_seq()) {
        throw Error("legendary_actions.options must be a sequence");
      }
      for (ryml::ConstNodeRef option : options.children()) {
        LegendaryOption entry;
        entry.name = yaml_io::require_string(option, "name");
        entry.text = yaml_io::optional_string(option, "text", entry.name);
        entry.cost = yaml_io::optional_int(option, "cost", 1);
        if (entry.cost < 1 || entry.cost > 3) {
          yaml_io::fail(option, "legendary_actions.cost", "legendary action cost must be 1-3");
        }
        entry.kind = yaml_io::require_string(option, "kind");
        if (entry.kind != "attack" && entry.kind != "move" && entry.kind != "save") {
          yaml_io::fail(option, "legendary_actions.kind",
                        "legendary action kind must be attack, move, or save");
        }
        entry.attack = yaml_io::optional_string(option, "attack");
        entry.feet = yaml_io::optional_int(option, "feet", 0);
        entry.save = yaml_io::optional_string(option, "save");
        entry.dc = yaml_io::optional_int(option, "dc", 0);
        entry.damage = yaml_io::optional_string(option, "damage");
        entry.damage_type = yaml_io::optional_string(option, "damage_type", "necrotic");
        entry.half_on_save = yaml_io::optional_bool(option, "half_on_save", true);
        entry.range_feet = yaml_io::optional_int(option, "range_feet", 30);
        entry.condition = yaml_io::optional_string(option, "condition");
        if (!entry.damage.empty()) {
          require_content_dice(entry.damage, creature.id, "legendary damage");
        }
        if (entry.kind == "attack" && entry.attack.empty()) {
          yaml_io::fail(option, "legendary_actions.attack",
                        "attack legendary actions need an attack name");
        }
        if (entry.kind == "save" && (entry.save.empty() || entry.dc <= 0)) {
          yaml_io::fail(option, "legendary_actions.save",
                        "save legendary actions need a save and DC");
        }
        if (!entry.save.empty()) {
          require_known_save(option, "save", entry.save);
        }
        if (!entry.damage_type.empty()) {
          require_known_damage_type(option, "damage_type", entry.damage_type);
        }
        require_known_condition(option, "condition", entry.condition);
        creature.legendary.options.push_back(std::move(entry));
      }
    }
    if (creature.legendary.count > 0 && creature.legendary.options.empty()) {
      yaml_io::fail(legendary, "legendary_actions.options",
                    "legendary creatures need at least one option");
    }
  }
  creature.legendary_resistance = yaml_io::optional_int(root, "legendary_resistance", 0);
  if (creature.legendary_resistance < 0 || creature.legendary_resistance > 5) {
    const auto field = yaml_io::has_child(root, "legendary_resistance")
                           ? root["legendary_resistance"]
                           : root;
    yaml_io::fail(field, "legendary_resistance",
                  "legendary_resistance must be between 0 and 5");
  }
  creature.model = yaml_io::optional_string(root, "model");
  creature.portrait = yaml_io::optional_string(root, "portrait");
  creature.model_scale_set = yaml_io::has_child(root, "model_scale");
  creature.model_scale = yaml_io::optional_float(root, "model_scale", 1.0f);
  yaml_io::require_finite_positive(root, "model_scale", creature.model_scale);
  creature.model_width_set = yaml_io::has_child(root, "model_width");
  creature.model_width = yaml_io::optional_float(root, "model_width", 1.0f);
  yaml_io::require_finite_positive(root, "model_width", creature.model_width);
  creature.model_tint = yaml_io::optional_string(root, "model_tint");
  creature.model_keep = optional_string_seq(root, "model_keep");
  return creature;
}

Spell spell_from_tree(ryml::ConstNodeRef root) {
  Spell spell;
  spell.schema_version = yaml_io::require_int(root, "schema_version");
  spell.id = yaml_io::require_string(root, "id");
  spell.name = yaml_io::require_string(root, "name");
  spell.level = yaml_io::require_int(root, "level");
  spell.school = yaml_io::require_string(root, "school");
  spell.casting_time = yaml_io::require_string(root, "casting_time");
  spell.range = yaml_io::require_string(root, "range");
  spell.components = yaml_io::require_string(root, "components");
  spell.duration = yaml_io::require_string(root, "duration");
  spell.description = yaml_io::require_string(root, "description");
  spell.damage = yaml_io::optional_string(root, "damage");
  spell.damage_type = yaml_io::optional_string(root, "damage_type");
  spell.resolution = yaml_io::optional_string(root, "resolution");
  spell.attack_kind = yaml_io::optional_string(root, "attack_kind");
  spell.save_ability = yaml_io::optional_string(root, "save_ability");
  spell.half_on_save = yaml_io::optional_bool(root, "half_on_save", false);
  spell.healing = yaml_io::optional_string(root, "healing");
  spell.range_feet = yaml_io::optional_int(root, "range_feet", 0);
  spell.area = yaml_io::optional_string(root, "area");
  spell.area_size_feet = yaml_io::optional_int(root, "area_size_feet", 0);
  spell.missiles = yaml_io::optional_int(root, "missiles", 0);
  spell.ritual = yaml_io::optional_bool(root, "ritual", false);
  spell.concentration = yaml_io::optional_bool(root, "concentration", false);
  spell.ignore_cover = yaml_io::optional_bool(root, "ignore_cover", false);
  spell.max_targets = yaml_io::optional_int(root, "max_targets", 1);
  spell.upcast_missiles = yaml_io::optional_int(root, "upcast_missiles", 0);
  spell.upcast_damage = yaml_io::optional_string(root, "upcast_damage");
  spell.upcast_healing = yaml_io::optional_string(root, "upcast_healing");
  spell.reaction_trigger = yaml_io::optional_string(root, "reaction_trigger");
  if (yaml_io::has_child(root, "vfx")) {
    const auto node = root["vfx"];
    if (!node.is_map()) {
      throw Error("vfx must be a map");
    }
    spell.vfx.present = true;
    spell.vfx.delivery = yaml_io::optional_string(node, "delivery");
    spell.vfx.cast_color = yaml_io::optional_string(node, "cast_color");
    spell.vfx.impact = yaml_io::optional_string(node, "impact");
    spell.vfx.linger = yaml_io::optional_string(node, "linger");
    if (yaml_io::has_child(node, "camera_shake")) {
      spell.vfx.camera_shake = yaml_io::optional_float(node, "camera_shake", 0.0f);
    }
  }
  if (yaml_io::has_child(root, "cantrip_scaling")) {
    const auto scaling = root["cantrip_scaling"];
    if (!scaling.is_map()) {
      throw Error("cantrip_scaling must be a map");
    }
    for (ryml::ConstNodeRef child : scaling.children()) {
      const std::string key = yaml_io::as_string(child.key());
      if (!child.has_val()) {
        throw Error("cantrip_scaling values must be dice strings");
      }
      const std::string dice = yaml_io::as_string(child.val());
      if (key == "5") {
        spell.cantrip_scale_5 = dice;
      } else if (key == "11") {
        spell.cantrip_scale_11 = dice;
      } else if (key == "17") {
        spell.cantrip_scale_17 = dice;
      }
      require_content_dice(dice, spell.id, "cantrip_scaling");
    }
  }
  if (!spell.damage.empty()) {
    require_content_dice(spell.damage, spell.id, "damage");
  }
  if (!spell.healing.empty()) {
    require_content_dice(spell.healing, spell.id, "healing");
  }
  if (!spell.upcast_damage.empty()) {
    require_content_dice(spell.upcast_damage, spell.id, "upcast_damage");
  }
  if (!spell.upcast_healing.empty()) {
    require_content_dice(spell.upcast_healing, spell.id, "upcast_healing");
  }
  if (!spell.concentration) {
    const std::string duration = spell.duration;
    std::string lower = duration;
    for (char& ch : lower) {
      ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    if (lower.find("concentration") != std::string::npos) {
      spell.concentration = true;
    }
  }
  validate_spell_vfx(spell);
  return spell;
}

ClassDef class_from_tree(ryml::ConstNodeRef root) {
  ClassDef class_def;
  class_def.schema_version = yaml_io::require_int(root, "schema_version");
  class_def.id = yaml_io::require_string(root, "id");
  class_def.name = yaml_io::require_string(root, "name");
  class_def.hit_die = yaml_io::require_int(root, "hit_die");
  class_def.spellcasting = yaml_io::optional_string(root, "spellcasting", "none");
  if (yaml_io::has_child(root, "slots_by_level")) {
    const auto table = root["slots_by_level"];
    if (!table.is_seq()) {
      throw Error("slots_by_level must be a sequence");
    }
    for (ryml::ConstNodeRef row : table.children()) {
      if (!row.is_seq()) {
        throw Error("slots_by_level rows must be sequences");
      }
      std::vector<int> slots;
      slots.push_back(0);
      for (ryml::ConstNodeRef cell : row.children()) {
        if (!cell.has_val()) {
          throw Error("slot counts must be integers");
        }
        slots.push_back(yaml_io::parse_int_text(yaml_io::as_string(cell.val()), "slots"));
      }
      class_def.slots_by_level.push_back(std::move(slots));
    }
  }
  class_def.features_by_level = read_level_map(root, "features_by_level");
  class_def.spellcasting_ability = yaml_io::optional_string(root, "spellcasting_ability");
  class_def.spell_prepare = yaml_io::optional_string(root, "spell_prepare");
  class_def.saving_throws = optional_ability_seq(root, "saving_throws");
  class_def.armor_proficiencies = optional_string_seq(root, "armor_proficiencies");
  class_def.weapon_proficiencies = optional_string_seq(root, "weapon_proficiencies");
  class_def.tool_proficiencies = optional_string_seq(root, "tool_proficiencies");
  class_def.skill_choices = optional_string_seq(root, "skill_choices");
  class_def.skill_choice_count = yaml_io::optional_int(root, "skill_choice_count", 0);
  class_def.expertise_count = yaml_io::optional_int(root, "expertise_count", 0);
  class_def.subclass_level = yaml_io::optional_int(root, "subclass_level", 0);
  class_def.subclasses = optional_string_seq(root, "subclasses");
  class_def.fighting_styles = optional_string_seq(root, "fighting_styles");
  class_def.asi_levels = optional_int_seq(root, "asi_levels");
  class_def.cantrips_known = optional_int_seq(root, "cantrips_known");
  class_def.spellbook_spells = optional_int_seq(root, "spellbook_spells");
  class_def.spells_prepared_formula = yaml_io::optional_string(root, "spells_prepared_formula");
  class_def.sneak_attack = optional_int_seq(root, "sneak_attack");
  class_def.domain_spells = read_level_map(root, "domain_spells");
  class_def.spell_list = read_level_map(root, "spell_list");
  if (yaml_io::has_child(root, "starting_equipment")) {
    const auto packs = root["starting_equipment"];
    if (!packs.is_seq()) {
      throw Error("starting_equipment must be a sequence");
    }
    for (ryml::ConstNodeRef pack : packs.children()) {
      EquipmentBundle bundle;
      bundle.choose = yaml_io::optional_int(pack, "choose", 1);
      if (yaml_io::has_child(pack, "options")) {
        const auto options = pack["options"];
        if (!options.is_seq()) {
          throw Error("equipment options must be a sequence");
        }
        for (ryml::ConstNodeRef option : options.children()) {
          bundle.options.push_back(read_string_seq(option));
        }
      }
      class_def.starting_equipment.push_back(std::move(bundle));
    }
  }
  class_def.model = yaml_io::optional_string(root, "model");
  class_def.model_tint = yaml_io::optional_string(root, "model_tint");
  class_def.model_keep = optional_string_seq(root, "model_keep");
  return class_def;
}

SubraceDef subrace_from_tree(ryml::ConstNodeRef node) {
  SubraceDef subrace;
  subrace.id = yaml_io::require_string(node, "id");
  subrace.name = yaml_io::require_string(node, "name");
  if (yaml_io::has_child(node, "ability_bonuses")) {
    subrace.ability_bonuses = read_bonus_map(node["ability_bonuses"]);
  } else {
    subrace.ability_bonuses = read_bonus_map(ryml::ConstNodeRef{});
  }
  subrace.traits = optional_string_seq(node, "traits");
  subrace.weapon_proficiencies = optional_string_seq(node, "weapon_proficiencies");
  subrace.armor_proficiencies = optional_string_seq(node, "armor_proficiencies");
  subrace.hp_per_level = yaml_io::optional_int(node, "hp_per_level", 0);
  subrace.extra_languages = yaml_io::optional_int(node, "extra_languages", 0);
  subrace.cantrip_ability = yaml_io::optional_string(node, "cantrip_ability");
  return subrace;
}

RaceDef race_from_tree(ryml::ConstNodeRef root) {
  RaceDef race;
  race.schema_version = yaml_io::require_int(root, "schema_version");
  race.id = yaml_io::require_string(root, "id");
  race.name = yaml_io::require_string(root, "name");
  race.size = yaml_io::require_string(root, "size");
  race.speed = yaml_io::require_int(root, "speed");
  race.darkvision_feet = yaml_io::optional_int(root, "darkvision", 0);
  race.languages = optional_string_seq(root, "languages");
  if (yaml_io::has_child(root, "ability_bonuses")) {
    race.ability_bonuses = read_bonus_map(root["ability_bonuses"]);
  } else {
    race.ability_bonuses = read_bonus_map(ryml::ConstNodeRef{});
  }
  race.traits = optional_string_seq(root, "traits");
  race.weapon_proficiencies = optional_string_seq(root, "weapon_proficiencies");
  race.armor_proficiencies = optional_string_seq(root, "armor_proficiencies");
  race.tool_proficiencies = optional_string_seq(root, "tool_proficiencies");
  race.tool_choices = optional_string_seq(root, "tool_choices");
  race.tool_choice_count = yaml_io::optional_int(root, "tool_choice_count", 0);
  race.skill_proficiencies = optional_string_seq(root, "skill_proficiencies");
  race.skill_choice_count = yaml_io::optional_int(root, "skill_choice_count", 0);
  race.extra_languages = yaml_io::optional_int(root, "extra_languages", 0);
  race.flexible_ability_count = yaml_io::optional_int(root, "flexible_ability_count", 0);
  race.flexible_ability_bonus = yaml_io::optional_int(root, "flexible_ability_bonus", 0);
  race.hp_per_level = yaml_io::optional_int(root, "hp_per_level", 0);
  race.model = yaml_io::optional_string(root, "model");
  race.model_scale = yaml_io::optional_float(root, "model_scale", 1.0f);
  yaml_io::require_finite_positive(root, "model_scale", race.model_scale);
  race.model_width = yaml_io::optional_float(root, "model_width", 1.0f);
  yaml_io::require_finite_positive(root, "model_width", race.model_width);
  race.model_tint = yaml_io::optional_string(root, "model_tint");
  if (yaml_io::has_child(root, "subraces")) {
    const auto node = root["subraces"];
    if (!node.is_seq()) {
      throw Error("subraces must be a sequence");
    }
    for (ryml::ConstNodeRef child : node.children()) {
      race.subraces.push_back(subrace_from_tree(child));
    }
  }
  return race;
}

BackgroundDef background_from_tree(ryml::ConstNodeRef root) {
  BackgroundDef background;
  background.schema_version = yaml_io::require_int(root, "schema_version");
  background.id = yaml_io::require_string(root, "id");
  background.name = yaml_io::require_string(root, "name");
  background.skills = optional_string_seq(root, "skills");
  background.languages = yaml_io::optional_int(root, "languages", 0);
  background.tools = optional_string_seq(root, "tools");
  background.equipment = optional_string_seq(root, "equipment");
  background.feature = yaml_io::require_string(root, "feature");
  return background;
}

Character character_from_tree(ryml::ConstNodeRef root) {
  Character character;
  character.schema_version = yaml_io::require_int(root, "schema_version");
  character.id = yaml_io::require_string(root, "id");
  character.name = yaml_io::require_string(root, "name");
  character.race = yaml_io::optional_string(root, "race", "human");
  character.class_name = yaml_io::require_string(root, "class");
  character.model = yaml_io::optional_string(root, "model");
  character.portrait = yaml_io::optional_string(root, "portrait");
  character.subclass = yaml_io::optional_string(root, "subclass");
  character.level = yaml_io::require_int(root, "level");
  yaml_io::require_range(root, "level", character.level, 1, 20);
  character.size = yaml_io::optional_string(root, "size", "Medium");
  character.alignment = yaml_io::optional_string(root, "alignment");
  character.armor_class = yaml_io::require_int(root, "armor_class");
  yaml_io::require_range(root, "armor_class", character.armor_class, 1, 40);
  character.armor_note = yaml_io::optional_string(root, "armor_note");
  character.equipment = optional_string_seq(root, "equipment");
  if (yaml_io::has_child(root, "gold")) {
    const auto gold = root["gold"];
    if (!gold.is_map()) {
      throw Error("character gold must be a map of gp/sp/cp");
    }
    const int gp = yaml_io::optional_int(gold, "gp", 0);
    const int sp = yaml_io::optional_int(gold, "sp", 0);
    const int cp = yaml_io::optional_int(gold, "cp", 0);
    if (gp < 0 || sp < 0 || cp < 0) {
      throw Error("character gold amounts must be >= 0");
    }
    character.copper = gp * 100 + sp * 10 + cp;
  }
  character.xp = yaml_io::optional_int(root, "xp", 0);
  if (character.xp < 0) {
    throw Error("character xp must be >= 0");
  }
  character.armor_proficiencies = optional_string_seq(root, "armor_proficiencies");
  character.weapon_proficiencies = optional_string_seq(root, "weapon_proficiencies");
  character.fighting_style = yaml_io::optional_string(root, "fighting_style");
  if (yaml_io::has_child(root, "equipped")) {
    const auto equipped = root["equipped"];
    character.equipped_main_hand = yaml_io::optional_string(equipped, "main_hand");
    character.equipped_off_hand = yaml_io::optional_string(equipped, "off_hand");
    character.equipped_armor = yaml_io::optional_string(equipped, "armor");
  }
  character.hit_points = yaml_io::require_int(root, "hit_points");
  yaml_io::require_range(root, "hit_points", character.hit_points, 1, 100000);
  character.hit_dice = yaml_io::require_string(root, "hit_dice");
  try {
    parse_hit_die_count(character.hit_dice);
  } catch (const Error& ex) {
    yaml_io::fail(root["hit_dice"], "hit_dice", ex.detail().empty() ? ex.what() : ex.detail());
  }
  parse_hit_die_count(character.hit_dice);
  const auto speed = yaml_io::require_child(root, "speed");
  character.speed_walk = yaml_io::require_int(speed, "walk");
  if (character.speed_walk < 0) {
    yaml_io::fail(speed["walk"], "speed.walk", "speed must be non-negative");
  }
  character.abilities = read_abilities(yaml_io::require_child(root, "abilities"));
  character.attacks = read_attacks(root);
  for (const WeaponAttack& attack : character.attacks) {
    require_content_dice(attack.damage, character.id, "attack damage");
  }
  character.defenses = read_defenses(root);
  if (yaml_io::has_child(root, "saving_throws")) {
    character.save_proficiencies = read_save_proficiencies(root["saving_throws"]);
  }
  character.spellcasting = read_spellcasting(root);
  if (yaml_io::has_child(root, "features")) {
    character.features = read_string_seq(root["features"]);
  }
  read_senses(root, character.darkvision_feet, character.view_distance_feet);
  read_skill_bonus(root, "perception", character.perception_bonus,
                   character.perception_proficient);
  read_skill_bonus(root, "stealth", character.stealth_bonus, character.stealth_proficient);
  character.skills = optional_string_seq(root, "skill_proficiencies");
  if (yaml_io::has_child(root, "skills") && root["skills"].is_map()) {
    for (ryml::ConstNodeRef skill : root["skills"].children()) {
      const std::string name = yaml_io::as_string(skill.key());
      if (std::find(character.skills.begin(), character.skills.end(), name) ==
          character.skills.end()) {
        character.skills.push_back(name);
      }
    }
  }
  if (!character.perception_proficient) {
    character.perception_bonus = character.abilities.modifier(Ability::Wisdom);
  }
  if (!character.stealth_proficient) {
    character.stealth_bonus = character.abilities.modifier(Ability::Dexterity);
  }
  character.passive_perception = yaml_io::optional_int(root, "passive_perception", 0);
  if (character.passive_perception <= 0) {
    character.passive_perception = 10 + character.perception_bonus;
  }
  return character;
}

LightDef light_from_tree(ryml::ConstNodeRef root) {
  LightDef light;
  light.schema_version = yaml_io::require_int(root, "schema_version");
  light.id = yaml_io::require_string(root, "id");
  light.name = yaml_io::require_string(root, "name");
  light.kind = yaml_io::optional_string(root, "kind", light.id);
  light.bright_feet = yaml_io::require_int(root, "bright_feet");
  light.dim_feet = yaml_io::require_int(root, "dim_feet");
  return light;
}

std::vector<std::pair<int, int>> read_cell_seq(ryml::ConstNodeRef node) {
  if (!node.is_seq()) {
    throw Error("cell list must be a sequence");
  }
  std::vector<std::pair<int, int>> cells;
  for (ryml::ConstNodeRef child : node.children()) {
    if (!child.is_seq()) {
      throw Error("cell entries must be [x, y]");
    }
    std::vector<int> coords;
    for (ryml::ConstNodeRef coord : child.children()) {
      if (!coord.has_val()) {
        throw Error("cell coordinates must be integers");
      }
      coords.push_back(yaml_io::parse_int_text(yaml_io::as_string(coord.val()), "cell"));
    }
    if (coords.size() != 2) {
      throw Error("cell entries must be [x, y]");
    }
    cells.push_back({coords[0], coords[1]});
  }
  return cells;
}

std::vector<EncounterSpawn> read_spawns(ryml::ConstNodeRef node) {
  if (!node.is_seq()) {
    throw Error("spawns must be a sequence");
  }
  std::vector<EncounterSpawn> spawns;
  for (ryml::ConstNodeRef child : node.children()) {
    EncounterSpawn spawn;
    spawn.file = yaml_io::require_string(child, "file");
    spawn.instance_id = yaml_io::optional_string(child, "id");
    spawn.x = yaml_io::require_int(child, "x");
    spawn.y = yaml_io::require_int(child, "y");
    spawns.push_back(std::move(spawn));
  }
  return spawns;
}

EncounterDef encounter_from_tree(ryml::ConstNodeRef root) {
  EncounterDef encounter;
  encounter.schema_version = yaml_io::require_int(root, "schema_version");
  encounter.id = yaml_io::require_string(root, "id");
  encounter.name = yaml_io::require_string(root, "name");
  encounter.region = yaml_io::optional_string(root, "region");
  if (yaml_io::has_child(root, "sub_areas")) {
    const auto sa_seq = root["sub_areas"];
    if (!sa_seq.is_seq()) {
      yaml_io::fail(sa_seq, "sub_areas", "sub_areas must be a sequence");
    }
    for (ryml::ConstNodeRef child : sa_seq.children()) {
      if (!child.is_map()) {
        yaml_io::fail(child, "sub_areas", "each sub_area must be a map");
      }
      SubAreaDef sa;
      sa.id = yaml_io::require_string(child, "id");
      sa.name = yaml_io::require_string(child, "name");
      sa.min_x = yaml_io::optional_float(child, "min_x", 0.0f);
      sa.min_z = yaml_io::optional_float(child, "min_z", 0.0f);
      sa.max_x = yaml_io::optional_float(child, "max_x", 0.0f);
      sa.max_z = yaml_io::optional_float(child, "max_z", 0.0f);
      if (sa.max_x < sa.min_x) std::swap(sa.min_x, sa.max_x);
      if (sa.max_z < sa.min_z) std::swap(sa.min_z, sa.max_z);
      sa.interior = yaml_io::optional_bool(child, "interior", false);
      sa.roof_group = yaml_io::optional_string(child, "roof_group", sa.interior ? sa.id : "");
      sa.ambient = yaml_io::optional_string(child, "ambient");
      encounter.sub_areas.push_back(std::move(sa));
    }
  }
  const auto map = yaml_io::require_child(root, "map");
  encounter.map_scene = yaml_io::optional_string(map, "scene");
  encounter.width = yaml_io::require_int(map, "width");
  encounter.height = yaml_io::require_int(map, "height");
  if (encounter.width <= 0 || encounter.height <= 0) {
    yaml_io::fail(map, "map", "map width and height must be positive");
  }
  if (encounter.width > yaml_io::kMaxMapDimension || encounter.height > yaml_io::kMaxMapDimension) {
    yaml_io::fail(map, "map", "map width and height must be at most " +
                                  std::to_string(yaml_io::kMaxMapDimension));
  }
  if (yaml_io::has_child(map, "ambient")) {
    encounter.ambient = parse_ambient_light(yaml_io::require_string(map, "ambient"));
  } else if (yaml_io::has_child(root, "ambient")) {
    encounter.ambient = parse_ambient_light(yaml_io::require_string(root, "ambient"));
  }
  encounter.join_radius_feet = yaml_io::optional_int(root, "join_radius_feet", -1);
  if (yaml_io::has_child(map, "join_radius_feet")) {
    encounter.join_radius_feet = yaml_io::optional_int(map, "join_radius_feet", -1);
  }
  if (encounter.join_radius_feet < -1) {
    throw Error("join_radius_feet must be non-negative");
  }
  encounter.notice_radius_feet = yaml_io::optional_int(root, "notice_radius_feet", -1);
  if (yaml_io::has_child(map, "notice_radius_feet")) {
    encounter.notice_radius_feet = yaml_io::optional_int(map, "notice_radius_feet", -1);
  }
  if (encounter.notice_radius_feet < -1) {
    throw Error("notice_radius_feet must be non-negative");
  }
  if (yaml_io::has_child(map, "difficult")) {
    encounter.difficult = read_cell_seq(map["difficult"]);
  }
  if (yaml_io::has_child(map, "blocked")) {
    encounter.blocked = read_cell_seq(map["blocked"]);
  }
  if (yaml_io::has_child(map, "elevation")) {
    const auto elev_seq = map["elevation"];
    if (!elev_seq.is_seq()) {
      yaml_io::fail(elev_seq, "map.elevation", "elevation must be a sequence");
    }
    for (ryml::ConstNodeRef cell : elev_seq.children()) {
      if (!cell.is_seq() || cell.num_children() != 3) {
        yaml_io::fail(cell, "map.elevation", "each elevation entry must be [x, y, feet]");
      }
      EncounterDef::ElevationCell ec;
      ec.x = yaml_io::parse_int_text(yaml_io::as_string(cell[0].val()), "elevation.x");
      ec.y = yaml_io::parse_int_text(yaml_io::as_string(cell[1].val()), "elevation.y");
      ec.feet = yaml_io::parse_int_text(yaml_io::as_string(cell[2].val()), "elevation.feet");
      if (ec.x < 0 || ec.y < 0 || ec.x >= encounter.width || ec.y >= encounter.height) {
        yaml_io::fail(cell, "map.elevation", "elevation cell is outside the map");
      }
      encounter.elevation.push_back(ec);
    }
  }
  if (yaml_io::has_child(map, "surfaces")) {
    const auto surf_seq = map["surfaces"];
    if (!surf_seq.is_seq()) {
      yaml_io::fail(surf_seq, "map.surfaces", "surfaces must be a sequence");
    }
    for (ryml::ConstNodeRef child : surf_seq.children()) {
      if (!child.is_map()) {
        yaml_io::fail(child, "map.surfaces", "each surface entry must be a map");
      }
      EncounterDef::InitialSurface s;
      s.id = yaml_io::require_string(child, "id");
      s.duration_rounds = yaml_io::optional_int(child, "duration", 0);
      s.save_dc = yaml_io::optional_int(child, "save_dc", 0);
      if (yaml_io::has_child(child, "cells")) {
        s.cells = read_cell_seq(child["cells"]);
      }
      encounter.surfaces.push_back(std::move(s));
    }
  }
  if (yaml_io::has_child(root, "party")) {
    encounter.party = read_spawns(root["party"]);
  } else if (yaml_io::has_child(root, "spawn_points")) {
    encounter.party = read_spawns(root["spawn_points"]);
  } else {
    throw Error("encounter needs party or spawn_points");
  }
  if (yaml_io::has_child(root, "enemies")) {
    encounter.enemies = read_spawns(root["enemies"]);
  } else if (yaml_io::has_child(root, "monsters")) {
    encounter.enemies = read_spawns(root["monsters"]);
  } else {
    throw Error("encounter needs enemies or monsters");
  }
  auto in_bounds = [&](ryml::ConstNodeRef node, int x, int y, const char* what) {
    if (x < 0 || y < 0 || x >= encounter.width || y >= encounter.height) {
      yaml_io::fail(node, what, std::string(what) + " is outside the map");
    }
  };
  if (yaml_io::has_child(map, "blocked")) {
    for (ryml::ConstNodeRef cell : map["blocked"].children()) {
      const int x = yaml_io::parse_int_text(yaml_io::as_string(cell[0].val()), "cell");
      const int y = yaml_io::parse_int_text(yaml_io::as_string(cell[1].val()), "cell");
      in_bounds(cell, x, y, "blocked cell");
    }
  }
  if (yaml_io::has_child(map, "difficult")) {
    for (ryml::ConstNodeRef cell : map["difficult"].children()) {
      const int x = yaml_io::parse_int_text(yaml_io::as_string(cell[0].val()), "cell");
      const int y = yaml_io::parse_int_text(yaml_io::as_string(cell[1].val()), "cell");
      in_bounds(cell, x, y, "difficult cell");
    }
  }
  auto check_spawn_seq = [&](ryml::ConstNodeRef seq, const char* what) {
    if (!seq.readable() || !seq.is_seq()) {
      return;
    }
    for (ryml::ConstNodeRef child : seq.children()) {
      const int x = yaml_io::require_int(child, "x");
      const int y = yaml_io::require_int(child, "y");
      if (x < 0 || y < 0 || x >= encounter.width || y >= encounter.height) {
        yaml_io::fail(child["x"], what, std::string(what) + " is outside the map");
      }
    }
  };
  if (yaml_io::has_child(root, "party")) {
    check_spawn_seq(root["party"], "party spawn");
  } else if (yaml_io::has_child(root, "spawn_points")) {
    check_spawn_seq(root["spawn_points"], "party spawn");
  }
  if (yaml_io::has_child(root, "enemies")) {
    check_spawn_seq(root["enemies"], "enemy spawn");
  } else if (yaml_io::has_child(root, "monsters")) {
    check_spawn_seq(root["monsters"], "enemy spawn");
  }
  if (yaml_io::has_child(root, "lights")) {
    const auto lights = root["lights"];
    if (!lights.is_seq()) {
      throw Error("lights must be a sequence");
    }
    for (ryml::ConstNodeRef child : lights.children()) {
      EncounterLight light;
      light.id = yaml_io::optional_string(child, "id");
      light.kind = yaml_io::optional_string(child, "kind", "torch");
      light.file = yaml_io::optional_string(child, "file");
      light.x = yaml_io::require_int(child, "x");
      light.y = yaml_io::require_int(child, "y");
      light.bright_feet = yaml_io::optional_int(child, "bright_feet", 0);
      light.dim_feet = yaml_io::optional_int(child, "dim_feet", 0);
      in_bounds(child, light.x, light.y, "light");
      if (light.bright_feet < 0 || light.dim_feet < 0) {
        throw Error("light ranges must be non-negative");
      }
      encounter.lights.push_back(std::move(light));
    }
  }
  if (yaml_io::has_child(root, "triggers")) {
    const auto triggers = root["triggers"];
    if (!triggers.is_seq()) {
      throw Error("triggers must be a sequence");
    }
    for (ryml::ConstNodeRef child : triggers.children()) {
      EncounterTrigger trigger;
      trigger.id = yaml_io::optional_string(child, "id");
      trigger.kind = yaml_io::require_string(child, "kind");
      if (trigger.kind != "notice" && trigger.kind != "region" && trigger.kind != "attack") {
        throw Error("unknown trigger kind: " + trigger.kind);
      }
      trigger.x = yaml_io::optional_int(child, "x", 0);
      trigger.y = yaml_io::optional_int(child, "y", 0);
      trigger.width = yaml_io::optional_int(child, "width", 0);
      trigger.height = yaml_io::optional_int(child, "height", 0);
      trigger.radius_feet = yaml_io::optional_int(child, "radius_feet", 0);
      if (trigger.radius_feet < 0) {
        throw Error("trigger radius_feet must be non-negative");
      }
      if (trigger.kind == "region") {
        if (trigger.width <= 0 || trigger.height <= 0) {
          throw Error("region trigger needs positive width and height");
        }
        in_bounds(child, trigger.x, trigger.y, "region trigger");
        in_bounds(child, trigger.x + trigger.width - 1, trigger.y + trigger.height - 1,
                  "region trigger");
      }
      encounter.triggers.push_back(std::move(trigger));
    }
  }
  if (yaml_io::has_child(root, "containers")) {
    const auto containers = root["containers"];
    if (!containers.is_seq()) {
      throw Error("containers must be a sequence");
    }
    for (ryml::ConstNodeRef child : containers.children()) {
      EncounterContainer container;
      container.id = yaml_io::require_string(child, "id");
      container.name = yaml_io::optional_string(child, "name", container.id);
      container.loot_table = yaml_io::require_string(child, "loot_table");
      container.scene_node = yaml_io::optional_string(child, "scene_node");
      container.x = yaml_io::require_int(child, "x");
      container.y = yaml_io::require_int(child, "y");
      container.throwable = yaml_io::optional_bool(child, "throwable", false);
      container.item = yaml_io::optional_string(child, "item");
      in_bounds(child, container.x, container.y, "container");
      encounter.containers.push_back(std::move(container));
    }
  }
  if (yaml_io::has_child(root, "npcs")) {
    const auto npcs = root["npcs"];
    if (!npcs.is_seq()) {
      throw Error("npcs must be a sequence");
    }
    for (ryml::ConstNodeRef child : npcs.children()) {
      EncounterNpc npc;
      npc.file = yaml_io::require_string(child, "file");
      npc.instance_id = yaml_io::optional_string(child, "id");
      npc.x = yaml_io::require_int(child, "x");
      npc.y = yaml_io::require_int(child, "y");
      if (npc.x < 0 || npc.y < 0 || npc.x >= encounter.width || npc.y >= encounter.height) {
        yaml_io::fail(child["x"], "npc spawn", "npc spawn is outside the map");
      }
      encounter.npcs.push_back(std::move(npc));
    }
  }
  if (yaml_io::has_child(root, "doors")) {
    const auto doors = root["doors"];
    if (!doors.is_seq()) {
      throw Error("doors must be a sequence");
    }
    std::unordered_set<std::string> door_ids;
    for (ryml::ConstNodeRef child : doors.children()) {
      EncounterDoor door;
      door.id = yaml_io::require_string(child, "id");
      if (!door_ids.insert(door.id).second) {
        yaml_io::fail(child["id"], "doors.id", "duplicate door id: " + door.id);
      }
      door.name = yaml_io::optional_string(child, "name", door.id);
      door.closed = yaml_io::optional_bool(child, "closed", true);
      door.locked = yaml_io::optional_bool(child, "locked", false);
      if (!yaml_io::has_child(child, "cells")) {
        yaml_io::fail(child, "doors.cells", "door needs cells");
      }
      door.cells = read_cell_seq(child["cells"]);
      if (door.cells.empty()) {
        yaml_io::fail(child, "doors.cells", "door needs at least one cell");
      }
      for (const auto& cell : door.cells) {
        in_bounds(child, cell.first, cell.second, "door cell");
      }
      if (!yaml_io::has_child(child, "area")) {
        yaml_io::fail(child, "doors.area", "door needs an area cell list");
      }
      door.area = read_cell_seq(child["area"]);
      if (door.area.empty()) {
        yaml_io::fail(child, "doors.area", "door needs at least one area cell");
      }
      for (const auto& cell : door.area) {
        in_bounds(child, cell.first, cell.second, "door area cell");
      }
      if (yaml_io::has_child(child, "on_open")) {
        const auto effects = child["on_open"];
        if (!effects.is_seq()) {
          yaml_io::fail(child, "doors.on_open", "on_open must be a sequence");
        }
        for (ryml::ConstNodeRef effect_node : effects.children()) {
          DoorOpenEffect effect;
          effect.type = yaml_io::require_string(effect_node, "type");
          effect.key = yaml_io::optional_string(effect_node, "key");
          effect.value = yaml_io::optional_string(effect_node, "value");
          const std::string type = effect.type;
          if (type != "set_flag" && type != "start_dialogue" && type != "start_combat" &&
              type != "start_encounter" && type != "set_hostile") {
            yaml_io::fail(effect_node, "doors.on_open.type",
                          "unknown on_door_open effect type: " + effect.type);
          }
          if ((type == "set_flag" || type == "start_dialogue" || type == "start_encounter" ||
               type == "set_hostile") &&
              effect.key.empty()) {
            yaml_io::fail(effect_node, "doors.on_open.key", type + " needs a key");
          }
          door.on_open.push_back(std::move(effect));
        }
      }
      encounter.doors.push_back(std::move(door));
    }
  }
  if (yaml_io::has_child(root, "traps")) {
    const auto traps = root["traps"];
    if (!traps.is_seq()) {
      throw Error("traps must be a sequence");
    }
    std::unordered_set<std::string> trap_ids;
    for (ryml::ConstNodeRef child : traps.children()) {
      EncounterTrap trap;
      trap.id = yaml_io::require_string(child, "id");
      if (!trap_ids.insert(trap.id).second) {
        yaml_io::fail(child["id"], "traps.id", "duplicate trap id: " + trap.id);
      }
      trap.name = yaml_io::optional_string(child, "name", trap.id);
      trap.kind = yaml_io::optional_string(child, "kind", "generic");
      if (!yaml_io::has_child(child, "cells")) {
        yaml_io::fail(child, "traps.cells", "trap needs cells");
      }
      trap.cells = read_cell_seq(child["cells"]);
      if (trap.cells.empty()) {
        yaml_io::fail(child, "traps.cells", "trap needs at least one cell");
      }
      for (const auto& cell : trap.cells) {
        in_bounds(child, cell.first, cell.second, "trap cell");
      }
      trap.detect_skill = yaml_io::optional_string(child, "detect_skill", "perception");
      require_known_skill(child, "detect_skill", trap.detect_skill);
      trap.detect_dc = yaml_io::optional_int(child, "detect_dc", 15);
      yaml_io::require_range(child, "detect_dc", trap.detect_dc, 1, yaml_io::kMaxDc);
      trap.disarm_skill = yaml_io::optional_string(child, "disarm_skill", "investigation");
      require_known_skill(child, "disarm_skill", trap.disarm_skill);
      trap.disarm_dc = yaml_io::optional_int(child, "disarm_dc", 15);
      yaml_io::require_range(child, "disarm_dc", trap.disarm_dc, 1, yaml_io::kMaxDc);
      trap.save = yaml_io::optional_string(child, "save", "dex");
      require_known_save(child, "save", trap.save);
      trap.save_dc = yaml_io::optional_int(child, "save_dc", 12);
      yaml_io::require_range(child, "save_dc", trap.save_dc, 1, yaml_io::kMaxDc);
      trap.damage = yaml_io::optional_string(child, "damage");
      trap.damage_type = yaml_io::optional_string(child, "damage_type", "piercing");
      require_known_damage_type(child, "damage_type", trap.damage_type);
      trap.half_on_save = yaml_io::optional_bool(child, "half_on_save", false);
      trap.condition_on_fail = yaml_io::optional_string(child, "condition_on_fail");
      require_known_condition(child, "condition_on_fail", trap.condition_on_fail);
      trap.scene_node = yaml_io::optional_string(child, "scene_node");
      if (!trap.damage.empty()) {
        require_content_dice(trap.damage, trap.id, "trap damage");
      }
      encounter.traps.push_back(std::move(trap));
    }
  }
  if (yaml_io::has_child(root, "lair")) {
    const auto lair = root["lair"];
    if (!lair.is_map()) {
      throw Error("lair must be a map");
    }
    encounter.lair.creature = yaml_io::require_string(lair, "creature");
    if (!yaml_io::has_child(lair, "actions")) {
      yaml_io::fail(lair, "lair.actions", "lair needs actions");
    }
    const auto actions = lair["actions"];
    if (!actions.is_seq() || actions.num_children() == 0) {
      yaml_io::fail(lair, "lair.actions", "lair needs at least one action");
    }
    std::unordered_set<std::string> lair_ids;
    for (ryml::ConstNodeRef child : actions.children()) {
      LairAction action;
      action.id = yaml_io::require_string(child, "id");
      if (!lair_ids.insert(action.id).second) {
        yaml_io::fail(child["id"], "lair.id", "duplicate lair action id: " + action.id);
      }
      action.name = yaml_io::optional_string(child, "name", action.id);
      action.text = yaml_io::optional_string(child, "text", action.name);
      action.save = yaml_io::optional_string(child, "save", "dex");
      require_known_save(child, "save", action.save);
      action.dc = yaml_io::optional_int(child, "dc", 13);
      yaml_io::require_range(child, "dc", action.dc, 1, yaml_io::kMaxDc);
      action.damage = yaml_io::optional_string(child, "damage");
      action.damage_type = yaml_io::optional_string(child, "damage_type", "necrotic");
      require_known_damage_type(child, "damage_type", action.damage_type);
      action.half_on_save = yaml_io::optional_bool(child, "half_on_save", true);
      action.condition = yaml_io::optional_string(child, "condition");
      require_known_condition(child, "condition", action.condition);
      if (!action.damage.empty()) {
        require_content_dice(action.damage, action.id, "lair damage");
      }
      encounter.lair.actions.push_back(std::move(action));
    }
  }
  if (yaml_io::has_child(root, "procedural")) {
    const auto proc = root["procedural"];
    if (!proc.is_map()) {
      yaml_io::fail(proc, "procedural", "procedural must be a map");
    }
    encounter.procedural.enabled = true;
    encounter.procedural.generator = yaml_io::require_string(proc, "generator");
    if (encounter.procedural.generator != "bsp") {
      yaml_io::fail(proc["generator"], "procedural.generator",
                    "unknown procedural generator: " + encounter.procedural.generator);
    }
    encounter.procedural.size = yaml_io::optional_int(proc, "size", 0);
    encounter.procedural.width = yaml_io::optional_int(proc, "width", encounter.procedural.size);
    encounter.procedural.height = yaml_io::optional_int(proc, "height", encounter.procedural.size);
    encounter.procedural.room_count = yaml_io::optional_int(proc, "room_count", 6);
    encounter.procedural.min_room_size = yaml_io::optional_int(proc, "min_room_size", 5);
    encounter.procedural.max_room_size = yaml_io::optional_int(proc, "max_room_size", 11);
    encounter.procedural.padding = yaml_io::optional_int(proc, "padding", 2);
    encounter.procedural.corridor_width = yaml_io::optional_int(proc, "corridor_width", 2);
    encounter.procedural.extra_loops = yaml_io::optional_int(proc, "extra_loops", 2);
    encounter.procedural.seed = yaml_io::optional_string(proc, "seed", "auto");
    encounter.procedural.xp_budget = yaml_io::optional_int(proc, "xp_budget", 400);
    yaml_io::require_range(proc, "room_count", encounter.procedural.room_count, 3, 16);
    yaml_io::require_range(proc, "min_room_size", encounter.procedural.min_room_size, 4, 32);
    yaml_io::require_range(proc, "max_room_size", encounter.procedural.max_room_size,
                           encounter.procedural.min_room_size, 48);
    yaml_io::require_range(proc, "padding", encounter.procedural.padding, 1, 4);
    yaml_io::require_range(proc, "corridor_width", encounter.procedural.corridor_width, 1, 3);
    yaml_io::require_range(proc, "extra_loops", encounter.procedural.extra_loops, 0, 8);
    if (encounter.procedural.xp_budget < 0) {
      yaml_io::fail(proc, "procedural.xp_budget", "xp_budget must be non-negative");
    }
    auto read_string_list = [](ryml::ConstNodeRef parent, const char* key) {
      std::vector<std::string> items;
      if (!yaml_io::has_child(parent, key)) {
        return items;
      }
      const auto seq = parent[key];
      if (!seq.is_seq()) {
        yaml_io::fail(seq, std::string("procedural.") + key,
                      std::string(key) + " must be a sequence");
      }
      for (ryml::ConstNodeRef child : seq.children()) {
        if (child.has_val()) {
          items.push_back(yaml_io::as_string(child.val()));
        }
      }
      return items;
    };
    encounter.procedural.encounter_pool = read_string_list(proc, "encounter_pool");
    encounter.procedural.boss_pool = read_string_list(proc, "boss_pool");
    encounter.procedural.loot_pool = read_string_list(proc, "loot_pool");
  }
  std::unordered_set<std::string> spawn_ids;
  auto remember_spawn_seq = [&](ryml::ConstNodeRef seq) {
    if (!seq.readable() || !seq.is_seq()) {
      return;
    }
    for (ryml::ConstNodeRef child : seq.children()) {
      const std::string id = yaml_io::optional_string(child, "id");
      if (id.empty()) {
        continue;
      }
      if (!spawn_ids.insert(id).second) {
        yaml_io::fail(child["id"], "id", "duplicate spawn id: " + id);
      }
    }
  };
  if (yaml_io::has_child(root, "party")) {
    remember_spawn_seq(root["party"]);
  } else if (yaml_io::has_child(root, "spawn_points")) {
    remember_spawn_seq(root["spawn_points"]);
  }
  if (yaml_io::has_child(root, "enemies")) {
    remember_spawn_seq(root["enemies"]);
  } else if (yaml_io::has_child(root, "monsters")) {
    remember_spawn_seq(root["monsters"]);
  }
  if (yaml_io::has_child(root, "npcs")) {
    remember_spawn_seq(root["npcs"]);
  }
  if (yaml_io::has_child(root, "immersion")) {
    encounter.immersion = parse_immersion(root["immersion"]);
  }
  if (yaml_io::has_child(root, "rest")) {
    encounter.rest = yaml_io::require_string(root, "rest");
    if (encounter.rest != "none" && encounter.rest != "short" && encounter.rest != "long") {
      yaml_io::fail(root["rest"], "rest", "rest must be none, short, or long");
    }
  }
  if (yaml_io::has_child(root, "rest_interrupt")) {
    const auto interrupt = root["rest_interrupt"];
    if (!interrupt.is_map()) {
      yaml_io::fail(interrupt, "rest_interrupt", "rest_interrupt must be a map");
    }
    encounter.rest_interrupt.encounter = yaml_io::require_string(interrupt, "encounter");
    encounter.rest_interrupt.chance = yaml_io::require_int(interrupt, "chance");
    if (encounter.rest_interrupt.chance < 0 || encounter.rest_interrupt.chance > 100) {
      yaml_io::fail(interrupt["chance"], "rest_interrupt.chance",
                    "rest_interrupt chance must be between 0 and 100");
    }
  }
  return encounter;
}

}  // namespace

Creature load_creature_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return creature_from_tree(document.tree.rootref());
}

Spell load_spell_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return spell_from_tree(document.tree.rootref());
}

Character load_character_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return character_from_tree(document.tree.rootref());
}

EncounterDef load_encounter_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return encounter_from_tree(document.tree.rootref());
}

ClassDef load_class_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return class_from_tree(document.tree.rootref());
}

RaceDef load_race_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return race_from_tree(document.tree.rootref());
}

BackgroundDef load_background_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return background_from_tree(document.tree.rootref());
}

LightDef load_light_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return light_from_tree(document.tree.rootref());
}

Creature load_creature_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_creature_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

Spell load_spell_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_spell_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

Character load_character_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_character_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

EncounterDef load_encounter_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_encounter_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

LightDef load_light_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_light_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

ClassDef load_class_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_class_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

RaceDef load_race_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_race_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

BackgroundDef load_background_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_background_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

std::vector<int> spell_slots_for_class(const ClassDef& class_def, int level) {
  if (level < 1 || class_def.slots_by_level.empty()) {
    return {0};
  }
  const int index = std::min(level, static_cast<int>(class_def.slots_by_level.size())) - 1;
  return class_def.slots_by_level[static_cast<std::size_t>(index)];
}

namespace {

std::string add_dice_notation(const std::string& base, const std::string& extra, int times) {
  if (times <= 0 || extra.empty()) {
    return base;
  }
  DiceExpr start = parse_dice(base);
  DiceExpr add = parse_dice(extra);
  start.count += add.count * times;
  start.modifier += add.modifier * times;
  return start.to_string();
}

}  // namespace

std::string scaled_spell_damage(const Spell& spell, int caster_level, int slot_level) {
  std::string damage = spell.damage;
  if (spell.level == 0) {
    if (caster_level >= 17 && !spell.cantrip_scale_17.empty()) {
      damage = spell.cantrip_scale_17;
    } else if (caster_level >= 11 && !spell.cantrip_scale_11.empty()) {
      damage = spell.cantrip_scale_11;
    } else if (caster_level >= 5 && !spell.cantrip_scale_5.empty()) {
      damage = spell.cantrip_scale_5;
    }
    return damage;
  }
  const int used = slot_level > 0 ? slot_level : spell.level;
  return add_dice_notation(damage, spell.upcast_damage, used - spell.level);
}

std::string scaled_spell_healing(const Spell& spell, int slot_level) {
  const std::string healing = spell.healing.empty() ? spell.damage : spell.healing;
  const int used = slot_level > 0 ? slot_level : spell.level;
  return add_dice_notation(healing, spell.upcast_healing, used - spell.level);
}

int scaled_missile_count(const Spell& spell, int slot_level) {
  const int base = spell.missiles > 0 ? spell.missiles : 1;
  const int used = slot_level > 0 ? slot_level : spell.level;
  const int extra = std::max(0, used - spell.level) * spell.upcast_missiles;
  return base + extra;
}

int parse_hit_die_sides(const std::string& hit_dice) {
  const auto pos = hit_dice.find('d');
  if (pos == std::string::npos) {
    return 8;
  }
  int sides = 0;
  for (std::size_t i = pos + 1; i < hit_dice.size(); ++i) {
    if (!std::isdigit(static_cast<unsigned char>(hit_dice[i]))) {
      break;
    }
    sides = sides * 10 + (hit_dice[i] - '0');
  }
  return sides > 0 ? sides : 8;
}

int parse_hit_die_count(const std::string& hit_dice) {
  long long count = 0;
  bool saw_digit = false;
  for (char ch : hit_dice) {
    if (!std::isdigit(static_cast<unsigned char>(ch))) {
      break;
    }
    saw_digit = true;
    const int digit = ch - '0';
    if (count > (std::numeric_limits<long long>::max() - digit) / 10) {
      throw Error("hit die count overflow");
    }
    count = count * 10 + digit;
  }
  if (!saw_digit) {
    return 1;
  }
  if (count < 1 || count > yaml_io::kMaxHitDieCount) {
    throw Error("hit die count must be between 1 and " + std::to_string(yaml_io::kMaxHitDieCount));
  }
  return static_cast<int>(count);
}

}  // namespace hexcore

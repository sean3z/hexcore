// SPDX-License-Identifier: Apache-2.0
#include "hexcore/content.hpp"

#include "hexcore/ability.hpp"
#include "hexcore/error.hpp"
#include "yaml_io.hpp"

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
  return attack;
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
  creature.armor_note = yaml_io::optional_string(root, "armor_note");
  creature.hit_points = yaml_io::require_int(root, "hit_points");
  creature.hit_dice = yaml_io::require_string(root, "hit_dice");
  const auto speed = yaml_io::require_child(root, "speed");
  creature.speed_walk = yaml_io::require_int(speed, "walk");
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
  creature.defenses = read_defenses(root);
  if (yaml_io::has_child(root, "condition_immunities")) {
    creature.condition_immunities = read_condition_seq(root["condition_immunities"]);
  }
  if (yaml_io::has_child(root, "saving_throws")) {
    creature.save_proficiencies = read_save_proficiencies(root["saving_throws"]);
  }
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
  return spell;
}

Character character_from_tree(ryml::ConstNodeRef root) {
  Character character;
  character.schema_version = yaml_io::require_int(root, "schema_version");
  character.id = yaml_io::require_string(root, "id");
  character.name = yaml_io::require_string(root, "name");
  character.race = yaml_io::optional_string(root, "race", "human");
  character.class_name = yaml_io::require_string(root, "class");
  character.subclass = yaml_io::optional_string(root, "subclass");
  character.level = yaml_io::require_int(root, "level");
  character.size = yaml_io::optional_string(root, "size", "Medium");
  character.alignment = yaml_io::optional_string(root, "alignment");
  character.armor_class = yaml_io::require_int(root, "armor_class");
  character.armor_note = yaml_io::optional_string(root, "armor_note");
  character.hit_points = yaml_io::require_int(root, "hit_points");
  character.hit_dice = yaml_io::require_string(root, "hit_dice");
  const auto speed = yaml_io::require_child(root, "speed");
  character.speed_walk = yaml_io::require_int(speed, "walk");
  character.abilities = read_abilities(yaml_io::require_child(root, "abilities"));
  character.attacks = read_attacks(root);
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
  const auto map = yaml_io::require_child(root, "map");
  encounter.width = yaml_io::require_int(map, "width");
  encounter.height = yaml_io::require_int(map, "height");
  if (yaml_io::has_child(map, "ambient")) {
    encounter.ambient = parse_ambient_light(yaml_io::require_string(map, "ambient"));
  } else if (yaml_io::has_child(root, "ambient")) {
    encounter.ambient = parse_ambient_light(yaml_io::require_string(root, "ambient"));
  }
  encounter.join_radius_feet = yaml_io::optional_int(root, "join_radius_feet", -1);
  if (yaml_io::has_child(map, "join_radius_feet")) {
    encounter.join_radius_feet = yaml_io::optional_int(map, "join_radius_feet", -1);
  }
  if (yaml_io::has_child(map, "difficult")) {
    encounter.difficult = read_cell_seq(map["difficult"]);
  }
  if (yaml_io::has_child(map, "blocked")) {
    encounter.blocked = read_cell_seq(map["blocked"]);
  }
  encounter.party = read_spawns(yaml_io::require_child(root, "party"));
  encounter.enemies = read_spawns(yaml_io::require_child(root, "enemies"));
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
      encounter.lights.push_back(std::move(light));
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

LightDef load_light_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return light_from_tree(document.tree.rootref());
}

Creature load_creature_file(const std::string& path, const std::string& schema_path) {
  return load_creature_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

Spell load_spell_file(const std::string& path, const std::string& schema_path) {
  return load_spell_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

Character load_character_file(const std::string& path, const std::string& schema_path) {
  return load_character_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

EncounterDef load_encounter_file(const std::string& path, const std::string& schema_path) {
  return load_encounter_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

LightDef load_light_file(const std::string& path, const std::string& schema_path) {
  return load_light_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#include "hexcore/content.hpp"

#include "hexcore/error.hpp"
#include "yaml_io.hpp"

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
  return spell;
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

Creature load_creature_file(const std::string& path, const std::string& schema_path) {
  return load_creature_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

Spell load_spell_file(const std::string& path, const std::string& schema_path) {
  return load_spell_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#include "hexcore/narrative.hpp"

#include "hexcore/assets.hpp"
#include "hexcore/actor.hpp"
#include "hexcore/check.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/error.hpp"
#include "hexcore/inventory.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <unordered_set>
#include <vector>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string join_path(const std::string& root, const std::string& relative) {
  return (std::filesystem::path(root) / relative).string();
}

DialogueCondition read_condition(ryml::ConstNodeRef node) {
  DialogueCondition condition;
  condition.kind = yaml_io::require_string(node, "kind");
  condition.key = yaml_io::optional_string(node, "key");
  condition.value = yaml_io::optional_string(node, "value");
  if (yaml_io::has_child(node, "min")) {
    condition.min = yaml_io::require_int(node, "min");
    condition.has_min = true;
  }
  const std::string kind = lower_copy(condition.kind);
  if (kind != "flag" && kind != "quest" && kind != "item" && kind != "class" && kind != "race" &&
      kind != "skill" && kind != "ability" && kind != "gold") {
    throw Error("unknown dialogue condition kind: " + condition.kind);
  }
  return condition;
}

DialogueEffect read_effect(ryml::ConstNodeRef node) {
  DialogueEffect effect;
  effect.type = yaml_io::require_string(node, "type");
  effect.key = yaml_io::optional_string(node, "key");
  effect.value = yaml_io::optional_string(node, "value");
  effect.amount = yaml_io::optional_int(node, "amount", 0);
  effect.each = yaml_io::optional_bool(node, "each", false);
  effect.split = yaml_io::optional_bool(node, "split", false);
  const int gp = yaml_io::optional_int(node, "gp", 0);
  const int sp = yaml_io::optional_int(node, "sp", 0);
  const int cp = yaml_io::optional_int(node, "cp", 0);
  if (gp < 0 || sp < 0 || cp < 0 || effect.amount < 0) {
    throw Error("gold amounts must be >= 0");
  }
  effect.copper = gp * 100 + sp * 10 + cp;
  if (effect.copper == 0 && effect.amount > 0) {
    effect.copper = effect.amount * 100;
  }
  const std::string type = lower_copy(effect.type);
  if (type != "set_flag" && type != "give_item" && type != "take_item" && type != "award_xp" &&
      type != "start_quest" && type != "advance_quest" && type != "open_door" &&
      type != "start_combat" && type != "set_hostile" && type != "give_gold" &&
      type != "take_gold" && type != "open_shop") {
    throw Error("unknown dialogue effect type: " + effect.type);
  }
  if ((type == "give_gold" || type == "take_gold") && effect.copper <= 0) {
    throw Error(type + " needs a positive gold amount");
  }
  if (type == "open_shop" && effect.key.empty()) {
    throw Error("open_shop needs a shop id");
  }
  if (effect.split && effect.each) {
    throw Error("dialogue effect cannot set both split and each");
  }
  return effect;
}

std::vector<DialogueCondition> read_conditions(ryml::ConstNodeRef node, const char* key) {
  std::vector<DialogueCondition> conditions;
  if (!yaml_io::has_child(node, key)) {
    return conditions;
  }
  const auto seq = node[ryml::to_csubstr(key)];
  if (!seq.is_seq()) {
    throw Error(std::string(key) + " must be a sequence");
  }
  for (ryml::ConstNodeRef child : seq.children()) {
    conditions.push_back(read_condition(child));
  }
  return conditions;
}

std::vector<DialogueEffect> read_effects(ryml::ConstNodeRef node, const char* key) {
  std::vector<DialogueEffect> effects;
  if (!yaml_io::has_child(node, key)) {
    return effects;
  }
  const auto seq = node[ryml::to_csubstr(key)];
  if (!seq.is_seq()) {
    throw Error(std::string(key) + " must be a sequence");
  }
  for (ryml::ConstNodeRef child : seq.children()) {
    effects.push_back(read_effect(child));
  }
  return effects;
}

Creature default_npc_stats(const NpcDef& npc) {
  Creature creature;
  creature.schema_version = 1;
  creature.id = npc.id;
  creature.name = npc.name;
  creature.size = "Medium";
  creature.type = "humanoid";
  creature.alignment = "unaligned";
  creature.armor_class = 10;
  creature.hit_points = 4;
  creature.hit_dice = "1d8";
  creature.speed_walk = 30;
  creature.passive_perception = 10;
  creature.challenge = "0";
  creature.xp = 10;
  creature.model = npc.model;
  creature.portrait = npc.portrait;
  creature.model_scale = npc.model_scale;
  creature.model_width = npc.model_width;
  creature.model_tint = npc.model_tint;
  WeaponAttack club;
  club.name = "Club";
  club.kind = "melee";
  club.bonus = 2;
  club.bonus_set = true;
  club.damage = "1d4";
  club.damage_type = DamageType::Bludgeoning;
  creature.attacks.push_back(club);
  return creature;
}

NpcDef npc_from_tree(ryml::ConstNodeRef root) {
  NpcDef npc;
  npc.schema_version = yaml_io::require_int(root, "schema_version");
  npc.id = yaml_io::require_string(root, "id");
  npc.name = yaml_io::require_string(root, "name");
  npc.model = yaml_io::optional_string(root, "model");
  npc.portrait = yaml_io::optional_string(root, "portrait");
  npc.model_scale_set = yaml_io::has_child(root, "model_scale");
  npc.model_scale = yaml_io::optional_float(root, "model_scale", 1.0f);
  yaml_io::require_finite_positive(root, "model_scale", npc.model_scale);
  npc.model_width_set = yaml_io::has_child(root, "model_width");
  npc.model_width = yaml_io::optional_float(root, "model_width", 1.0f);
  yaml_io::require_finite_positive(root, "model_width", npc.model_width);
  npc.model_tint = yaml_io::optional_string(root, "model_tint");
  npc.disposition = parse_disposition(yaml_io::require_string(root, "disposition"));
  npc.dialogue = yaml_io::optional_string(root, "dialogue");
  npc.hostile_flag = yaml_io::optional_string(root, "hostile_flag");
  npc.ambient = yaml_io::optional_bool(root, "ambient", false);
  npc.pose = yaml_io::optional_string(root, "pose");
  if (!npc.pose.empty() && npc.pose != "idle" && npc.pose != "sit") {
    throw Error("pose must be idle or sit");
  }
  npc.facing_set = yaml_io::has_child(root, "facing");
  npc.facing = yaml_io::optional_int(root, "facing", 0);
  if (yaml_io::has_child(root, "stat_block")) {
    const auto block = root["stat_block"];
    if (block.has_val()) {
      npc.stat_block = yaml_io::as_string(block.val());
    } else if (block.is_map()) {
      npc.has_stats = true;
      npc.stats = default_npc_stats(npc);
      npc.stats.armor_class = yaml_io::optional_int(block, "armor_class", npc.stats.armor_class);
      npc.stats.hit_points = yaml_io::optional_int(block, "hit_points", npc.stats.hit_points);
      npc.stats.speed_walk = yaml_io::optional_int(block, "speed", npc.stats.speed_walk);
      npc.stats.xp = yaml_io::optional_int(block, "xp", npc.stats.xp);
    } else {
      throw Error("stat_block must be a creature path or a map");
    }
  }
  if (!npc.has_stats) {
    npc.stats = default_npc_stats(npc);
    npc.has_stats = true;
  }
  return npc;
}

DialogueDef dialogue_from_tree(ryml::ConstNodeRef root) {
  DialogueDef dialogue;
  dialogue.schema_version = yaml_io::require_int(root, "schema_version");
  dialogue.id = yaml_io::require_string(root, "id");
  dialogue.start = yaml_io::require_string(root, "start");
  const auto nodes = yaml_io::require_child(root, "nodes");
  if (!nodes.is_seq() || nodes.num_children() == 0) {
    throw Error("dialogue needs at least one node");
  }
  if (yaml_io::has_child(root, "speaker_pitches")) {
    const auto pitches = root["speaker_pitches"];
    if (!pitches.is_map()) {
      yaml_io::fail(root, "speaker_pitches", "speaker_pitches must be a map");
    }
    for (ryml::ConstNodeRef entry : pitches.children()) {
      if (!entry.has_val()) {
        yaml_io::fail(entry, "speaker_pitches", "speaker pitch must be a number");
      }
      const std::string speaker = yaml_io::as_string(entry.key());
      const float pitch = yaml_io::parse_float_text(yaml_io::as_string(entry.val()), "speaker_pitches");
      if (!(pitch >= 0.5f && pitch <= 2.0f)) {
        yaml_io::fail(entry, "speaker_pitches", "speaker pitch must be between 0.5 and 2.0");
      }
      dialogue.speaker_pitches[speaker] = pitch;
    }
  }
  if (yaml_io::has_child(root, "timing")) {
    const auto timing = root["timing"];
    if (timing.is_map()) {
      dialogue.timing.chars_per_second = yaml_io::optional_float(timing, "chars_per_second", 75.0f);
      dialogue.timing.comma_pause = yaml_io::optional_float(timing, "comma_pause", 0.05f);
      dialogue.timing.sentence_pause = yaml_io::optional_float(timing, "sentence_pause", 0.12f);
      if (!(dialogue.timing.chars_per_second >= 10.0f && dialogue.timing.chars_per_second <= 300.0f)) {
        yaml_io::fail(timing, "timing", "chars_per_second must be between 10 and 300");
      }
      if (!(dialogue.timing.comma_pause >= 0.0f && dialogue.timing.comma_pause <= 1.0f) ||
          !(dialogue.timing.sentence_pause >= 0.0f && dialogue.timing.sentence_pause <= 1.0f)) {
        yaml_io::fail(timing, "timing", "dialogue pauses must be between 0 and 1 second");
      }
    } else {
      yaml_io::fail(root, "timing", "timing must be a map");
    }
  }
  std::unordered_set<std::string> ids;
  for (ryml::ConstNodeRef child : nodes.children()) {
    DialogueNode node;
    node.id = yaml_io::require_string(child, "id");
    if (!ids.insert(node.id).second) {
      yaml_io::fail(child, "nodes.id", "duplicate dialogue node id: " + node.id);
    }
    node.speaker = yaml_io::optional_string(child, "speaker");
    node.text = yaml_io::require_string(child, "text");
    node.voice = yaml_io::optional_string(child, "voice");
    if (yaml_io::has_child(child, "blip_pitch")) {
      node.blip_pitch = yaml_io::optional_float(child, "blip_pitch", 1.0f);
      if (!(node.blip_pitch >= 0.5f && node.blip_pitch <= 2.0f)) {
        yaml_io::fail(child, "nodes.blip_pitch", "blip_pitch must be between 0.5 and 2.0");
      }
    }
    try {
      (void)parse_dialogue_text(node.text);
    } catch (const Error& error) {
      yaml_io::fail(child, "nodes.text", error.what());
    }
    node.effects = read_effects(child, "effects");
    if (yaml_io::has_child(child, "responses")) {
      const auto responses = child["responses"];
      if (!responses.is_seq()) {
        throw Error("dialogue responses must be a sequence");
      }
      std::unordered_set<std::string> response_ids;
      for (ryml::ConstNodeRef response_node : responses.children()) {
        DialogueResponse response;
        response.id = yaml_io::require_string(response_node, "id");
        if (!response_ids.insert(response.id).second) {
          yaml_io::fail(response_node["id"], "responses.id", "duplicate response id: " + response.id);
        }
        response.text = yaml_io::require_string(response_node, "text");
        response.next = yaml_io::optional_string(response_node, "next");
        response.conditions = read_conditions(response_node, "conditions");
        response.effects = read_effects(response_node, "effects");
        if (yaml_io::has_child(response_node, "check")) {
          const auto check = response_node["check"];
          response.check.present = true;
          response.check.skill = yaml_io::optional_string(check, "skill");
          response.check.ability = yaml_io::optional_string(check, "ability");
          response.check.dc = yaml_io::require_int(check, "dc");
          yaml_io::require_range(check, "dc", response.check.dc, 1, yaml_io::kMaxDc);
          response.success = yaml_io::require_string(response_node, "success");
          response.failure = yaml_io::require_string(response_node, "failure");
          if (response.check.skill.empty() && response.check.ability.empty()) {
            throw Error("dialogue check needs a skill or ability");
          }
        } else if (response.next.empty()) {
          throw Error("dialogue response needs next or a skill check");
        }
        node.responses.push_back(std::move(response));
      }
    }
    dialogue.nodes.push_back(std::move(node));
  }
  std::unordered_set<std::string> node_ids;
  for (const DialogueNode& node : dialogue.nodes) {
    node_ids.insert(node.id);
  }
  for (ryml::ConstNodeRef child : nodes.children()) {
    if (!yaml_io::has_child(child, "responses")) {
      continue;
    }
    for (ryml::ConstNodeRef response_node : child["responses"].children()) {
      auto check_target = [&](const char* key) {
        if (!yaml_io::has_child(response_node, key)) {
          return;
        }
        const std::string target = yaml_io::require_string(response_node, key);
        if (!target.empty() && target != "end" && node_ids.count(target) == 0) {
          yaml_io::fail(response_node[ryml::to_csubstr(key)], key,
                        "dialogue node " + yaml_io::require_string(child, "id") +
                            " points at missing node " + target);
        }
      };
      check_target("next");
      check_target("success");
      check_target("failure");
    }
  }
  {
    std::unordered_set<std::string> reachable_ids;
    std::vector<std::string> walk{dialogue.start};
    reachable_ids.insert(dialogue.start);
    while (!walk.empty()) {
      const std::string current = walk.back();
      walk.pop_back();
      for (const DialogueNode& node : dialogue.nodes) {
        if (node.id != current) {
          continue;
        }
        for (const DialogueResponse& response : node.responses) {
          for (const std::string& target : {response.next, response.success, response.failure}) {
            if (!target.empty() && target != "end" && reachable_ids.insert(target).second) {
              walk.push_back(target);
            }
          }
        }
      }
    }
    for (ryml::ConstNodeRef child : nodes.children()) {
      const std::string id = yaml_io::require_string(child, "id");
      if (reachable_ids.count(id) == 0) {
        yaml_io::fail(child["id"], "nodes.id", "unreachable dialogue node: " + id);
      }
    }
  }
  validate_dialogue_reachability(dialogue);
  {
    std::unordered_set<std::string> ids;
    for (const DialogueNode& node : dialogue.nodes) {
      ids.insert(node.id);
    }
    std::unordered_set<std::string> reachable;
    std::vector<std::string> frontier{dialogue.start};
    reachable.insert(dialogue.start);
    while (!frontier.empty()) {
      const std::string current = frontier.back();
      frontier.pop_back();
      for (const DialogueNode& node : dialogue.nodes) {
        if (node.id != current) {
          continue;
        }
        for (const DialogueResponse& response : node.responses) {
          const std::string targets[3] = {response.next, response.success, response.failure};
          for (const std::string& target : targets) {
            if (!target.empty() && target != "end" && reachable.insert(target).second) {
              frontier.push_back(target);
            }
          }
        }
      }
    }
    for (ryml::ConstNodeRef child : nodes.children()) {
      const std::string id = yaml_io::require_string(child, "id");
      if (reachable.count(id) == 0) {
        yaml_io::fail(child["id"], "nodes.id", "unreachable dialogue node: " + id);
      }
    }
  }
  return dialogue;
}

QuestDef quest_from_tree(ryml::ConstNodeRef root) {
  QuestDef quest;
  quest.schema_version = yaml_io::require_int(root, "schema_version");
  quest.id = yaml_io::require_string(root, "id");
  quest.name = yaml_io::require_string(root, "name");
  quest.summary = yaml_io::optional_string(root, "summary");
  const auto stages = yaml_io::require_child(root, "stages");
  if (!stages.is_seq() || stages.num_children() == 0) {
    throw Error("quest needs at least one stage");
  }
  std::unordered_set<std::string> stage_ids;
  for (ryml::ConstNodeRef child : stages.children()) {
    QuestStage stage;
    stage.id = yaml_io::require_string(child, "id");
    if (!stage_ids.insert(stage.id).second) {
      yaml_io::fail(child["id"], "stages.id", "duplicate stage id: " + stage.id);
    }
    std::unordered_set<std::string> objective_ids;
    stage.description = yaml_io::optional_string(child, "description");
    stage.effects = read_effects(child, "effects");
    if (yaml_io::has_child(child, "objectives")) {
      const auto objectives = child["objectives"];
      if (!objectives.is_seq()) {
        throw Error("quest objectives must be a sequence");
      }
      for (ryml::ConstNodeRef objective_node : objectives.children()) {
        QuestObjective objective;
        objective.id = yaml_io::require_string(objective_node, "id");
        if (!objective_ids.insert(objective.id).second) {
          yaml_io::fail(objective_node["id"], "objectives.id",
                        "duplicate objective id: " + objective.id);
        }
        objective.kind = yaml_io::require_string(objective_node, "kind");
        objective.target = yaml_io::optional_string(objective_node, "target");
        objective.count = yaml_io::optional_int(objective_node, "count", 1);
        if (objective.count < 1) {
          yaml_io::fail(objective_node["count"], "count", "quantity and count must be >= 1");
        }
        objective.text = yaml_io::optional_string(objective_node, "text", objective.id);
        const std::string kind = lower_copy(objective.kind);
        if (kind != "talk" && kind != "kill" && kind != "collect" && kind != "reach" &&
            kind != "flag") {
          throw Error("unknown quest objective kind: " + objective.kind);
        }
        stage.objectives.push_back(std::move(objective));
      }
    }
    quest.stages.push_back(std::move(stage));
  }
  return quest;
}

bool party_has_item(const Encounter& encounter, const std::string& item_id) {
  const std::string key = lower_copy(item_id);
  for (const Actor& actor : encounter.actors()) {
    if (actor.side != Side::Party) {
      continue;
    }
    for (const ItemStack& stack : actor.inventory.items) {
      if (lower_copy(stack.item_id) == key && stack.quantity > 0) {
        return true;
      }
    }
  }
  return false;
}

bool actor_has_skill(const Actor& actor, const std::string& skill) {
  const std::string key = lower_copy(skill);
  for (const std::string& owned : actor.skills) {
    if (lower_copy(owned) == key) {
      return true;
    }
  }
  return false;
}

}  // namespace

const char* disposition_name(Disposition disposition) {
  switch (disposition) {
    case Disposition::Friendly:
      return "friendly";
    case Disposition::Neutral:
      return "neutral";
    case Disposition::Hostile:
      return "hostile";
  }
  return "neutral";
}

Disposition parse_disposition(const std::string& text) {
  const std::string key = lower_copy(text);
  if (key == "friendly") {
    return Disposition::Friendly;
  }
  if (key == "neutral") {
    return Disposition::Neutral;
  }
  if (key == "hostile") {
    return Disposition::Hostile;
  }
  throw Error("disposition must be friendly, neutral, or hostile");
}

const char* side_name_for(const Actor& actor) {
  if (actor.side == Side::Party) {
    return "party";
  }
  if (actor.side == Side::Neutral) {
    return "npc";
  }
  return "enemy";
}

NpcDef load_npc_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return npc_from_tree(document.tree.rootref());
}

NpcDef load_npc_file(const std::string& path, const std::string& schema_path,
                     const std::string& creature_schema_path, const std::string& data_root) {
  yaml_io::SourceScope scope(path, {});
  NpcDef npc = load_npc_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
  if (!npc.stat_block.empty()) {
    npc.stats = load_creature_file(join_path(data_root, npc.stat_block), creature_schema_path);
    npc.has_stats = true;
    if (npc.stats.model.empty()) {
      npc.stats.model = npc.model;
    }
    if (npc.portrait.empty()) {
      npc.portrait = npc.stats.portrait;
    } else if (npc.stats.portrait.empty()) {
      npc.stats.portrait = npc.portrait;
    }
    if (npc.stats.model_tint.empty()) {
      npc.stats.model_tint = npc.model_tint;
    }
    if (npc.model_scale_set) {
      npc.stats.model_scale = npc.model_scale;
      npc.stats.model_scale_set = true;
    }
    if (npc.model_width_set) {
      npc.stats.model_width = npc.model_width;
      npc.stats.model_width_set = true;
    }
    npc.stats.name = npc.name;
  }
  return npc;
}

std::expected<DialogueDef, std::string> try_load_dialogue_yaml(const std::string& yaml,
                                                              const std::string& schema_yaml) {
  try {
    auto document = yaml_io::parse_yaml(yaml);
    auto schema = yaml_io::parse_yaml(schema_yaml);
    yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
    return dialogue_from_tree(document.tree.rootref());
  } catch (const std::exception& ex) {
    return std::unexpected(std::string(ex.what()));
  }
}

DialogueDef load_dialogue_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return dialogue_from_tree(document.tree.rootref());
}

DialogueDef load_dialogue_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_dialogue_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

QuestDef load_quest_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return quest_from_tree(document.tree.rootref());
}

QuestDef load_quest_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_quest_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

void validate_dialogue_reachability(const DialogueDef& dialogue) {
  std::unordered_set<std::string> ids;
  for (const DialogueNode& node : dialogue.nodes) {
    ids.insert(node.id);
  }
  if (ids.count(dialogue.start) == 0) {
    throw Error("dialogue start node is missing: " + dialogue.start);
  }
  std::unordered_set<std::string> reachable;
  std::vector<std::string> frontier{dialogue.start};
  reachable.insert(dialogue.start);
  auto enqueue = [&](const std::string& target) {
    if (target.empty() || target == "end") {
      return;
    }
    if (reachable.insert(target).second) {
      frontier.push_back(target);
    }
  };
  while (!frontier.empty()) {
    const std::string current = frontier.back();
    frontier.pop_back();
    for (const DialogueNode& node : dialogue.nodes) {
      if (node.id != current) {
        continue;
      }
      for (const DialogueResponse& response : node.responses) {
        if (response.check.present) {
          enqueue(response.success);
          enqueue(response.failure);
        } else {
          enqueue(response.next);
        }
      }
    }
  }
  for (const DialogueNode& node : dialogue.nodes) {
    if (reachable.count(node.id) == 0) {
      throw Error("unreachable dialogue node: " + node.id);
    }
  }
  auto require_target = [&](const std::string& target, const std::string& from) {
    if (target.empty() || target == "end") {
      return;
    }
    if (ids.count(target) == 0) {
      throw Error("dialogue node " + from + " points at missing node " + target);
    }
  };
  for (const DialogueNode& node : dialogue.nodes) {
    for (const DialogueResponse& response : node.responses) {
      if (response.check.present) {
        require_target(response.success, node.id);
        require_target(response.failure, node.id);
      } else {
        require_target(response.next, node.id);
      }
    }
  }
}

bool evaluate_condition(const DialogueCondition& condition, const Actor& actor,
                        const NarrativeState& narrative, const Encounter& encounter) {
  const std::string kind = lower_copy(condition.kind);
  if (kind == "flag") {
    auto found = narrative.flags.find(condition.key);
    if (found == narrative.flags.end()) {
      return false;
    }
    if (!condition.value.empty()) {
      return found->second == condition.value;
    }
    return found->second != "false" && found->second != "0" && !found->second.empty();
  }
  if (kind == "quest") {
    auto found = narrative.quests.find(condition.key);
    const std::string status = found == narrative.quests.end() ? "inactive" : found->second.status;
    if (!condition.value.empty()) {
      if (found != narrative.quests.end() && found->second.stage_id == condition.value) {
        return true;
      }
      return status == condition.value;
    }
    return status == "active" || status == "complete";
  }
  if (kind == "item") {
    return party_has_item(encounter, condition.key.empty() ? condition.value : condition.key);
  }
  if (kind == "class") {
    return lower_copy(actor.class_name) == lower_copy(condition.key.empty() ? condition.value
                                                                            : condition.key);
  }
  if (kind == "race") {
    return lower_copy(actor.race) == lower_copy(condition.key.empty() ? condition.value
                                                                      : condition.key);
  }
  if (kind == "skill") {
    return actor_has_skill(actor, condition.key.empty() ? condition.value : condition.key);
  }
  if (kind == "ability") {
    const Ability ability = parse_ability(condition.key);
    const int score = actor.abilities.score(ability);
    const int need = condition.has_min ? condition.min : 10;
    return score >= need;
  }
  if (kind == "gold") {
    const int need_gp = condition.has_min ? condition.min : 0;
    return actor.copper >= need_gp * 100;
  }
  return false;
}

bool evaluate_conditions(const std::vector<DialogueCondition>& conditions, const Actor& actor,
                         const NarrativeState& narrative, const Encounter& encounter) {
  for (const DialogueCondition& condition : conditions) {
    if (!evaluate_condition(condition, actor, narrative, encounter)) {
      return false;
    }
  }
  return true;
}

Actor actor_from_npc(const NpcDef& npc, const std::string& instance_id, GridPos position) {
  Actor actor = actor_from_creature(npc.stats, instance_id, position);
  actor.content_id = npc.id;
  actor.name = npc.name;
  actor.is_npc = true;
  actor.disposition = disposition_name(npc.disposition);
  actor.dialogue_id = npc.dialogue;
  actor.hostile_flag = npc.hostile_flag;
  actor.ambient = npc.ambient;
  actor.pose = npc.pose.empty() ? "idle" : npc.pose;
  actor.facing_yaw = npc.facing;
  actor.model = npc.model.empty() ? actor.model : npc.model;
  if (!npc.portrait.empty()) {
    actor.portrait = npc.portrait;
  }
  actor.model_scale = npc.model_scale;
  actor.model_width = npc.model_width;
  if (!npc.model_tint.empty()) {
    actor.model_tint = npc.model_tint;
  }
  if (npc.disposition == Disposition::Hostile) {
    actor.side = Side::Enemy;
  } else {
    actor.side = Side::Neutral;
    actor.control = ControlOwner{};
  }
  return actor;
}

}  // namespace hexcore

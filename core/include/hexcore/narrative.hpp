// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dialogue_text.hpp"
#include "hexcore/grid.hpp"

#include <expected>
#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

struct Actor;
class DiceEngine;
class Encounter;

enum class Disposition { Friendly, Neutral, Hostile };

struct NpcDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string model;
  std::string portrait;
  float model_scale = 1.0f;
  float model_width = 1.0f;
  std::string model_tint;
  bool model_scale_set = false;
  bool model_width_set = false;
  Disposition disposition = Disposition::Neutral;
  std::string dialogue;
  std::string stat_block;
  std::string hostile_flag;
  bool ambient = false;
  std::string pose;
  int facing = 0;
  bool facing_set = false;
  Creature stats;
  bool has_stats = false;
};

struct DialogueCondition {
  std::string kind;  // flag, quest, item, class, race, skill, ability, gold
  std::string key;
  std::string value;
  int min = 0;
  bool has_min = false;
};

struct DialogueCheck {
  bool present = false;
  std::string skill;
  std::string ability;
  int dc = 10;
};

struct DialogueEffect {
  std::string type;
  std::string key;
  std::string value;
  int amount = 0;
  bool each = false;
  bool split = false;
  int copper = 0;
};

struct DialogueResponse {
  std::string id;
  std::string text;
  std::string next;
  std::vector<DialogueCondition> conditions;
  DialogueCheck check;
  std::string success;
  std::string failure;
  std::vector<DialogueEffect> effects;
};

struct DialogueNode {
  std::string id;
  std::string speaker;
  std::string text;
  std::string voice;
  float blip_pitch = 0.0f;  // 0 means use the speaker's pitch
  std::vector<DialogueResponse> responses;
  std::vector<DialogueEffect> effects;
};

struct DialogueDef {
  int schema_version = 0;
  std::string id;
  std::string start;
  std::vector<DialogueNode> nodes;
  std::unordered_map<std::string, float> speaker_pitches;
  DialogueTiming timing;
};

struct QuestObjective {
  std::string id;
  std::string kind;  // talk, kill, collect, reach, flag
  std::string target;
  int count = 1;
  std::string text;
};

struct QuestStage {
  std::string id;
  std::string description;
  std::vector<QuestObjective> objectives;
  std::vector<DialogueEffect> effects;
};

struct QuestDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string summary;
  std::vector<QuestStage> stages;
};

struct QuestProgress {
  std::string quest_id;
  std::string status;  // inactive, active, complete
  std::string stage_id;
  std::unordered_map<std::string, int> objectives;
};

struct NpcRuntime {
  std::string id;
  std::string disposition;
  int hp = 1;
  bool talked = false;
  bool alive = true;
};

struct DialogueViewResponse {
  std::string id;
  std::string text;
  bool has_check = false;
  std::string skill;
  int dc = 0;
};

struct DialogueView {
  bool active = false;
  DialoguePresentation presentation;
  std::string npc_id;
  std::string npc_name;
  std::string speaker;
  std::string text;
  std::string node_id;
  std::string initiator_player_id;
  std::string initiator_actor_id;
  std::string last_check;
  std::vector<DialogueViewResponse> responses;
};

struct NarrativeState {
  std::unordered_map<std::string, std::string> flags;
  std::unordered_map<std::string, QuestProgress> quests;
  std::unordered_map<std::string, NpcRuntime> npcs;
  DialogueView dialogue;
  std::vector<std::string> pending_door_unlocks;
  std::string pending_shop_id;
};

const char* disposition_name(Disposition disposition);
Disposition parse_disposition(const std::string& text);
const char* side_name_for(const Actor& actor);

NpcDef load_npc_file(const std::string& path, const std::string& schema_path,
                     const std::string& creature_schema_path, const std::string& data_root);
NpcDef load_npc_yaml(const std::string& yaml, const std::string& schema_yaml);
DialogueDef load_dialogue_file(const std::string& path, const std::string& schema_path);
DialogueDef load_dialogue_yaml(const std::string& yaml, const std::string& schema_yaml);
std::expected<DialogueDef, std::string> try_load_dialogue_yaml(const std::string& yaml,
                                                              const std::string& schema_yaml);
QuestDef load_quest_file(const std::string& path, const std::string& schema_path);
QuestDef load_quest_yaml(const std::string& yaml, const std::string& schema_yaml);

void validate_dialogue_reachability(const DialogueDef& dialogue);

bool evaluate_condition(const DialogueCondition& condition, const Actor& actor,
                        const NarrativeState& narrative, const Encounter& encounter);
bool evaluate_conditions(const std::vector<DialogueCondition>& conditions, const Actor& actor,
                         const NarrativeState& narrative, const Encounter& encounter);

Actor actor_from_npc(const NpcDef& npc, const std::string& instance_id, GridPos position);

}  // namespace hexcore

// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"
#include "hexcore/signals.hpp"

#include "hexcore/check.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/error.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/xp.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>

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

bool flag_truthy(const std::string& value) {
  return !value.empty() && value != "false" && value != "0";
}

}  // namespace

std::vector<std::string> Encounter::take_pending_door_unlocks() {
  std::vector<std::string> doors = narrative_.pending_door_unlocks;
  narrative_.pending_door_unlocks.clear();
  return doors;
}

void Encounter::apply_narrative_state(const NarrativeState& state) {
  const auto dialogues = narrative_.dialogue;
  (void)dialogues;
  narrative_.flags = state.flags;
  narrative_.quests = state.quests;
  narrative_.npcs = state.npcs;
  restore_npc_runtime();
  refresh_npc_hostility();
}

void Encounter::capture_npc_runtime() {
  for (const Actor& actor : actors_) {
    if (!actor.is_npc) {
      continue;
    }
    NpcRuntime runtime;
    runtime.id = actor.id;
    runtime.disposition = actor.disposition;
    runtime.hp = actor.hp;
    runtime.alive = actor.alive() && actor.hp > 0;
    auto found = narrative_.npcs.find(actor.id);
    runtime.talked = found != narrative_.npcs.end() ? found->second.talked : false;
    narrative_.npcs[actor.id] = runtime;
  }
}

void Encounter::restore_npc_runtime() {
  for (Actor& actor : actors_) {
    if (!actor.is_npc) {
      continue;
    }
    auto found = narrative_.npcs.find(actor.id);
    if (found == narrative_.npcs.end()) {
      continue;
    }
    actor.disposition = found->second.disposition;
    actor.hp = found->second.hp;
    if (!found->second.alive || actor.hp <= 0) {
      actor.hp = 0;
    }
    if (lower_copy(actor.disposition) == "hostile") {
      actor.side = Side::Enemy;
      actor.control = ai_owner();
    } else {
      actor.side = Side::Neutral;
    }
  }
}

void Encounter::close_dialogue() {
  if (!narrative_.dialogue.active) {
    return;
  }
  narrative_.dialogue.active = false;
  narrative_.dialogue.responses.clear();
  log_line("The conversation ends");
}

std::string Encounter::item_display_name(const std::string& item_id) const {
  const ItemDef* def = find_item(items_, item_id);
  return def == nullptr ? item_id : def->name;
}

void Encounter::make_npc_hostile(Actor& npc, const std::string& reason) {
  if (!npc.is_npc) {
    return;
  }
  close_dialogue();
  if (npc.side == Side::Enemy && lower_copy(npc.disposition) == "hostile") {
    return;
  }
  npc.disposition = "hostile";
  npc.side = Side::Enemy;
  npc.control = ai_owner();
  log_line(npc.name + " turns hostile");
  if (mode_ != PlayMode::Combat) {
    enter_combat(reason.empty() ? "npc" : reason);
  }
  if (!npc.in_combat) {
    join_combatant(npc, "hostile");
  }
  capture_npc_runtime();
}

void Encounter::refresh_npc_hostility() {
  for (Actor& actor : actors_) {
    if (!actor.is_npc || actor.side == Side::Enemy || !actor.alive()) {
      continue;
    }
    if (actor.hostile_flag.empty()) {
      continue;
    }
    auto found = narrative_.flags.find(actor.hostile_flag);
    if (found != narrative_.flags.end() && flag_truthy(found->second)) {
      make_npc_hostile(actor, "flag");
    }
  }
}

const DialogueDef* Encounter::find_dialogue(const std::string& id) const {
  auto found = dialogues_.find(id);
  if (found != dialogues_.end()) {
    return &found->second;
  }
  for (const auto& entry : dialogues_) {
    if (entry.second.id == id) {
      return &entry.second;
    }
  }
  return nullptr;
}

const QuestDef* Encounter::find_quest(const std::string& id) const {
  auto found = quest_defs_.find(id);
  if (found != quest_defs_.end()) {
    return &found->second;
  }
  for (const auto& entry : quest_defs_) {
    if (entry.second.id == id) {
      return &entry.second;
    }
  }
  return nullptr;
}

const QuestStage* Encounter::current_stage(const QuestDef& quest,
                                           const QuestProgress& progress) const {
  for (const QuestStage& stage : quest.stages) {
    if (stage.id == progress.stage_id) {
      return &stage;
    }
  }
  return quest.stages.empty() ? nullptr : &quest.stages.front();
}

void Encounter::load_narrative_content(const std::string& data_root,
                                       const std::string& schema_root) {
  dialogues_.clear();
  quest_defs_.clear();
  const std::string dialogue_schema = join_path(schema_root, "dialogue.schema.yaml");
  const std::string quest_schema = join_path(schema_root, "quest.schema.yaml");
  const std::filesystem::path dialogue_dir =
      std::filesystem::path(data_root) / "srd51" / "dialogue";
  if (std::filesystem::exists(dialogue_schema) && std::filesystem::exists(dialogue_dir)) {
    for (const auto& entry : std::filesystem::directory_iterator(dialogue_dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
        continue;
      }
      DialogueDef dialogue = load_dialogue_file(entry.path().string(), dialogue_schema);
      dialogues_[dialogue.id] = dialogue;
      dialogues_[entry.path().stem().string()] = std::move(dialogue);
    }
  }
  const std::filesystem::path quest_dir = std::filesystem::path(data_root) / "srd51" / "quests";
  if (std::filesystem::exists(quest_schema) && std::filesystem::exists(quest_dir)) {
    for (const auto& entry : std::filesystem::directory_iterator(quest_dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
        continue;
      }
      QuestDef quest = load_quest_file(entry.path().string(), quest_schema);
      quest_defs_[quest.id] = quest;
      quest_defs_[entry.path().stem().string()] = std::move(quest);
    }
  }
  shops_ = load_shop_catalog(data_root, schema_root);
}

void Encounter::refresh_dialogue_view(const Actor& actor) {
  DialogueView& view = narrative_.dialogue;
  if (!view.active) {
    return;
  }
  const DialogueDef* dialogue = find_dialogue(view.node_id.empty() ? "" : "");
  (void)dialogue;
  const Actor* npc = find_actor(view.npc_id);
  if (npc == nullptr) {
    view = DialogueView{};
    return;
  }
  const DialogueDef* graph = find_dialogue(npc->dialogue_id);
  if (graph == nullptr) {
    view = DialogueView{};
    return;
  }
  const DialogueNode* node = nullptr;
  for (const DialogueNode& candidate : graph->nodes) {
    if (candidate.id == view.node_id) {
      node = &candidate;
      break;
    }
  }
  if (node == nullptr) {
    view = DialogueView{};
    return;
  }
  view.npc_name = npc->name;
  view.speaker = node->speaker.empty() ? npc->name : node->speaker;
  view.presentation.markup = node->text;
  view.presentation.voice = node->voice;
  view.presentation.timing = graph->timing;
  view.presentation.blip_pitch = 1.0f;
  const auto pitch = graph->speaker_pitches.find(view.speaker);
  if (pitch != graph->speaker_pitches.end()) {
    view.presentation.blip_pitch = pitch->second;
  }
  if (node->blip_pitch > 0.0f) {
    view.presentation.blip_pitch = node->blip_pitch;
  }
  view.text = parse_dialogue_text(node->text).text;
  view.responses.clear();
  for (const DialogueResponse& response : node->responses) {
    if (!evaluate_conditions(response.conditions, actor, narrative_, *this)) {
      continue;
    }
    DialogueViewResponse shown;
    shown.id = response.id;
    shown.text = response.text;
    shown.has_check = response.check.present;
    shown.skill = response.check.skill.empty() ? response.check.ability : response.check.skill;
    shown.dc = response.check.dc;
    view.responses.push_back(std::move(shown));
  }
}

void Encounter::apply_dialogue_effects(Actor& actor, const std::vector<DialogueEffect>& effects) {
  for (const DialogueEffect& effect : effects) {
    const std::string type = lower_copy(effect.type);
    if (type == "set_flag") {
      narrative_.flags[effect.key] = effect.value.empty() ? "true" : effect.value;
      log_line("Flag " + effect.key + " = " + narrative_.flags[effect.key]);
      refresh_flag_objectives();
      refresh_npc_hostility();
    } else if (type == "give_item") {
      add_item(actor.inventory, items_, effect.key, effect.amount > 0 ? effect.amount : 1);
      log_line(actor.name + " receives " + item_display_name(effect.key));
      refresh_collect_objectives();
    } else if (type == "take_item") {
      for (Actor& member : actors_) {
        if (member.side != Side::Party) {
          continue;
        }
        bool found = false;
        for (ItemStack& stack : member.inventory.items) {
          if (lower_copy(stack.item_id) == lower_copy(effect.key) && stack.quantity > 0) {
            stack.quantity -= effect.amount > 0 ? effect.amount : 1;
            found = true;
            break;
          }
        }
        member.inventory.items.erase(
            std::remove_if(member.inventory.items.begin(), member.inventory.items.end(),
                           [](const ItemStack& stack) { return stack.quantity <= 0; }),
            member.inventory.items.end());
        if (found) {
          log_line(member.name + " gives up " + item_display_name(effect.key));
          break;
        }
      }
      refresh_collect_objectives();
    } else if (type == "award_xp") {
      const int amount = effect.amount > 0 ? effect.amount : 0;
      int party = 0;
      for (const Actor& member : actors_) {
        if (member.side == Side::Party) {
          ++party;
        }
      }
      const int share = effect.each ? amount : split_xp(amount, party);
      for (Actor& member : actors_) {
        if (member.side == Side::Party) {
          member.xp += share;
        }
      }
      if (effect.each) {
        log_line("Each party member gains " + std::to_string(share) + " XP");
      } else {
        log_line("The party earns " + std::to_string(amount) + " XP (" + std::to_string(share) +
                 " each)");
      }
    } else if (type == "start_quest") {
      start_quest(effect.key);
    } else if (type == "advance_quest") {
      advance_quest(effect.key);
    } else if (type == "open_door") {
      narrative_.pending_door_unlocks.push_back(effect.key);
      log_line("Door " + effect.key + " unlocks");
    } else if (type == "set_hostile") {
      const std::string npc_id = effect.key.empty() ? narrative_.dialogue.npc_id : effect.key;
      Actor* npc = find_actor(npc_id);
      if (npc != nullptr) {
        make_npc_hostile(*npc, "dialogue");
      }
    } else if (type == "start_combat") {
      close_dialogue();
      if (mode_ != PlayMode::Combat) {
        enter_combat("dialogue");
      }
    } else if (type == "give_gold") {
      apply_gold_effect(actor, effect, true);
    } else if (type == "take_gold") {
      apply_gold_effect(actor, effect, false);
    } else if (type == "open_shop") {
      open_shop(actor, effect.key);
    }
  }
  maybe_advance_quests(&actor);
}
void Encounter::enter_dialogue_node(Actor& actor, const std::string& node_id) {
  if (node_id.empty() || node_id == "end") {
    close_dialogue();
    return;
  }
  Actor* npc = find_actor(narrative_.dialogue.npc_id);
  if (npc == nullptr) {
    narrative_.dialogue = DialogueView{};
    return;
  }
  const DialogueDef* graph = find_dialogue(npc->dialogue_id);
  if (graph == nullptr) {
    throw Error("unknown dialogue: " + npc->dialogue_id);
  }
  const DialogueNode* node = nullptr;
  for (const DialogueNode& candidate : graph->nodes) {
    if (candidate.id == node_id) {
      node = &candidate;
      break;
    }
  }
  if (node == nullptr) {
    throw Error("unknown dialogue node: " + node_id);
  }
  if (mode_ == PlayMode::Combat) {
    close_dialogue();
    return;
  }
  narrative_.dialogue.active = true;
  narrative_.dialogue.node_id = node_id;
  apply_dialogue_effects(actor, node->effects);
  if (!narrative_.dialogue.active || mode_ == PlayMode::Combat) {
    close_dialogue();
    return;
  }
  refresh_dialogue_view(actor);
}

void Encounter::start_quest(const std::string& quest_id) {
  const QuestDef* quest = find_quest(quest_id);
  if (quest == nullptr) {
    throw Error("unknown quest: " + quest_id);
  }
  QuestProgress& progress = narrative_.quests[quest->id];
  if (progress.status == "complete" || progress.status == "active") {
    return;
  }
  progress.quest_id = quest->id;
  progress.status = "active";
  if (progress.stage_id.empty() && !quest->stages.empty()) {
    progress.stage_id = quest->stages.front().id;
  }
  log_line("Quest started: " + quest->name);
  emit_runtime_signal("party.quest_started", quest->id);
  refresh_collect_objectives();
  refresh_flag_objectives();
}

void Encounter::advance_quest(const std::string& quest_id) {
  const QuestDef* quest = find_quest(quest_id);
  if (quest == nullptr) {
    throw Error("unknown quest: " + quest_id);
  }
  QuestProgress& progress = narrative_.quests[quest->id];
  if (progress.status != "active") {
    start_quest(quest->id);
  }
  const QuestStage* stage = current_stage(*quest, progress);
  if (stage == nullptr) {
    return;
  }
  std::size_t index = 0;
  for (; index < quest->stages.size(); ++index) {
    if (quest->stages[index].id == stage->id) {
      break;
    }
  }
  if (index + 1 < quest->stages.size()) {
    progress.stage_id = quest->stages[index + 1].id;
    progress.objectives.clear();
    log_line("Quest advanced: " + quest->name);
    emit_runtime_signal("party.quest_advanced", quest->id, progress.stage_id);
  } else {
    progress.status = "complete";
    log_line("Quest complete: " + quest->name);
    emit_runtime_signal("party.quest_completed", quest->id);
    Actor* talker = find_actor(narrative_.dialogue.initiator_actor_id);
    apply_dialogue_effects(talker != nullptr ? *talker : *find_actor(leader_id_), stage->effects);
  }
}

void Encounter::bump_objective(const std::string& kind, const std::string& target) {
  for (auto& entry : narrative_.quests) {
    QuestProgress& progress = entry.second;
    if (progress.status != "active") {
      continue;
    }
    const QuestDef* quest = find_quest(progress.quest_id);
    if (quest == nullptr) {
      continue;
    }
    const QuestStage* stage = current_stage(*quest, progress);
    if (stage == nullptr) {
      continue;
    }
    for (const QuestObjective& objective : stage->objectives) {
      if (lower_copy(objective.kind) != lower_copy(kind)) {
        continue;
      }
      if (!objective.target.empty() && lower_copy(objective.target) != lower_copy(target) &&
          objective.target != target) {
        continue;
      }
      progress.objectives[objective.id] += 1;
    }
  }
  maybe_advance_quests(nullptr);
}

void Encounter::refresh_collect_objectives() {
  for (auto& entry : narrative_.quests) {
    QuestProgress& progress = entry.second;
    if (progress.status != "active") {
      continue;
    }
    const QuestDef* quest = find_quest(progress.quest_id);
    if (quest == nullptr) {
      continue;
    }
    const QuestStage* stage = current_stage(*quest, progress);
    if (stage == nullptr) {
      continue;
    }
    for (const QuestObjective& objective : stage->objectives) {
      if (lower_copy(objective.kind) != "collect") {
        continue;
      }
      int have = 0;
      for (const Actor& actor : actors_) {
        if (actor.side != Side::Party) {
          continue;
        }
        for (const ItemStack& stack : actor.inventory.items) {
          if (lower_copy(stack.item_id) == lower_copy(objective.target)) {
            have += stack.quantity;
          }
        }
      }
      progress.objectives[objective.id] = have;
    }
  }
  maybe_advance_quests(nullptr);
}

void Encounter::refresh_flag_objectives() {
  for (auto& entry : narrative_.quests) {
    QuestProgress& progress = entry.second;
    if (progress.status != "active") {
      continue;
    }
    const QuestDef* quest = find_quest(progress.quest_id);
    if (quest == nullptr) {
      continue;
    }
    const QuestStage* stage = current_stage(*quest, progress);
    if (stage == nullptr) {
      continue;
    }
    for (const QuestObjective& objective : stage->objectives) {
      if (lower_copy(objective.kind) != "flag") {
        continue;
      }
      auto found = narrative_.flags.find(objective.target);
      progress.objectives[objective.id] =
          found != narrative_.flags.end() && flag_truthy(found->second) ? 1 : 0;
    }
  }
  maybe_advance_quests(nullptr);
}

void Encounter::maybe_advance_quests(Actor* actor) {
  (void)actor;
  if (advancing_quests_) {
    return;
  }
  advancing_quests_ = true;
  bool progressed = true;
  int guard = 0;
  while (progressed && guard < 8) {
    progressed = false;
    ++guard;
    std::vector<std::string> ready;
    for (auto& entry : narrative_.quests) {
      QuestProgress& progress = entry.second;
      if (progress.status != "active") {
        continue;
      }
      const QuestDef* quest = find_quest(progress.quest_id);
      if (quest == nullptr) {
        continue;
      }
      const QuestStage* stage = current_stage(*quest, progress);
      if (stage == nullptr) {
        continue;
      }
      bool done = !stage->objectives.empty();
      for (const QuestObjective& objective : stage->objectives) {
        const int have = progress.objectives[objective.id];
        if (have < objective.count) {
          done = false;
          break;
        }
      }
      if (stage->objectives.empty()) {
        done = false;
      }
      if (done) {
        ready.push_back(progress.quest_id);
      }
    }
    for (const std::string& quest_id : ready) {
      const QuestDef* quest = find_quest(quest_id);
      QuestProgress& progress = narrative_.quests[quest_id];
      const QuestStage* stage = quest == nullptr ? nullptr : current_stage(*quest, progress);
      if (quest == nullptr || stage == nullptr) {
        continue;
      }
      std::size_t index = 0;
      for (; index < quest->stages.size(); ++index) {
        if (quest->stages[index].id == stage->id) {
          break;
        }
      }
      Actor* talker = find_actor(narrative_.dialogue.initiator_actor_id);
      if (talker == nullptr) {
        talker = find_actor(leader_id_);
      }
      if (index + 1 < quest->stages.size()) {
        progress.stage_id = quest->stages[index + 1].id;
        progress.objectives.clear();
        log_line("Quest advanced: " + quest->name);
        if (talker != nullptr) {
          apply_dialogue_effects(*talker, stage->effects);
        }
      } else {
        progress.status = "complete";
        log_line("Quest complete: " + quest->name);
        if (talker != nullptr) {
          apply_dialogue_effects(*talker, stage->effects);
        }
      }
      progressed = true;
    }
    for (auto& entry : narrative_.quests) {
      QuestProgress& progress = entry.second;
      if (progress.status != "active") {
        continue;
      }
      const QuestDef* quest = find_quest(progress.quest_id);
      if (quest == nullptr) {
        continue;
      }
      const QuestStage* stage = current_stage(*quest, progress);
      if (stage == nullptr) {
        continue;
      }
      for (const QuestObjective& objective : stage->objectives) {
        if (lower_copy(objective.kind) == "collect") {
          int have = 0;
          for (const Actor& member : actors_) {
            if (member.side != Side::Party) {
              continue;
            }
            for (const ItemStack& stack : member.inventory.items) {
              if (lower_copy(stack.item_id) == lower_copy(objective.target)) {
                have += stack.quantity;
              }
            }
          }
          progress.objectives[objective.id] = have;
        } else if (lower_copy(objective.kind) == "flag") {
          auto found = narrative_.flags.find(objective.target);
          progress.objectives[objective.id] =
              found != narrative_.flags.end() && flag_truthy(found->second) ? 1 : 0;
        }
      }
    }
  }
  advancing_quests_ = false;
}

void Encounter::note_room_entered(const std::string& room_id) {
  bump_objective("reach", room_id);
}

void Encounter::note_kill(const std::string& actor_id) {
  bump_objective("kill", actor_id);
  const Actor* actor = find_actor(actor_id);
  if (actor != nullptr) {
    bump_objective("kill", actor->content_id);
  }
}

IntentResult Encounter::resolve_start_dialogue(Actor& actor, const Intent& intent) {
  if (mode_ == PlayMode::Combat || actor.in_combat) {
    return reject("dialogue is only available outside initiative");
  }
  if (narrative_.dialogue.active) {
    return reject("a conversation is already open");
  }
  Actor* npc = find_actor(intent.target_id);
  if (npc == nullptr || !npc->is_npc) {
    return reject("that is not an NPC");
  }
  if (npc->side == Side::Enemy || lower_copy(npc->disposition) == "hostile") {
    return reject("that NPC will not talk");
  }
  if (!npc->alive() || npc->hp <= 0) {
    return reject("that NPC cannot talk");
  }
  if (npc->ambient && npc->dialogue_id.empty()) {
    return reject("that NPC is not speaking");
  }
  if (npc->dialogue_id.empty()) {
    return reject("that NPC has no dialogue");
  }
  if (grid_distance_feet(actor.position, npc->position) > 15) {
    return reject("the NPC is too far away");
  }
  const DialogueDef* graph = find_dialogue(npc->dialogue_id);
  if (graph == nullptr) {
    return reject("unknown dialogue");
  }
  narrative_.dialogue = DialogueView{};
  narrative_.dialogue.active = true;
  narrative_.dialogue.npc_id = npc->id;
  narrative_.dialogue.initiator_actor_id = actor.id;
  narrative_.dialogue.initiator_player_id =
      intent.player_id.empty() ? actor.control.player_id : intent.player_id;
  narrative_.npcs[npc->id].talked = true;
  narrative_.npcs[npc->id].id = npc->id;
  log_line(actor.name + " talks with " + npc->name);
  GameplayEvent event;
  event.key = "dialogue_open";
  event.source_id = actor.id;
  event.target_id = npc->id;
  event.x_feet = npc->world.x;
  event.y_feet = npc->world.y;
  emit_gameplay(std::move(event));
  enter_dialogue_node(actor, graph->start);
  bump_objective("talk", npc->id);
  bump_objective("talk", npc->content_id);
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_choose_dialogue(Actor& actor, const Intent& intent) {
  if (!narrative_.dialogue.active) {
    return reject("no conversation is open");
  }
  if (!narrative_.dialogue.initiator_player_id.empty() && !intent.player_id.empty() &&
      intent.player_id != narrative_.dialogue.initiator_player_id) {
    return reject("only the initiating player can choose");
  }
  if (actor.id != narrative_.dialogue.initiator_actor_id) {
    return reject("only the initiating character can choose");
  }
  Actor* npc = find_actor(narrative_.dialogue.npc_id);
  if (npc == nullptr) {
    return reject("the NPC is gone");
  }
  const DialogueDef* graph = find_dialogue(npc->dialogue_id);
  if (graph == nullptr) {
    return reject("unknown dialogue");
  }
  const DialogueNode* node = nullptr;
  for (const DialogueNode& candidate : graph->nodes) {
    if (candidate.id == narrative_.dialogue.node_id) {
      node = &candidate;
      break;
    }
  }
  if (node == nullptr) {
    return reject("unknown dialogue node");
  }
  const DialogueResponse* chosen = nullptr;
  for (const DialogueResponse& response : node->responses) {
    if (response.id == intent.action_id) {
      chosen = &response;
      break;
    }
  }
  if (chosen == nullptr) {
    return reject("unknown dialogue response");
  }
  if (!evaluate_conditions(chosen->conditions, actor, narrative_, *this)) {
    return reject("that response is not available");
  }
  apply_dialogue_effects(actor, chosen->effects);
  std::string next = chosen->next;
  if (chosen->check.present) {
    CheckRequest request;
    request.scores = actor.abilities;
    request.ability = parse_ability(!chosen->check.ability.empty()
                                        ? chosen->check.ability
                                        : skill_ability(chosen->check.skill));
    request.dc = chosen->check.dc;
    request.level = actor.level;
    request.proficient = !chosen->check.skill.empty() && [&]() {
      for (const std::string& skill : actor.skills) {
        if (lower_copy(skill) == lower_copy(chosen->check.skill)) {
          return true;
        }
      }
      return false;
    }();
    request.source_id = actor.id;
    const CheckResult rolled = ability_check(dice_, request, bus_);
    const std::string label =
        chosen->check.skill.empty() ? chosen->check.ability : chosen->check.skill;
    narrative_.dialogue.last_check = actor.name + " " + label + " " +
                                     std::to_string(rolled.total) + " vs DC " +
                                     std::to_string(rolled.dc) +
                                     (rolled.success ? " success" : " failure");
    log_line(narrative_.dialogue.last_check);
    next = rolled.success ? chosen->success : chosen->failure;
  }
  if (!narrative_.dialogue.active || mode_ == PlayMode::Combat) {
    close_dialogue();
    IntentResult result;
    result.ok = true;
    return result;
  }
  enter_dialogue_node(actor, next);
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_end_dialogue(Actor& actor, const Intent& intent) {
  (void)actor;
  (void)intent;
  if (!narrative_.dialogue.active) {
    return reject("no conversation is open");
  }
  close_dialogue();
  IntentResult result;
  result.ok = true;
  return result;
}

}  // namespace hexcore

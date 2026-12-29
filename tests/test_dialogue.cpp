// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/actor.hpp"
#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/narrative.hpp"

#include <filesystem>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_dialogue() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const DialogueDef pell = load_dialogue_file(root + "/tests/fixtures/briarwatch_manor/dialogue/pell.yaml",
                                              root + "/schemas/v1/dialogue.schema.yaml");
  CHECK_EQ(pell.start, "greet");
  CHECK(pell.nodes.size() >= 4u);
  validate_dialogue_reachability(pell);

  CHECK_THROWS(load_dialogue_yaml(
      "schema_version: 1\nid: broken\nstart: missing\nnodes:\n  - id: greet\n    text: Hi\n    responses:\n      - id: bye\n        text: Bye\n        next: nowhere\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  start: string\n  nodes: seq\n"));
  const auto broken = try_load_dialogue_yaml(
      "schema_version: 1\nid: broken\nstart: missing\nnodes:\n  - id: greet\n    text: Hi\n    responses:\n      - id: bye\n        text: Bye\n        next: nowhere\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  start: string\n  nodes: seq\n");
  CHECK(!broken.has_value());

  const NpcDef npc = load_npc_file(root + "/tests/fixtures/briarwatch_manor/npcs/pell.yaml",
                                   root + "/schemas/v1/npc.schema.yaml",
                                   root + "/schemas/v1/creature.schema.yaml", root + "/data");
  CHECK_EQ(npc.name, "Pell");
  CHECK(npc.disposition == Disposition::Friendly);
  CHECK(!npc.model.empty());
  CHECK(!npc.ambient);
  CHECK(npc.pose.empty());

  const NpcDef patron = load_npc_yaml(
      "schema_version: 1\nid: mothwick.npc.patron\nname: Patron\ndisposition: neutral\nambient: true\npose: sit\nfacing: 180\n",
      "schema_version: 1\nkind: npc\nrequired:\n  schema_version: int\n  id: string\n  name: string\n  disposition: string\noptional:\n  ambient: bool\n  pose: string\n  facing: int\n");
  CHECK(patron.ambient);
  CHECK_EQ(patron.pose, "sit");
  CHECK_EQ(patron.facing, 180);

  const QuestDef quest = load_quest_file(root + "/tests/fixtures/briarwatch_manor/quests/west_gallery.yaml",
                                         root + "/schemas/v1/quest.schema.yaml");
  CHECK_EQ(quest.stages.size(), 3u);

  DiceEngine dice(42);
  Encounter encounter(dice);
  CampaignSession session(dice, encounter);
  session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK(encounter.find_actor("pell") != nullptr);
  CHECK_EQ(std::string(side_name_for(*encounter.find_actor("pell"))), "npc");
  CHECK(encounter.find_actor("cleric") != nullptr);

  Actor& cleric = *encounter.find_actor("cleric");
  NarrativeState narrative = encounter.narrative();
  DialogueCondition persuasion;
  persuasion.kind = "skill";
  persuasion.key = "persuasion";
  CHECK(evaluate_condition(persuasion, cleric, narrative, encounter));
  DialogueCondition fighter_class;
  fighter_class.kind = "class";
  fighter_class.key = "cleric";
  CHECK(evaluate_condition(fighter_class, cleric, narrative, encounter));
  DialogueCondition cha;
  cha.kind = "ability";
  cha.key = "cha";
  cha.min = 12;
  cha.has_min = true;
  CHECK(evaluate_condition(cha, cleric, narrative, encounter));
  DialogueCondition missing_flag;
  missing_flag.kind = "flag";
  missing_flag.key = "pell_trusted";
  CHECK(!evaluate_condition(missing_flag, cleric, narrative, encounter));

  Intent talk;
  talk.type = IntentType::StartDialogue;
  talk.actor_id = "cleric";
  talk.target_id = "pell";
  talk.player_id = "player-1";
  CHECK(session.submit(talk).ok);
  CHECK(encounter.dialogue().active);
  bool saw_check = false;
  for (const DialogueViewResponse& response : encounter.dialogue().responses) {
    if (response.id == "persuade_key") {
      saw_check = response.has_check;
      CHECK_EQ(response.dc, 11);
    }
  }
  CHECK(saw_check);

  const std::size_t rolls_before = dice.log().size();
  Intent choose;
  choose.type = IntentType::ChooseDialogue;
  choose.actor_id = "cleric";
  choose.action_id = "persuade_key";
  choose.player_id = "player-1";
  CHECK(session.submit(choose).ok);
  CHECK(dice.log().size() > rolls_before);
  const std::string first_check = encounter.dialogue().last_check;
  CHECK(!first_check.empty());

  DiceEngine dice_b(42);
  Encounter encounter_b(dice_b);
  CampaignSession session_b(dice_b, encounter_b);
  session_b.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK(session_b.submit(talk).ok);
  CHECK(session_b.submit(choose).ok);
  CHECK_EQ(encounter_b.dialogue().last_check, first_check);

  int guard = 0;
  while (!find_stack_by_item(encounter.find_actor("cleric")->inventory, "manor_key") &&
         guard < 8) {
    if (encounter.dialogue().node_id == "refused") {
      Intent retry;
      retry.type = IntentType::ChooseDialogue;
      retry.actor_id = "cleric";
      retry.action_id = "retry";
      retry.player_id = "player-1";
      CHECK(session.submit(retry).ok);
    }
    CHECK(session.submit(choose).ok);
    ++guard;
  }
  CHECK(find_stack_by_item(encounter.find_actor("cleric")->inventory, "manor_key") != nullptr);
  CHECK(encounter.narrative().flags.count("pell_trusted") == 1);
  auto quest_progress = encounter.narrative().quests.find("briarwatch.quest.west_gallery");
  CHECK(quest_progress != encounter.narrative().quests.end());
  CHECK_EQ(quest_progress->second.status, "complete");
  CHECK(!session.door_states().at("dining_to_gallery").locked);

  const std::string v2 =
      "{\"version\":2,\"campaign_id\":\"hexcore.campaign.briarwatch_manor\","
      "\"current_room\":\"entry_hall\",\"cleared_encounters\":[],\"doors\":[],"
      "\"party\":[{\"id\":\"fighter\",\"name\":\"Human Fighter\",\"hp\":28,\"max_hp\":28,"
      "\"xp\":0,\"level\":3,\"slots_remaining\":[],\"second_wind_available\":true,"
      "\"action_surge_available\":true,\"arcane_recovery_available\":false,"
      "\"channel_divinity_remaining\":0,\"hit_dice_remaining\":3}],\"room_enemy_hp\":{}}";
  const CampaignSave migrated = campaign_save_from_json(v2);
  CHECK_EQ(migrated.version, 7);
  CHECK(migrated.flags.empty());
  CHECK(migrated.quests.empty());
  CHECK(migrated.npcs.empty());

  const std::string save_path =
      (std::filesystem::temp_directory_path() / "hexcore_dialogue_save.json").string();
  session.save_to_file(save_path);
  const CampaignSave saved = load_campaign_save_file(save_path);
  CHECK_EQ(saved.version, 7);
  CHECK(!saved.flags.empty());
  CHECK(!saved.quests.empty());
  CHECK(!saved.npcs.empty());

  DiceEngine dice_c(7);
  Encounter encounter_c(dice_c);
  CampaignSession loaded(dice_c, encounter_c);
  loaded.continue_from_save(root + "/data", "srd51/campaigns/briarwatch_manor.yaml", save_path);
  CHECK(find_stack_by_item(encounter_c.find_actor("cleric")->inventory, "manor_key") != nullptr);
  CHECK_EQ(encounter_c.narrative().quests.at("briarwatch.quest.west_gallery").status, "complete");
  CHECK(!loaded.door_states().at("dining_to_gallery").locked);
  CHECK_EQ(encounter_c.find_actor("pell")->disposition, "friendly");

  DiceEngine dice_d(3);
  Encounter encounter_d(dice_d);
  CampaignSession hostile_session(dice_d, encounter_d);
  hostile_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK(hostile_session.submit(talk).ok);
  Intent threaten;
  threaten.type = IntentType::ChooseDialogue;
  threaten.actor_id = "cleric";
  threaten.action_id = "threaten";
  threaten.player_id = "player-1";
  CHECK(hostile_session.submit(threaten).ok);
  CHECK_EQ(encounter_d.find_actor("pell")->disposition, "hostile");
  CHECK(encounter_d.find_actor("pell")->side == Side::Enemy);
  CHECK(encounter_d.combat_active());
  CHECK(!encounter_d.dialogue().active);

  DiceEngine dice_e(5);
  Encounter encounter_e(dice_e);
  CampaignSession greet_session(dice_e, encounter_e);
  greet_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK(greet_session.submit(talk).ok);
  int started_logs = 0;
  for (const CombatLogLine& line : encounter_e.combat_log()) {
    if (line.text.find("Quest started") != std::string::npos) {
      ++started_logs;
    }
  }
  CHECK_EQ(started_logs, 1);
  Intent story;
  story.type = IntentType::ChooseDialogue;
  story.actor_id = "cleric";
  story.action_id = "ask_work";
  story.player_id = "player-1";
  CHECK(greet_session.submit(story).ok);
  Intent back;
  back.type = IntentType::ChooseDialogue;
  back.actor_id = "cleric";
  back.action_id = "back";
  back.player_id = "player-1";
  CHECK(greet_session.submit(back).ok);
  started_logs = 0;
  for (const CombatLogLine& line : encounter_e.combat_log()) {
    if (line.text.find("Quest started") != std::string::npos) {
      ++started_logs;
    }
  }
  CHECK_EQ(started_logs, 1);

  bool saw_key_name = false;
  bool saw_xp_log = false;
  for (const CombatLogLine& line : encounter.combat_log()) {
    if (line.text.find("Briarwatch Iron Key") != std::string::npos) {
      saw_key_name = true;
    }
    if (line.text.find("The party earns 50 XP (16 each)") != std::string::npos) {
      saw_xp_log = true;
    }
  }
  CHECK(saw_key_name);
  CHECK(saw_xp_log);
  CHECK_EQ(encounter.find_actor("cleric")->xp, xp_for_level(encounter.find_actor("cleric")->level) + 16);
  CHECK_EQ(encounter.find_actor("fighter")->xp, xp_for_level(encounter.find_actor("fighter")->level) + 16);

  DiceEngine dice_each(7);
  Encounter each_encounter(dice_each);
  each_encounter.load_from_data_root(root + "/data", "srd51/encounters/sample_xp_each.yaml");
  each_encounter.start_exploration();
  Intent each_talk;
  each_talk.type = IntentType::StartDialogue;
  each_talk.actor_id = "cleric";
  each_talk.target_id = "xp_clerk";
  each_talk.player_id = "player-1";
  CHECK(each_encounter.submit(each_talk).ok);
  Intent each_take;
  each_take.type = IntentType::ChooseDialogue;
  each_take.actor_id = "cleric";
  each_take.action_id = "take_xp";
  each_take.player_id = "player-1";
  CHECK(each_encounter.submit(each_take).ok);
  bool saw_each_log = false;
  for (const CombatLogLine& line : each_encounter.combat_log()) {
    if (line.text.find("Each party member gains 50 XP") != std::string::npos) {
      saw_each_log = true;
    }
  }
  CHECK(saw_each_log);
  CHECK_EQ(each_encounter.find_actor("cleric")->xp,
           xp_for_level(each_encounter.find_actor("cleric")->level) + 50);
  CHECK_EQ(each_encounter.find_actor("fighter")->xp,
           xp_for_level(each_encounter.find_actor("fighter")->level) + 50);
  CHECK_EQ(each_encounter.find_actor("wizard")->xp,
           xp_for_level(each_encounter.find_actor("wizard")->level) + 50);

  const std::string schema =
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  start: string\n  nodes: seq\noptional:\n  speaker_pitches: map\n  timing: map\n";
  const DialogueDef presented = load_dialogue_yaml(
      "schema_version: 1\nid: presented\nstart: greet\nspeaker_pitches:\n  Guide: 0.9\ntiming:\n  chars_per_second: 80\nnodes:\n  - id: greet\n    speaker: Guide\n    text: 'Hi, [wave]friend[/wave].'\n    voice: res://voice.ogg\n",
      schema);
  CHECK_EQ(presented.nodes[0].voice, "res://voice.ogg");
  CHECK(presented.speaker_pitches.at("Guide") < 1.0f);
  const ParsedDialogue parsed =
      parse_dialogue_text(presented.nodes[0].text, presented.timing);
  CHECK_EQ(parsed.text, "Hi, friend.");
  CHECK_EQ(parsed.effects.size(), parsed.times.size());
  CHECK_EQ(parsed.effects[0], 0);
  CHECK_EQ(parsed.effects[4], 1);
  CHECK(parsed.times[3] - parsed.times[2] > 0.05f);
  const ParsedDialogue plain = parse_dialogue_text("[Note] Wait... yes");
  CHECK_EQ(plain.text, "[Note] Wait... yes");
  CHECK_THROWS(parse_dialogue_text("[shake]broken"));
  CHECK_THROWS(parse_dialogue_text("[wave]wrong[/shake]"));
}

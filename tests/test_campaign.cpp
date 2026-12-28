// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/error.hpp"
#include "hexcore/initiative.hpp"
#include "hexcore/vision.hpp"

#include <filesystem>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_campaign() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const std::string schema = root + "/schemas/v1/campaign.schema.yaml";

  const CampaignDef manor = load_campaign_file(
      root + "/tests/fixtures/briarwatch_manor/campaigns/briarwatch_manor.yaml", schema);
  CHECK_EQ(manor.id, "hexcore.campaign.briarwatch_manor");
  CHECK_EQ(manor.start_room, "entry_hall");
  CHECK(manor.rooms.size() >= 5u);
  CHECK(manor.rooms.size() <= 8u);
  CHECK(manor.doors.size() >= 4u);
  CHECK_EQ(manor.doors[0].from_room, "entry_hall");
  CHECK_EQ(manor.doors[0].to_room, "dining_hall");
  CHECK(!manor.doors[0].locked);
  CHECK(!manor.doors[0].closed);
  CHECK(!manor.rooms[1].entries.empty());

  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":3,\"level\":3}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":21}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3},{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"inventory\":{\"items\":[{\"instance_id\":\"item-1\",\"item_id\":\"longsword\",\"quantity\":-1}]}}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"npcs\":[{\"id\":\"pell\",\"hp\":-3,\"disposition\":\"friendly\"}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"room_enemy_hp\":{\"entry_hall\":{\"skeleton\":-22}}}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"quests\":[{\"id\":\"briarwatch.quest.west_gallery\",\"status\":\"banana\"}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"npcs\":[{\"id\":\"pell\",\"hp\":4,\"disposition\":\"banana\"}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"slots_remaining\":[-1]}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"inventory\":{\"items\":[{\"instance_id\":\"item-1\",\"item_id\":\"longsword\",\"quantity\":1}],\"equipped\":{\"main_hand\":\"item-999\"}}}]}"));
  CHECK_THROWS(campaign_save_from_json(std::string(20000, '[') + std::string(20000, ']')));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"slots_remaining\":[0,0,0,0,0,0,0,0,0,0,0,0]}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"inventory\":{\"next_instance\":2000000000,\"items\":[]}}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"sheet\":{\"name\":\"broken\"}}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"sheet\":[]}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"sheet\":\"banana\"}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"sheet\":3}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"sheet\":{}}]}"));
  CHECK_THROWS(campaign_save_from_json(
      "{\"version\":3,\"current_room\":\"entry_hall\",\"party\":[{\"id\":\"fighter\",\"hp\":4,\"max_hp\":10,\"level\":3,\"sheet\":{\"name\":1,\"race\":\"human\",\"class\":\"fighter\",\"level\":1,\"base_abilities\":{\"str\":15,\"dex\":14,\"con\":13,\"int\":8,\"wis\":12,\"cha\":10},\"abilities\":{\"str\":16,\"dex\":14,\"con\":13,\"int\":8,\"wis\":12,\"cha\":10}}}]}"));
  {
    const std::string nested_ok =
        std::string("{\"version\":3,\"current_room\":\"entry_hall\",\"nested\":") + std::string(256, '[') +
        "0" + std::string(256, ']') + "}";
    try {
      (void)campaign_save_from_json(nested_ok);
    } catch (const hexcore::Error& ex) {
      CHECK(std::string(ex.what()).find("nesting exceeds") == std::string::npos);
    } catch (...) {
    }
  }

  CHECK_THROWS(load_campaign_yaml(
      "schema_version: 1\nid: broken\nname: Broken\nstart_room: hall\nrooms: []\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  name: string\n  start_room: string\n  rooms: seq\n  doors: seq\n"));
  CHECK_THROWS(load_campaign_yaml(
      "schema_version: 1\nid: bad\nname: Bad\nstart_room: missing\nrooms:\n  - id: hall\n    encounter: srd51/encounters/manor_entry_hall.yaml\ndoors: []\n",
      schema));
  CHECK_THROWS(load_campaign_yaml(
      "schema_version: 1\nid: bad\nname: Bad\nstart_room: hall\nrooms:\n  - id: hall\n    encounter: srd51/encounters/manor_entry_hall.yaml\n    entries:\n      - id: from_dining\n        x: 3\n        y: 10\ndoors:\n  - id: hall_to_dining\n    from_room: hall\n    to_room: gallery\n    to_entry: from_hall\n    cells:\n      - [3, 11]\n",
      schema));

  DiceEngine dice(11);
  Encounter encounter(dice);
  CampaignSession session(dice, encounter);
  session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK_EQ(session.current_room(), "entry_hall");
  CHECK_EQ(encounter.encounter_id(), "hexcore.encounter.manor_entry_hall");
  CHECK(encounter.find_actor("cleric") != nullptr);
  bool cleric_has_shield = false;
  bool cleric_has_faith = false;
  for (const std::string& spell : encounter.find_actor("cleric")->spellcasting.spells) {
    if (spell == "srd51.shield") {
      cleric_has_shield = true;
    }
    if (spell == "srd51.shield_of_faith") {
      cleric_has_faith = true;
    }
  }
  CHECK(!cleric_has_shield);
  CHECK(cleric_has_faith);
  bool wizard_has_shield = false;
  for (const std::string& spell : encounter.find_actor("wizard")->spellcasting.spells) {
    if (spell == "srd51.shield") {
      wizard_has_shield = true;
    }
  }
  CHECK(wizard_has_shield);

  {
    CampaignSave bad_slots = session.capture_save();
    for (PartySaveRecord& member : bad_slots.party) {
      if (member.id == "wizard") {
        member.slots_remaining.assign(12, 0);
      }
    }
    CHECK_THROWS(session.apply_save(bad_slots));
  }

  encounter.set_hp_for_test("fighter", 17);
  encounter.find_actor("wizard")->slots_remaining = {1, 0};
  encounter.find_actor("fighter")->second_wind_available = false;

  Intent walk;
  walk.type = IntentType::ExploreMove;
  walk.actor_id = "fighter";
  walk.player_id = "player-1";
  walk.world_destination = true;
  walk.dest_x_feet = 2.5f;
  walk.dest_y_feet = 32.5f;
  CHECK(session.submit(walk).ok);
  for (int i = 0; i < 40 && session.current_room() == "entry_hall"; ++i) {
    session.advance_exploration(0.35f);
  }
  CHECK_EQ(session.current_room(), "dining_hall");
  CHECK_EQ(encounter.map_scene(), "res://maps/manor_dining_hall.tscn");
  CHECK_EQ(encounter.find_actor("fighter")->hp, 17);
  CHECK(!encounter.find_actor("fighter")->second_wind_available);

  // Staying put after arriving in dining_hall must not bounce back to entry_hall.
  for (int i = 0; i < 6; ++i) {
    session.advance_exploration(0.35f);
  }
  CHECK_EQ(session.current_room(), "dining_hall");
  CHECK(!session.current_room_name().empty());

  // Runtime blocked cells block movement in the core map without blocking occupied cells.
  const GridPos wall_cell{6, 6};
  const GridPos fighter_cell = encounter.find_actor("fighter")->position;
  session.add_blocked_cells({wall_cell, fighter_cell});
  CHECK(encounter.map().is_blocked(wall_cell));
  CHECK(!encounter.map().is_blocked(fighter_cell));

  const std::string save_path =
      (std::filesystem::temp_directory_path() / "hexcore_campaign_roundtrip.json").string();
  session.save_to_file(save_path);
  const CampaignSave saved = load_campaign_save_file(save_path);
  CHECK_EQ(saved.version, 7);
  CHECK_EQ(saved.current_room, "dining_hall");
  CHECK(!saved.party.empty());
  bool found_fighter = false;
  for (const PartySaveRecord& member : saved.party) {
    if (member.id == "fighter") {
      found_fighter = true;
      CHECK_EQ(member.hp, 17);
      CHECK_EQ(member.level, 3);
      CHECK(!member.second_wind_available);
    }
  }
  CHECK(found_fighter);

  DiceEngine dice_b(11);
  Encounter encounter_b(dice_b);
  CampaignSession loaded(dice_b, encounter_b);
  loaded.continue_from_save(root + "/data", "srd51/campaigns/briarwatch_manor.yaml", save_path);
  CHECK_EQ(loaded.current_room(), "dining_hall");
  CHECK_EQ(encounter_b.find_actor("fighter")->hp, 17);
  CHECK_EQ(encounter_b.map_scene(), "res://maps/manor_dining_hall.tscn");

  Intent back;
  back.type = IntentType::ExploreMove;
  back.actor_id = "fighter";
  back.player_id = "player-1";
  back.world_destination = true;
  back.dest_x_feet = 77.5f;
  back.dest_y_feet = 52.5f;
  CHECK(loaded.submit(back).ok);
  for (int i = 0; i < 40 && loaded.current_room() == "dining_hall"; ++i) {
    loaded.advance_exploration(0.35f);
    int guard = 0;
    while (encounter_b.combat_active() && guard < 80) {
      const Actor* current = encounter_b.current_actor();
      if (current != nullptr && current->side == Side::Enemy) {
        encounter_b.run_ai_if_needed();
      } else if (current != nullptr) {
        Intent attack;
        attack.type = IntentType::Attack;
        attack.actor_id = current->id;
        for (const Actor& actor : encounter_b.actors()) {
          if (actor.side == Side::Enemy && actor.hp > 0) {
            attack.target_id = actor.id;
            break;
          }
        }
        if (!attack.target_id.empty()) {
          encounter_b.submit(attack);
        }
        Intent end;
        end.type = IntentType::EndTurn;
        end.actor_id = current->id;
        encounter_b.submit(end);
      }
      ++guard;
    }
    if (!encounter_b.combat_active() && loaded.current_room() == "dining_hall") {
      loaded.submit(back);
    }
  }
  CHECK_EQ(loaded.current_room(), "entry_hall");

  DiceEngine dice_c(3);
  Encounter combat(dice_c);
  CampaignSession combat_session(dice_c, combat);
  combat_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  combat.start();
  CHECK(combat.combat_active());
  combat.set_world_for_test("fighter", cell_center_feet(GridPos{0, 6}));
  combat_session.advance_exploration(0.35f);
  CHECK_EQ(combat_session.current_room(), "entry_hall");

  InitiativeEntry sample;
  sample.natural = 3;
  sample.dexterity_modifier = -2;
  sample.total = 1;
  CHECK_EQ(format_initiative_log("Dwarf Cleric", sample), "Dwarf Cleric initiative 3-2=1");
  sample.dexterity_modifier = 0;
  sample.natural = 11;
  sample.total = 11;
  CHECK_EQ(format_initiative_log("Human Fighter", sample), "Human Fighter initiative 11+0=11");

  CreationCatalog catalog =
      load_creation_catalog(root + "/data", root + "/schemas/v1", root + "/examples/rules.yaml");
  CreationDraft draft;
  draft.name = "Smoke Fighter";
  draft.race = "human";
  draft.class_id = "fighter";
  draft.background = "acolyte";
  draft.ability_method = AbilityMethod::StandardArray;
  draft.abilities.strength = 15;
  draft.abilities.dexterity = 14;
  draft.abilities.constitution = 13;
  draft.abilities.intelligence = 8;
  draft.abilities.wisdom = 12;
  draft.abilities.charisma = 10;
  draft.skills = {"athletics", "perception"};
  draft.fighting_style = "defense";
  draft.equipment_choices = {0, 0, 1, 0};
  CreationResult built = build_character(draft, catalog);
  CHECK(built.ok);
  const std::string sheet_json = sheet_to_json(built.sheet);
  CHECK_EQ(sheet_from_json(sheet_json).name, "Smoke Fighter");

  DiceEngine dice_sheet(11);
  Encounter encounter_sheet(dice_sheet);
  CampaignSession sheet_session(dice_sheet, encounter_sheet);
  sheet_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  encounter_sheet.replace_party_character("fighter", character_from_sheet(built.sheet, catalog));
  if (Actor* actor = encounter_sheet.find_actor("fighter"); actor != nullptr) {
    actor->hp = built.sheet.hp;
    actor->max_hp = built.sheet.max_hp;
    actor->xp = built.sheet.xp;
    actor->level = built.sheet.level;
  }
  sheet_session.remember_party_sheet("fighter", sheet_json);
  const std::string sheet_save_path =
      (std::filesystem::temp_directory_path() / "hexcore_created_party_save.json").string();
  sheet_session.save_to_file(sheet_save_path);
  const CampaignSave sheet_save = load_campaign_save_file(sheet_save_path);
  bool found_sheet = false;
  for (const PartySaveRecord& member : sheet_save.party) {
    if (member.id == "fighter") {
      found_sheet = true;
      CHECK(!member.sheet_json.empty());
      CHECK_EQ(sheet_from_json(member.sheet_json).name, "Smoke Fighter");
    }
  }
  CHECK(found_sheet);

  DiceEngine dice_sheet_b(11);
  Encounter encounter_sheet_b(dice_sheet_b);
  CampaignSession loaded_sheet(dice_sheet_b, encounter_sheet_b);
  loaded_sheet.continue_from_save(root + "/data", "srd51/campaigns/briarwatch_manor.yaml",
                                  sheet_save_path);
  CHECK_EQ(loaded_sheet.current_room(), "entry_hall");
  CHECK(encounter_sheet_b.find_actor("fighter") != nullptr);
}

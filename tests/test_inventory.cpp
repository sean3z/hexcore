// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/actor.hpp"
#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/inventory.hpp"

#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_inventory() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const ItemCatalog catalog =
      load_item_catalog(root + "/data", root + "/schemas/v1");
  CHECK(catalog.items.count("longsword") == 1);
  CHECK(catalog.items.count("chain_mail") == 1);
  CHECK(catalog.items.count("potion_of_healing") == 1);
  CHECK(catalog.loot_tables.count("srd51.loot.entry_hall_chest") == 1);

  const ItemDef& plate = catalog.items.at("plate");
  CHECK_EQ(plate.ac_base, 18);
  CHECK_EQ(plate.dex_cap, 0);
  CHECK_EQ(plate.strength_requirement, 15);
  CHECK(plate.stealth_disadvantage);

  const ItemDef& leather = catalog.items.at("leather_armor");
  CHECK_EQ(leather.ac_base, 11);
  CHECK_EQ(leather.dex_cap, -1);

  const ItemDef& scale = catalog.items.at("scale_mail");
  CHECK_EQ(scale.dex_cap, 2);

  Actor fighter;
  fighter.id = "fighter";
  fighter.is_pc = true;
  fighter.level = 3;
  fighter.abilities.strength = 16;
  fighter.abilities.dexterity = 14;
  fighter.armor_proficiencies = {"light", "medium", "heavy", "shields"};
  fighter.weapon_proficiencies = {"simple", "martial"};
  fighter.inventory = inventory_from_item_ids(
      {"chain_mail", "longsword", "shield", "leather_armor", "rapier"}, catalog);
  auto_equip(fighter.inventory, catalog);
  recompute_loadout(fighter, catalog, nullptr);
  CHECK_EQ(fighter.armor_class, 18);  // chain mail 16 + shield 2
  CHECK(!fighter.attacks.empty());
  CHECK_EQ(fighter.attacks.front().name, "Longsword");
  CHECK_EQ(fighter.attacks.front().bonus, 5);  // +3 str +2 prof
  CHECK(fighter.attacks.front().damage.find("1d8+3") != std::string::npos);

  const ItemStack* leather_stack = find_stack_by_item(fighter.inventory, "leather_armor");
  CHECK(leather_stack != nullptr);
  fighter.inventory.equipped.armor = leather_stack->instance_id;
  fighter.inventory.equipped.off_hand.clear();
  recompute_loadout(fighter, catalog, nullptr);
  CHECK_EQ(fighter.armor_class, 13);  // 11 + dex 2

  Actor wizard;
  wizard.id = "wizard";
  wizard.is_pc = true;
  wizard.level = 3;
  wizard.abilities.strength = 8;
  wizard.abilities.dexterity = 14;
  wizard.weapon_proficiencies = {"dagger", "quarterstaff"};
  wizard.inventory = inventory_from_item_ids({"dagger", "chain_mail"}, catalog);
  auto_equip(wizard.inventory, catalog);
  recompute_loadout(wizard, catalog, nullptr);
  CHECK_EQ(wizard.armor_class, 16);
  CHECK(!wizard.armor_proficient);
  CHECK(wizard.stealth_disadvantage);
  CHECK(!wizard.attacks.empty());
  CHECK(wizard.attacks.front().proficient);
  CHECK_EQ(wizard.attacks.front().bonus, 4);  // dagger finesse uses dex +2, prof +2

  Actor brute;
  brute.is_pc = true;
  brute.level = 1;
  brute.abilities.strength = 10;
  brute.abilities.dexterity = 10;
  brute.weapon_proficiencies = {"simple"};
  brute.inventory = inventory_from_item_ids({"longsword"}, catalog);
  auto_equip(brute.inventory, catalog);
  recompute_loadout(brute, catalog, nullptr);
  CHECK(!brute.attacks.empty());
  CHECK(!brute.attacks.front().proficient);
  CHECK_EQ(brute.attacks.front().bonus, 0);

  DiceEngine dice_a(99);
  DiceEngine dice_b(99);
  Inventory ids_a;
  Inventory ids_b;
  const LootTable& table = catalog.loot_tables.at("srd51.loot.entry_hall_chest");
  const auto loot_a = roll_loot_table(dice_a, table, ids_a);
  const auto loot_b = roll_loot_table(dice_b, table, ids_b);
  CHECK_EQ(loot_a.size(), loot_b.size());
  CHECK(loot_a.size() >= 3u);
  for (std::size_t i = 0; i < loot_a.size(); ++i) {
    CHECK_EQ(loot_a[i].item_id, loot_b[i].item_id);
    CHECK_EQ(loot_a[i].quantity, loot_b[i].quantity);
  }
  CHECK(!dice_a.log().empty());

  const std::string v1 =
      "{\"version\":1,\"campaign_id\":\"hexcore.campaign.briarwatch_manor\","
      "\"current_room\":\"entry_hall\",\"cleared_encounters\":[],\"doors\":[],"
      "\"party\":[{\"id\":\"fighter\",\"name\":\"Human Fighter\",\"hp\":28,\"max_hp\":28,"
      "\"xp\":0,\"level\":3,\"slots_remaining\":[],\"second_wind_available\":true,"
      "\"action_surge_available\":true,\"arcane_recovery_available\":false,"
      "\"channel_divinity_remaining\":0,\"hit_dice_remaining\":3}],\"room_enemy_hp\":{}}";
  const CampaignSave migrated = campaign_save_from_json(v1);
  CHECK_EQ(migrated.version, 7);
  CHECK(migrated.flags.empty());
  CHECK(migrated.quests.empty());
  CHECK(migrated.npcs.empty());
  CHECK_EQ(migrated.current_room, "entry_hall");
  CHECK_EQ(migrated.party.size(), 1u);

  DiceEngine dice(7);
  Encounter encounter(dice);
  CampaignSession session(dice, encounter);
  session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  CHECK(encounter.find_actor("fighter") != nullptr);
  CHECK_EQ(encounter.find_actor("fighter")->armor_class, 16);
  CHECK(!encounter.containers().empty());
  Intent open;
  open.type = IntentType::OpenContainer;
  open.actor_id = "fighter";
  open.target_id = "entry-chest";
  encounter.set_world_for_test("fighter", cell_center_feet(GridPos{2, 10}));
  encounter.find_actor("fighter")->position = GridPos{2, 10};
  CHECK(session.submit(open).ok);
  CHECK(encounter.find_container("entry-chest")->opened);
  Intent take;
  take.type = IntentType::TakeItem;
  take.actor_id = "fighter";
  take.target_id = "entry-chest";
  take.action_id = "all";
  CHECK(session.submit(take).ok);
  const ItemStack* shield = find_stack_by_item(encounter.find_actor("fighter")->inventory, "shield");
  CHECK(shield != nullptr);
  Intent equip;
  equip.type = IntentType::EquipItem;
  equip.actor_id = "fighter";
  equip.item_instance = shield->instance_id;
  equip.slot = "off_hand";
  CHECK(session.submit(equip).ok);
  CHECK_EQ(encounter.find_actor("fighter")->armor_class, 18);

  const std::string save_path =
      (std::filesystem::temp_directory_path() / "hexcore_inventory_save.json").string();
  session.save_to_file(save_path);
  const CampaignSave saved = load_campaign_save_file(save_path);
  CHECK_EQ(saved.version, 7);
  bool saved_inventory = false;
  for (const PartySaveRecord& member : saved.party) {
    if (member.id == "fighter") {
      saved_inventory = member.inventory_json.find("shield") != std::string::npos;
    }
  }
  CHECK(saved_inventory);

  DiceEngine dice_c(7);
  Encounter encounter_c(dice_c);
  CampaignSession loaded(dice_c, encounter_c);
  loaded.continue_from_save(root + "/data", "srd51/campaigns/briarwatch_manor.yaml", save_path);
  CHECK_EQ(encounter_c.find_actor("fighter")->armor_class, 18);

  DiceEngine dice_heal(21);
  Encounter heal(dice_heal);
  CampaignSession heal_session(dice_heal, heal);
  heal_session.start(root + "/data", "srd51/campaigns/briarwatch_manor.yaml");
  heal.set_world_for_test("fighter", cell_center_feet(GridPos{2, 10}));
  heal.find_actor("fighter")->position = GridPos{2, 10};
  Intent open_heal;
  open_heal.type = IntentType::OpenContainer;
  open_heal.actor_id = "fighter";
  open_heal.target_id = "entry-chest";
  CHECK(heal_session.submit(open_heal).ok);
  Intent take_heal;
  take_heal.type = IntentType::TakeItem;
  take_heal.actor_id = "fighter";
  take_heal.target_id = "entry-chest";
  take_heal.action_id = "all";
  CHECK(heal_session.submit(take_heal).ok);
  const ItemStack* potion =
      find_stack_by_item(heal.find_actor("fighter")->inventory, "potion_of_healing");
  CHECK(potion != nullptr);
  heal.set_hp_for_test("fighter", 10);
  const std::size_t log_before = dice_heal.log().size();
  Intent drink;
  drink.type = IntentType::UseItem;
  drink.actor_id = "fighter";
  drink.item_instance = potion->instance_id;
  drink.target_id = "fighter";
  CHECK(heal_session.submit(drink).ok);
  CHECK(dice_heal.log().size() > log_before);
  CHECK_EQ(dice_heal.log().back().notation, "2d4+2");
  const int healed = dice_heal.log().back().total;
  CHECK(healed >= 4 && healed <= 10);
  CHECK_EQ(heal.find_actor("fighter")->hp, 10 + healed);
  CHECK(find_stack_by_item(heal.find_actor("fighter")->inventory, "potion_of_healing") == nullptr);

  DiceEngine dice_fight(5);
  Encounter fight(dice_fight);
  fight.load_from_data_root(root + "/data", "srd51/encounters/manor_entry_hall.yaml");
  fight.start();
  fight.setup_single_player("player-1", "fighter");
  Actor* combat_fighter = fight.find_actor("fighter");
  CHECK(combat_fighter != nullptr);
  add_item(combat_fighter->inventory, catalog, "potion_of_healing", 1);
  fight.set_hp_for_test("fighter", 12);
  int guard = 0;
  while (fight.current_actor() != nullptr && fight.current_actor()->id != "fighter" && guard < 12) {
    Intent end;
    end.type = IntentType::EndTurn;
    end.actor_id = fight.current_actor()->id;
    fight.submit(end);
    ++guard;
  }
  CHECK(fight.current_actor() != nullptr);
  CHECK_EQ(fight.current_actor()->id, "fighter");
  CHECK(fight.find_actor("fighter")->action_available);
  const ItemStack* combat_potion =
      find_stack_by_item(fight.find_actor("fighter")->inventory, "potion_of_healing");
  CHECK(combat_potion != nullptr);
  Intent combat_drink;
  combat_drink.type = IntentType::UseItem;
  combat_drink.actor_id = "fighter";
  combat_drink.item_instance = combat_potion->instance_id;
  combat_drink.target_id = "fighter";
  CHECK(fight.submit(combat_drink).ok);
  CHECK(!fight.find_actor("fighter")->action_available);
  CHECK(fight.find_actor("fighter")->hp > 12);
  CHECK(find_stack_by_item(fight.find_actor("fighter")->inventory, "potion_of_healing") == nullptr);
  CHECK(!fight.submit(combat_drink).ok);

  const std::string item_schema_path = root + "/schemas/v1/item.schema.yaml";
  std::ifstream schema_in(item_schema_path);
  std::ostringstream schema_buf;
  schema_buf << schema_in.rdbuf();
  const std::string item_schema = schema_buf.str();
  bool banana_damage = false;
  try {
    load_item_yaml(
        "schema_version: 1\nid: bad_blade\nname: Bad Blade\nkind: weapon\ndamage: banana\ndamage_type: slashing\n",
        item_schema);
  } catch (const std::exception& ex) {
    banana_damage = std::string(ex.what()).find("bad_blade") != std::string::npos;
  }
  CHECK(banana_damage);

  bool huge_damage = false;
  try {
    load_item_yaml(
        "schema_version: 1\nid: huge_blade\nname: Huge Blade\nkind: weapon\ndamage: 1000000d6\ndamage_type: slashing\n",
        item_schema);
  } catch (const std::exception& ex) {
    huge_damage = std::string(ex.what()).find("huge_blade") != std::string::npos;
  }
  CHECK(huge_damage);

  bool bad_versatile = false;
  try {
    load_item_yaml(
        "schema_version: 1\nid: bad_versatile\nname: Bad Versatile\nkind: weapon\ndamage: 1d8\ndamage_type: slashing\nversatile_damage: banana\n",
        item_schema);
  } catch (const std::exception& ex) {
    bad_versatile = std::string(ex.what()).find("bad_versatile") != std::string::npos;
  }
  CHECK(bad_versatile);

  bool bad_heal = false;
  try {
    load_item_yaml(
        "schema_version: 1\nid: bad_potion\nname: Bad Potion\nkind: consumable\nhealing: banana\n",
        item_schema);
  } catch (const std::exception& ex) {
    bad_heal = std::string(ex.what()).find("bad_potion") != std::string::npos;
  }
  CHECK(bad_heal);

  const ItemDef net = load_item_file(root + "/data/srd51/items/net.yaml", item_schema_path);
  CHECK_EQ(net.damage, "0");
  const ItemDef healing_potion =
      load_item_file(root + "/data/srd51/items/potion_of_healing.yaml", item_schema_path);
  CHECK_EQ(healing_potion.healing, "2d4+2");
}

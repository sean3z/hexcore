// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/campaign.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/narrative.hpp"
#include "hexcore/shop.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_shop() {
  using namespace hexcore;

  CHECK_EQ(coins_to_copper(CoinAmount{1, 2, 3}), 123);
  CHECK_EQ(copper_to_coins(123).gp, 1);
  CHECK_EQ(copper_to_coins(123).sp, 2);
  CHECK_EQ(copper_to_coins(123).cp, 3);
  CHECK(format_coins(250).find("2 gp") != std::string::npos);

  const std::string root = HEXCORE_SOURCE_DIR;
  const ItemDef sword = load_item_file(root + "/data/srd51/items/longsword.yaml",
                                       root + "/schemas/v1/item.schema.yaml");
  CHECK_EQ(sword.cost_copper, 1500);
  const ItemDef potion = load_item_file(root + "/data/srd51/items/potion_of_healing.yaml",
                                        root + "/schemas/v1/item.schema.yaml");
  CHECK_EQ(potion.cost_copper, 5000);

  const ShopDef shop = load_shop_yaml(
      "schema_version: 1\nid: test.shop\nname: Test Stall\nbuy_markup: 1.0\nsell_ratio: 0.5\nstock:\n"
      "  - item: potion_of_healing\n    quantity: 2\n"
      "  - item: longsword\n    infinite: true\n    price:\n      gp: 20\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  stock: seq\noptional:\n  name: string\n  buy_markup: float\n  sell_ratio: float\n");
  CHECK_EQ(shop.stock.size(), 2u);
  CHECK(shop.stock[1].infinite);
  CHECK_EQ(shop_buy_price_copper(shop, shop.stock[0], potion), 5000);
  CHECK_EQ(shop_buy_price_copper(shop, shop.stock[1], sword), 2000);
  CHECK_EQ(shop_sell_price_copper(shop, potion), 2500);

  DialogueEffect give;
  give.type = "give_gold";
  give.copper = 300;
  CHECK_EQ(give.copper, 300);

  DiceEngine dice(7);
  Encounter encounter(dice);
  encounter.load_from_data_root(root + "/data", "srd51/encounters/sample_exploration.yaml");
  encounter.start_exploration();
  Actor* fighter = encounter.find_actor("fighter");
  Actor* wizard = encounter.find_actor("wizard");
  CHECK(fighter != nullptr);
  CHECK(wizard != nullptr);
  fighter->copper = 1000;
  wizard->copper = 0;

  Intent transfer;
  transfer.type = IntentType::GiveGold;
  transfer.actor_id = "fighter";
  transfer.target_id = "wizard";
  transfer.copper = 250;
  transfer.player_id = "player-1";
  CHECK(encounter.submit(transfer).ok);
  CHECK_EQ(fighter->copper, 750);
  CHECK_EQ(wizard->copper, 250);

  Intent broke;
  broke.type = IntentType::GiveGold;
  broke.actor_id = "wizard";
  broke.target_id = "fighter";
  broke.copper = 9999;
  broke.player_id = "player-1";
  CHECK(!encounter.submit(broke).ok);
  CHECK_EQ(wizard->copper, 250);
}

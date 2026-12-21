// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/inventory.hpp"
#include "hexcore/narrative.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

inline constexpr int kCopperPerSilver = 10;
inline constexpr int kCopperPerGold = 100;

struct CoinAmount {
  int gp = 0;
  int sp = 0;
  int cp = 0;
};

int coins_to_copper(const CoinAmount& coins);
CoinAmount copper_to_coins(int copper);
std::string format_coins(int copper);
int coin_map_copper(int gp, int sp, int cp);

struct ShopStockEntry {
  std::string item_id;
  int quantity = 1;
  bool infinite = false;
  CoinAmount price;
  bool price_set = false;
  std::vector<DialogueCondition> conditions;
};

struct ShopDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  float buy_markup = 1.0f;
  float sell_ratio = 0.5f;
  std::vector<ShopStockEntry> stock;
};

struct ShopStockRuntime {
  std::string item_id;
  int remaining = 0;
  bool infinite = false;
};

struct ShopViewItem {
  std::string item_id;
  std::string name;
  int remaining = 0;
  bool infinite = false;
  int price_copper = 0;
  std::string price_text;
};

struct ShopView {
  bool active = false;
  std::string shop_id;
  std::string name;
  std::string merchant_id;
  std::string buyer_id;
  std::vector<ShopViewItem> stock;
};

ShopDef load_shop_file(const std::string& path, const std::string& schema_path);
ShopDef load_shop_yaml(const std::string& yaml, const std::string& schema_yaml);
std::unordered_map<std::string, ShopDef> load_shop_catalog(const std::string& data_root,
                                                          const std::string& schema_root);

int item_cost_copper(const ItemDef& item);
int shop_buy_price_copper(const ShopDef& shop, const ShopStockEntry& entry, const ItemDef& item);
int shop_sell_price_copper(const ShopDef& shop, const ItemDef& item);

}  // namespace hexcore

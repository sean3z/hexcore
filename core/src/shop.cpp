// SPDX-License-Identifier: Apache-2.0
#include "hexcore/shop.hpp"

#include "hexcore/error.hpp"
#include "hexcore/pack.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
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

CoinAmount read_coins(ryml::ConstNodeRef node) {
  CoinAmount coins;
  coins.gp = yaml_io::optional_int(node, "gp", 0);
  coins.sp = yaml_io::optional_int(node, "sp", 0);
  coins.cp = yaml_io::optional_int(node, "cp", 0);
  if (coins.gp < 0 || coins.sp < 0 || coins.cp < 0) {
    throw Error("coin amounts must be >= 0");
  }
  return coins;
}

DialogueCondition read_shop_condition(ryml::ConstNodeRef node) {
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
    throw Error("unknown shop condition kind: " + condition.kind);
  }
  return condition;
}

ShopDef shop_from_tree(ryml::ConstNodeRef root) {
  ShopDef shop;
  shop.schema_version = yaml_io::require_int(root, "schema_version");
  shop.id = yaml_io::require_string(root, "id");
  shop.name = yaml_io::optional_string(root, "name", shop.id);
  shop.buy_markup = yaml_io::optional_float(root, "buy_markup", 1.0f);
  shop.sell_ratio = yaml_io::optional_float(root, "sell_ratio", 0.5f);
  if (!(shop.buy_markup > 0.0f) || !std::isfinite(shop.buy_markup)) {
    throw Error("buy_markup must be a positive finite number");
  }
  if (shop.sell_ratio < 0.0f || shop.sell_ratio > 1.0f || !std::isfinite(shop.sell_ratio)) {
    throw Error("sell_ratio must be between 0 and 1");
  }
  const auto stock = yaml_io::require_child(root, "stock");
  if (!stock.is_seq()) {
    throw Error("shop stock must be a sequence");
  }
  for (ryml::ConstNodeRef child : stock.children()) {
    ShopStockEntry entry;
    entry.item_id = yaml_io::require_string(child, "item");
    entry.infinite = yaml_io::optional_bool(child, "infinite", false);
    entry.quantity = yaml_io::optional_int(child, "quantity", entry.infinite ? 0 : 1);
    if (!entry.infinite && entry.quantity < 1) {
      throw Error("shop stock quantity must be >= 1 unless infinite");
    }
    if (yaml_io::has_child(child, "price")) {
      entry.price = read_coins(child["price"]);
      entry.price_set = true;
    }
    if (yaml_io::has_child(child, "conditions")) {
      const auto conditions = child["conditions"];
      if (!conditions.is_seq()) {
        throw Error("shop stock conditions must be a sequence");
      }
      for (ryml::ConstNodeRef condition : conditions.children()) {
        entry.conditions.push_back(read_shop_condition(condition));
      }
    }
    shop.stock.push_back(std::move(entry));
  }
  return shop;
}

}  // namespace

int coins_to_copper(const CoinAmount& coins) {
  return coins.gp * kCopperPerGold + coins.sp * kCopperPerSilver + coins.cp;
}

CoinAmount copper_to_coins(int copper) {
  CoinAmount coins;
  if (copper < 0) {
    copper = 0;
  }
  coins.gp = copper / kCopperPerGold;
  copper %= kCopperPerGold;
  coins.sp = copper / kCopperPerSilver;
  coins.cp = copper % kCopperPerSilver;
  return coins;
}

std::string format_coins(int copper) {
  const CoinAmount coins = copper_to_coins(copper);
  std::string out;
  auto append = [&](int value, const char* unit) {
    if (value <= 0 && !out.empty()) {
      return;
    }
    if (!out.empty()) {
      out += " ";
    }
    out += std::to_string(value) + " " + unit;
  };
  if (coins.gp > 0) {
    append(coins.gp, "gp");
  }
  if (coins.sp > 0) {
    append(coins.sp, "sp");
  }
  if (coins.cp > 0 || out.empty()) {
    append(coins.cp, "cp");
  }
  return out;
}

int coin_map_copper(int gp, int sp, int cp) {
  if (gp < 0 || sp < 0 || cp < 0) {
    throw Error("coin amounts must be >= 0");
  }
  return gp * kCopperPerGold + sp * kCopperPerSilver + cp;
}

ShopDef load_shop_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return shop_from_tree(document.tree.rootref());
}

ShopDef load_shop_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_shop_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

std::unordered_map<std::string, ShopDef> load_shop_catalog(const std::string& data_root,
                                                          const std::string& schema_root) {
  const std::string play_root = play_data_root(data_root);
  std::unordered_map<std::string, ShopDef> shops;
  const std::string shop_schema = schema_root + "/shop.schema.yaml";
  const std::filesystem::path shop_dir = std::filesystem::path(play_root) / "srd51" / "shops";
  if (!std::filesystem::exists(shop_schema) || !std::filesystem::exists(shop_dir)) {
    return shops;
  }
  for (const auto& entry : std::filesystem::directory_iterator(shop_dir)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
      continue;
    }
    ShopDef shop = load_shop_file(entry.path().string(), shop_schema);
    if (shops.count(shop.id) != 0) {
      throw Error(entry.path().string() + ":1:1: error: duplicate shop id: " + shop.id + " [id]");
    }
    shops[shop.id] = shop;
    shops[entry.path().stem().string()] = std::move(shop);
  }
  return shops;
}

int item_cost_copper(const ItemDef& item) { return item.cost_copper; }

int shop_buy_price_copper(const ShopDef& shop, const ShopStockEntry& entry, const ItemDef& item) {
  const int base = entry.price_set ? coins_to_copper(entry.price) : item.cost_copper;
  if (base <= 0) {
    return 0;
  }
  const double priced = static_cast<double>(base) * static_cast<double>(shop.buy_markup);
  const int rounded = static_cast<int>(std::lround(priced));
  return std::max(1, rounded);
}

int shop_sell_price_copper(const ShopDef& shop, const ItemDef& item) {
  if (item.cost_copper <= 0) {
    return 0;
  }
  const double priced = static_cast<double>(item.cost_copper) * static_cast<double>(shop.sell_ratio);
  return std::max(0, static_cast<int>(std::floor(priced)));
}

}  // namespace hexcore

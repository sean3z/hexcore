// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/ability.hpp"
#include "hexcore/content.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/modifier.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

struct Actor;

enum class ItemKind { Weapon, Armor, Shield, Consumable, Gear, Ammunition };

struct ItemDef {
  int schema_version = 0;
  std::string id;
  std::string name;
  ItemKind kind = ItemKind::Gear;
  std::string category;       // simple, martial, light, medium, heavy
  std::string weapon_kind;    // melee, ranged, melee_or_ranged
  std::string damage;
  DamageType damage_type = DamageType::Bludgeoning;
  std::string versatile_damage;
  std::vector<std::string> properties;
  int range_normal = 0;
  int range_long = 0;
  int reach_feet = 5;
  std::string armor_category;  // light, medium, heavy, shield
  int ac_base = 0;
  int dex_cap = -1;  // -1 unlimited, 0 none
  int ac_bonus = 0;
  int strength_requirement = 0;
  bool stealth_disadvantage = false;
  std::string healing;
  std::string ammunition;
  int default_quantity = 1;
  int magic_bonus = 0;
  int cost_copper = 0;
  int weight = 1;
  bool throwable = false;
  std::string model;
  float model_scale = 1.0f;
};

struct ItemStack {
  std::string instance_id;
  std::string item_id;
  int quantity = 1;
};

struct EquipmentSlots {
  std::string main_hand;
  std::string off_hand;
  std::string armor;
};

inline constexpr int kMaxInventoryInstance = 1000000;

struct Inventory {
  std::vector<ItemStack> items;
  EquipmentSlots equipped;
  int next_instance = 1;
};

struct LootEntry {
  std::string item_id;
  int quantity = 1;
  int weight = 1;
};

struct LootRoll {
  int count = 1;
  std::vector<LootEntry> entries;
};

struct LootTable {
  int schema_version = 0;
  std::string id;
  std::vector<LootEntry> fixed;
  std::vector<LootRoll> rolls;
  int gold_copper = 0;
};

struct ItemCatalog {
  std::unordered_map<std::string, ItemDef> items;
  std::unordered_map<std::string, LootTable> loot_tables;
};

struct ContainerState {
  std::string id;
  std::string name;
  std::string loot_table;
  std::string scene_node;
  int x = 0;
  int y = 0;
  bool opened = false;
  bool throwable = false;
  std::string item;
  std::vector<ItemStack> contents;
  int gold_copper = 0;
};

struct WorldDrop {
  std::string id;
  std::string source_id;
  int x = 0;
  int y = 0;
  std::vector<ItemStack> items;
  int gold_copper = 0;
};

ItemDef load_item_file(const std::string& path, const std::string& schema_path);
ItemDef load_item_yaml(const std::string& yaml, const std::string& schema_yaml);
LootTable load_loot_table_file(const std::string& path, const std::string& schema_path);
LootTable load_loot_table_yaml(const std::string& yaml, const std::string& schema_yaml);
ItemCatalog load_item_catalog(const std::string& data_root, const std::string& schema_root);

const ItemDef* find_item(const ItemCatalog& catalog, const std::string& id);
const ItemStack* find_stack(const Inventory& inventory, const std::string& instance_id);
ItemStack* find_stack_mut(Inventory& inventory, const std::string& instance_id);
const ItemStack* find_stack_by_item(const Inventory& inventory, const std::string& item_id);

bool item_has_property(const ItemDef& item, const std::string& property);
bool proficient_with_armor(const Actor& actor, const ItemDef& item);
bool proficient_with_weapon(const Actor& actor, const ItemDef& item);
bool proficient_with_shield(const Actor& actor);

ItemStack make_stack(Inventory& inventory, const std::string& item_id, int quantity);
void add_item(Inventory& inventory, const ItemCatalog& catalog, const std::string& item_id,
              int quantity = 1);
Inventory inventory_from_item_ids(const std::vector<std::string>& item_ids,
                                  const ItemCatalog& catalog);
void auto_equip(Inventory& inventory, const ItemCatalog& catalog);

std::string inventory_to_json(const Inventory& inventory);
Inventory inventory_from_json(const std::string& json);

std::vector<ItemStack> roll_loot_table(DiceEngine& dice, const LootTable& table,
                                       Inventory& id_source);

void recompute_loadout(Actor& actor, const ItemCatalog& catalog, EventBus* bus = nullptr);
WeaponAttack attack_from_weapon(const Actor& actor, const ItemDef& item, bool versatile);

const char* item_kind_name(ItemKind kind);
ItemKind parse_item_kind(const std::string& text);

}  // namespace hexcore

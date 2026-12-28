// SPDX-License-Identifier: Apache-2.0
#include "hexcore/inventory.hpp"

#include "hexcore/class_features.hpp"
#include "hexcore/pack.hpp"

#include "hexcore/actor.hpp"
#include "hexcore/damage.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/error.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <sstream>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string json_escape(const std::string& text) {
  std::string out = "\"";
  for (char ch : text) {
    switch (ch) {
      case '\\':
        out += "\\\\";
        break;
      case '"':
        out += "\\\"";
        break;
      case '\n':
        out += "\\n";
        break;
      default:
        out += ch;
        break;
    }
  }
  out += "\"";
  return out;
}

bool list_has(const std::vector<std::string>& values, const std::string& needle) {
  const std::string key = lower_copy(needle);
  for (const std::string& value : values) {
    if (lower_copy(value) == key) {
      return true;
    }
  }
  return false;
}

std::vector<std::string> read_string_seq(ryml::ConstNodeRef node) {
  if (!node.is_seq()) {
    throw Error("expected a sequence of strings");
  }
  std::vector<std::string> values;
  for (ryml::ConstNodeRef child : node.children()) {
    if (!child.has_val()) {
      throw Error("sequence entries must be strings");
    }
    values.push_back(yaml_io::as_string(child.val()));
  }
  return values;
}

ItemDef item_from_tree(ryml::ConstNodeRef root) {
  ItemDef item;
  item.schema_version = yaml_io::require_int(root, "schema_version");
  item.id = yaml_io::require_string(root, "id");
  item.name = yaml_io::require_string(root, "name");
  item.kind = parse_item_kind(yaml_io::require_string(root, "kind"));
  item.category = yaml_io::optional_string(root, "category");
  item.weapon_kind = yaml_io::optional_string(root, "weapon_kind");
  item.damage = yaml_io::optional_string(root, "damage");
  if (yaml_io::has_child(root, "damage_type")) {
    item.damage_type = parse_damage_type(yaml_io::require_string(root, "damage_type"));
  }
  item.versatile_damage = yaml_io::optional_string(root, "versatile_damage");
  if (yaml_io::has_child(root, "properties")) {
    item.properties = read_string_seq(root["properties"]);
  }
  item.range_normal = yaml_io::optional_int(root, "range_normal", 0);
  item.range_long = yaml_io::optional_int(root, "range_long", 0);
  item.reach_feet = yaml_io::optional_int(root, "reach", 5);
  item.armor_category = yaml_io::optional_string(root, "armor_category");
  item.ac_base = yaml_io::optional_int(root, "ac_base", 0);
  item.dex_cap = yaml_io::optional_int(root, "dex_cap", -1);
  item.ac_bonus = yaml_io::optional_int(root, "ac_bonus", 0);
  item.strength_requirement = yaml_io::optional_int(root, "strength_requirement", 0);
  item.stealth_disadvantage = yaml_io::optional_bool(root, "stealth_disadvantage", false);
  item.healing = yaml_io::optional_string(root, "healing");
  item.ammunition = yaml_io::optional_string(root, "ammunition");
  item.default_quantity = yaml_io::optional_int(root, "quantity", 1);
  item.magic_bonus = yaml_io::optional_int(root, "magic_bonus", 0);
  item.weight = yaml_io::optional_int(root, "weight", 1);
  item.throwable = yaml_io::optional_bool(root, "throwable", false);
  if (item.weight < 0) {
    throw Error("item weight cannot be negative");
  }
  item.model = yaml_io::optional_string(root, "model");
  if (yaml_io::has_child(root, "cost")) {
    const auto cost = root["cost"];
    if (!cost.is_map()) {
      throw Error("item cost must be a map of gp/sp/cp");
    }
    const int gp = yaml_io::optional_int(cost, "gp", 0);
    const int sp = yaml_io::optional_int(cost, "sp", 0);
    const int cp = yaml_io::optional_int(cost, "cp", 0);
    if (gp < 0 || sp < 0 || cp < 0) {
      yaml_io::fail(cost, "cost", "item cost amounts must be >= 0");
    }
    item.cost_copper = gp * 100 + sp * 10 + cp;
  }
  if (item.default_quantity < 1) {
    yaml_io::fail(root, "quantity", "quantity and count must be >= 1");
  }
  if (item.kind == ItemKind::Weapon && item.damage.empty()) {
    throw Error("weapon needs damage: " + item.id);
  }
  if (!item.damage.empty()) {
    require_content_dice(item.damage, item.id, "damage");
  }
  if (!item.versatile_damage.empty()) {
    require_content_dice(item.versatile_damage, item.id, "versatile_damage");
  }
  if (!item.healing.empty()) {
    require_content_dice(item.healing, item.id, "healing");
  }
  if (item.kind == ItemKind::Armor && item.ac_base <= 0) {
    throw Error("armor needs ac_base: " + item.id);
  }
  return item;
}

LootEntry read_loot_entry(ryml::ConstNodeRef node) {
  LootEntry entry;
  if (node.has_val()) {
    entry.item_id = yaml_io::as_string(node.val());
    return entry;
  }
  entry.item_id = yaml_io::require_string(node, "item");
  entry.quantity = yaml_io::optional_int(node, "quantity", 1);
  entry.weight = yaml_io::optional_int(node, "weight", 1);
  if (entry.quantity < 1) {
    yaml_io::fail(yaml_io::has_child(node, "quantity") ? node["quantity"] : node, "quantity",
                  "loot quantity must be positive");
  }
  if (entry.weight < 1) {
    yaml_io::fail(yaml_io::has_child(node, "weight") ? node["weight"] : node, "weight",
                  "loot weight must be positive");
  }
  return entry;
}

LootTable loot_from_tree(ryml::ConstNodeRef root) {
  LootTable table;
  table.schema_version = yaml_io::require_int(root, "schema_version");
  table.id = yaml_io::require_string(root, "id");
  if (yaml_io::has_child(root, "fixed")) {
    const auto fixed = root["fixed"];
    if (!fixed.is_seq()) {
      throw Error("loot fixed must be a sequence");
    }
    for (ryml::ConstNodeRef child : fixed.children()) {
      table.fixed.push_back(read_loot_entry(child));
    }
  }
  if (yaml_io::has_child(root, "rolls")) {
    const auto rolls = root["rolls"];
    if (!rolls.is_seq()) {
      throw Error("loot rolls must be a sequence");
    }
    for (ryml::ConstNodeRef child : rolls.children()) {
      LootRoll roll;
      roll.count = yaml_io::optional_int(child, "count", 1);
      if (roll.count < 1) {
        throw Error("loot roll count must be positive");
      }
      const auto entries = yaml_io::require_child(child, "entries");
      if (!entries.is_seq() || entries.num_children() == 0) {
        throw Error("loot roll needs entries");
      }
      for (ryml::ConstNodeRef entry : entries.children()) {
        roll.entries.push_back(read_loot_entry(entry));
      }
      table.rolls.push_back(std::move(roll));
    }
  }
  if (yaml_io::has_child(root, "gold")) {
    const auto gold = root["gold"];
    if (!gold.is_map()) {
      throw Error("loot gold must be a map of gp/sp/cp");
    }
    const int gp = yaml_io::optional_int(gold, "gp", 0);
    const int sp = yaml_io::optional_int(gold, "sp", 0);
    const int cp = yaml_io::optional_int(gold, "cp", 0);
    if (gp < 0 || sp < 0 || cp < 0) {
      throw Error("loot gold amounts must be >= 0");
    }
    table.gold_copper = gp * 100 + sp * 10 + cp;
  }
  return table;
}

std::string signed_mod(int mod) {
  return (mod >= 0 ? "+" : "") + std::to_string(mod);
}

const ItemStack* equipped_stack(const Inventory& inventory, const std::string& instance_id) {
  if (instance_id.empty()) {
    return nullptr;
  }
  return find_stack(inventory, instance_id);
}

}  // namespace

const char* item_kind_name(ItemKind kind) {
  switch (kind) {
    case ItemKind::Weapon:
      return "weapon";
    case ItemKind::Armor:
      return "armor";
    case ItemKind::Shield:
      return "shield";
    case ItemKind::Consumable:
      return "consumable";
    case ItemKind::Gear:
      return "gear";
    case ItemKind::Ammunition:
      return "ammunition";
  }
  return "gear";
}

ItemKind parse_item_kind(const std::string& text) {
  const std::string key = lower_copy(text);
  if (key == "weapon") {
    return ItemKind::Weapon;
  }
  if (key == "armor") {
    return ItemKind::Armor;
  }
  if (key == "shield") {
    return ItemKind::Shield;
  }
  if (key == "consumable") {
    return ItemKind::Consumable;
  }
  if (key == "ammunition") {
    return ItemKind::Ammunition;
  }
  if (key == "gear") {
    return ItemKind::Gear;
  }
  throw Error("unknown item kind: " + text);
}

ItemDef load_item_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return item_from_tree(document.tree.rootref());
}

ItemDef load_item_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_item_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

LootTable load_loot_table_yaml(const std::string& yaml, const std::string& schema_yaml) {
  auto document = yaml_io::parse_yaml(yaml);
  auto schema = yaml_io::parse_yaml(schema_yaml);
  yaml_io::validate_against_schema(document.tree.rootref(), schema.tree.rootref());
  return loot_from_tree(document.tree.rootref());
}

LootTable load_loot_table_file(const std::string& path, const std::string& schema_path) {
  yaml_io::SourceScope scope(path, {});
  return load_loot_table_yaml(yaml_io::read_file(path), yaml_io::read_file(schema_path));
}

ItemCatalog load_item_catalog(const std::string& data_root, const std::string& schema_root) {
  const std::string play_root = play_data_root(data_root);
  ItemCatalog catalog;
  const std::string item_schema = schema_root + "/item.schema.yaml";
  const std::filesystem::path item_dir = std::filesystem::path(play_root) / "srd51" / "items";
  if (std::filesystem::exists(item_dir) && std::filesystem::exists(item_schema)) {
    for (const auto& entry : std::filesystem::directory_iterator(item_dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
        continue;
      }
      ItemDef item = load_item_file(entry.path().string(), item_schema);
      const std::string key = lower_copy(item.id);
      if (catalog.items.count(key) != 0) {
        throw Error(entry.path().string() + ":1:1: error: duplicate item id: " + item.id + " [id]");
      }
      catalog.items[key] = std::move(item);
    }
  }
  const std::string loot_schema = schema_root + "/loot.schema.yaml";
  const std::filesystem::path loot_dir = std::filesystem::path(play_root) / "srd51" / "loot";
  if (std::filesystem::exists(loot_dir) && std::filesystem::exists(loot_schema)) {
    for (const auto& entry : std::filesystem::directory_iterator(loot_dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yaml") {
        continue;
      }
      LootTable table = load_loot_table_file(entry.path().string(), loot_schema);
      if (catalog.loot_tables.count(table.id) != 0) {
        throw Error(entry.path().string() + ":1:1: error: duplicate loot table id: " + table.id +
                    " [id]");
      }
      catalog.loot_tables[table.id] = table;
      catalog.loot_tables[entry.path().stem().string()] = std::move(table);
    }
  }
  return catalog;
}

const ItemDef* find_item(const ItemCatalog& catalog, const std::string& id) {
  auto it = catalog.items.find(lower_copy(id));
  if (it != catalog.items.end()) {
    return &it->second;
  }
  for (const auto& entry : catalog.items) {
    if (lower_copy(entry.second.name) == lower_copy(id)) {
      return &entry.second;
    }
  }
  return nullptr;
}

const ItemStack* find_stack(const Inventory& inventory, const std::string& instance_id) {
  for (const ItemStack& stack : inventory.items) {
    if (stack.instance_id == instance_id) {
      return &stack;
    }
  }
  return nullptr;
}

ItemStack* find_stack_mut(Inventory& inventory, const std::string& instance_id) {
  for (ItemStack& stack : inventory.items) {
    if (stack.instance_id == instance_id) {
      return &stack;
    }
  }
  return nullptr;
}

const ItemStack* find_stack_by_item(const Inventory& inventory, const std::string& item_id) {
  const std::string key = lower_copy(item_id);
  for (const ItemStack& stack : inventory.items) {
    if (lower_copy(stack.item_id) == key) {
      return &stack;
    }
  }
  return nullptr;
}

bool item_has_property(const ItemDef& item, const std::string& property) {
  return list_has(item.properties, property);
}

bool proficient_with_armor(const Actor& actor, const ItemDef& item) {
  if (item.kind != ItemKind::Armor) {
    return true;
  }
  if (list_has(actor.armor_proficiencies, item.armor_category) ||
      list_has(actor.armor_proficiencies, item.id) ||
      list_has(actor.armor_proficiencies, "all")) {
    return true;
  }
  return actor.armor_proficiencies.empty() && !actor.is_pc;
}

bool proficient_with_shield(const Actor& actor) {
  if (list_has(actor.armor_proficiencies, "shields") ||
      list_has(actor.armor_proficiencies, "shield") ||
      list_has(actor.armor_proficiencies, "all")) {
    return true;
  }
  return actor.armor_proficiencies.empty() && !actor.is_pc;
}

bool proficient_with_weapon(const Actor& actor, const ItemDef& item) {
  if (item.kind != ItemKind::Weapon) {
    return true;
  }
  if (list_has(actor.weapon_proficiencies, item.category) ||
      list_has(actor.weapon_proficiencies, item.id) ||
      list_has(actor.weapon_proficiencies, item.name) ||
      list_has(actor.weapon_proficiencies, "all")) {
    return true;
  }
  return actor.weapon_proficiencies.empty() && !actor.is_pc;
}

ItemStack make_stack(Inventory& inventory, const std::string& item_id, int quantity) {
  ItemStack stack;
  stack.instance_id = "item-" + std::to_string(inventory.next_instance++);
  stack.item_id = item_id;
  stack.quantity = std::max(1, quantity);
  return stack;
}

void add_item(Inventory& inventory, const ItemCatalog& catalog, const std::string& item_id,
              int quantity) {
  const ItemDef* def = find_item(catalog, item_id);
  const int amount = quantity > 0 ? quantity : (def != nullptr ? def->default_quantity : 1);
  if (def != nullptr && (def->kind == ItemKind::Ammunition || def->kind == ItemKind::Consumable ||
                         def->kind == ItemKind::Gear)) {
    for (ItemStack& stack : inventory.items) {
      if (lower_copy(stack.item_id) == lower_copy(def->id)) {
        stack.quantity += amount;
        return;
      }
    }
  }
  inventory.items.push_back(make_stack(inventory, def != nullptr ? def->id : item_id, amount));
}

Inventory inventory_from_item_ids(const std::vector<std::string>& item_ids,
                                  const ItemCatalog& catalog) {
  Inventory inventory;
  for (const std::string& raw : item_ids) {
    std::string id = raw;
    int quantity = 1;
    const auto split = raw.rfind('_');
    if (split != std::string::npos && split + 1 < raw.size() &&
        std::isdigit(static_cast<unsigned char>(raw[split + 1]))) {
      const std::string maybe = raw.substr(0, split);
      if (find_item(catalog, maybe) != nullptr) {
        id = maybe;
        quantity = std::stoi(raw.substr(split + 1));
      }
    }
    add_item(inventory, catalog, id, quantity);
  }
  return inventory;
}

void auto_equip(Inventory& inventory, const ItemCatalog& catalog) {
  inventory.equipped = EquipmentSlots{};
  const ItemStack* armor = nullptr;
  const ItemStack* shield = nullptr;
  const ItemStack* weapon = nullptr;
  const ItemStack* off_weapon = nullptr;
  for (const ItemStack& stack : inventory.items) {
    const ItemDef* def = find_item(catalog, stack.item_id);
    if (def == nullptr) {
      continue;
    }
    if (def->kind == ItemKind::Armor && armor == nullptr) {
      armor = &stack;
    } else if (def->kind == ItemKind::Shield && shield == nullptr) {
      shield = &stack;
    } else if (def->kind == ItemKind::Weapon) {
      if (weapon == nullptr) {
        weapon = &stack;
      } else if (off_weapon == nullptr && item_has_property(*def, "light")) {
        off_weapon = &stack;
      }
    }
  }
  if (armor != nullptr) {
    inventory.equipped.armor = armor->instance_id;
  }
  if (weapon != nullptr) {
    inventory.equipped.main_hand = weapon->instance_id;
    const ItemDef* def = find_item(catalog, weapon->item_id);
    if (def != nullptr && item_has_property(*def, "two_handed")) {
      inventory.equipped.off_hand.clear();
      return;
    }
  }
  if (shield != nullptr) {
    inventory.equipped.off_hand = shield->instance_id;
  } else if (off_weapon != nullptr) {
    const ItemDef* main = weapon == nullptr ? nullptr : find_item(catalog, weapon->item_id);
    if (main != nullptr && item_has_property(*main, "light")) {
      inventory.equipped.off_hand = off_weapon->instance_id;
    }
  }
}

std::string inventory_to_json(const Inventory& inventory) {
  std::string out = "{";
  out += "\"next_instance\":" + std::to_string(inventory.next_instance) + ",";
  out += "\"equipped\":{";
  out += "\"main_hand\":" + json_escape(inventory.equipped.main_hand) + ",";
  out += "\"off_hand\":" + json_escape(inventory.equipped.off_hand) + ",";
  out += "\"armor\":" + json_escape(inventory.equipped.armor) + "},";
  out += "\"items\":[";
  for (std::size_t i = 0; i < inventory.items.size(); ++i) {
    if (i != 0) {
      out += ",";
    }
    const ItemStack& stack = inventory.items[i];
    out += "{\"instance_id\":" + json_escape(stack.instance_id);
    out += ",\"item_id\":" + json_escape(stack.item_id);
    out += ",\"quantity\":" + std::to_string(stack.quantity) + "}";
  }
  out += "]}";
  return out;
}

Inventory inventory_from_json(const std::string& json) {
  auto document = yaml_io::parse_yaml(json);
  const auto root = document.tree.rootref();
  Inventory inventory;
  inventory.next_instance = yaml_io::optional_int(root, "next_instance", 1);
  if (inventory.next_instance < 1 || inventory.next_instance > kMaxInventoryInstance) {
    throw Error("inventory next_instance is out of range");
  }
  if (yaml_io::has_child(root, "equipped")) {
    const auto equipped = root["equipped"];
    inventory.equipped.main_hand = yaml_io::optional_string(equipped, "main_hand");
    inventory.equipped.off_hand = yaml_io::optional_string(equipped, "off_hand");
    inventory.equipped.armor = yaml_io::optional_string(equipped, "armor");
  }
  if (yaml_io::has_child(root, "items")) {
    const auto items = root["items"];
    if (!items.is_seq()) {
      throw Error("inventory items must be a sequence");
    }
    for (ryml::ConstNodeRef child : items.children()) {
      ItemStack stack;
      stack.instance_id = yaml_io::require_string(child, "instance_id");
      stack.item_id = yaml_io::require_string(child, "item_id");
      stack.quantity = yaml_io::optional_int(child, "quantity", 1);
      if (stack.quantity < 0) {
        throw Error("save item quantity must be >= 0");
      }
      inventory.items.push_back(std::move(stack));
    }
  }
  for (const ItemStack& stack : inventory.items) {
    if (stack.instance_id.rfind("item-", 0) == 0) {
      try {
        const int n = std::stoi(stack.instance_id.substr(5));
        inventory.next_instance = std::max(inventory.next_instance, n + 1);
      } catch (...) {
      }
    }
  }
  return inventory;
}

std::vector<ItemStack> roll_loot_table(DiceEngine& dice, const LootTable& table,
                                       Inventory& id_source) {
  std::vector<ItemStack> drops;
  auto push_entry = [&](const LootEntry& entry) {
    drops.push_back(make_stack(id_source, entry.item_id, entry.quantity));
  };
  for (const LootEntry& entry : table.fixed) {
    push_entry(entry);
  }
  for (const LootRoll& roll : table.rolls) {
    int total_weight = 0;
    for (const LootEntry& entry : roll.entries) {
      total_weight += entry.weight;
    }
    if (total_weight <= 0) {
      continue;
    }
    for (int n = 0; n < roll.count; ++n) {
      int pick = 1;
      if (total_weight == 1) {
        pick = 1;
      } else {
        pick = dice.roll_die(total_weight);
      }
      int cursor = 0;
      const LootEntry* chosen = &roll.entries.front();
      for (const LootEntry& entry : roll.entries) {
        cursor += entry.weight;
        if (pick <= cursor) {
          chosen = &entry;
          break;
        }
      }
      push_entry(*chosen);
    }
  }
  return drops;
}

WeaponAttack attack_from_weapon(const Actor& actor, const ItemDef& item, bool versatile) {
  WeaponAttack attack;
  attack.name = item.name;
  attack.kind = item.weapon_kind.empty() ? "melee" : item.weapon_kind;
  if (item_has_property(item, "thrown") && attack.kind == "melee") {
    attack.kind = "melee_or_ranged";
  }
  if (item_has_property(item, "ranged") && attack.kind == "melee") {
    attack.kind = "ranged";
  }
  attack.finesse = item_has_property(item, "finesse");
  attack.reach_feet = item.reach_feet > 0 ? item.reach_feet : 5;
  if (item_has_property(item, "reach")) {
    attack.reach_feet = std::max(attack.reach_feet, 10);
  }
  attack.range_normal = item.range_normal;
  attack.range_long = item.range_long;
  attack.proficient = proficient_with_weapon(actor, item);
  Ability ability = Ability::Strength;
  if (attack.kind == "ranged") {
    ability = Ability::Dexterity;
  } else if (attack.finesse &&
             actor.abilities.modifier(Ability::Dexterity) >
                 actor.abilities.modifier(Ability::Strength)) {
    ability = Ability::Dexterity;
  }
  attack.ability = ability;
  attack.ability_set = true;
  const int mod = actor.abilities.modifier(ability);
  attack.bonus = mod + (attack.proficient ? actor.proficiency() : 0) + item.magic_bonus;
  attack.bonus_set = true;
  std::string damage = item.damage;
  if (versatile && !item.versatile_damage.empty()) {
    damage = item.versatile_damage;
  }
  attack.damage = damage + signed_mod(mod + item.magic_bonus);
  attack.damage_type = item.damage_type;
  return attack;
}

void recompute_loadout(Actor& actor, const ItemCatalog& catalog, EventBus* bus) {
  const int dex = actor.abilities.modifier(Ability::Dexterity);
  int ac = 10 + dex;
  std::string note = "unarmored";
  bool wearing_armor = false;
  actor.armor_proficient = true;
  actor.stealth_disadvantage = false;
  actor.speed = actor.base_speed > 0 ? actor.base_speed : actor.speed;
  if (actor.base_speed <= 0) {
    actor.base_speed = actor.speed;
  }

  const ItemStack* armor_stack = equipped_stack(actor.inventory, actor.inventory.equipped.armor);
  const ItemDef* armor = armor_stack == nullptr ? nullptr : find_item(catalog, armor_stack->item_id);
  if (armor != nullptr && armor->kind == ItemKind::Armor) {
    wearing_armor = true;
    int dex_bonus = dex;
    if (armor->dex_cap == 0) {
      dex_bonus = 0;
    } else if (armor->dex_cap > 0) {
      dex_bonus = std::min(dex, armor->dex_cap);
    }
    ac = armor->ac_base + dex_bonus + armor->magic_bonus;
    note = armor->name;
    actor.armor_proficient = proficient_with_armor(actor, *armor);
    actor.stealth_disadvantage = armor->stealth_disadvantage;
    const bool dwarf = lower_copy(actor.race).find("dwarf") != std::string::npos;
    if (armor->strength_requirement > 0 && actor.abilities.strength < armor->strength_requirement &&
        !dwarf) {
      actor.speed = std::max(0, actor.base_speed - 10);
    }
  }

  const ItemStack* off_stack = equipped_stack(actor.inventory, actor.inventory.equipped.off_hand);
  const ItemDef* off = off_stack == nullptr ? nullptr : find_item(catalog, off_stack->item_id);
  if (off != nullptr && off->kind == ItemKind::Shield) {
    ac += off->ac_bonus > 0 ? off->ac_bonus : 2;
    if (off->magic_bonus > 0 && off->ac_bonus <= 2) {
      ac += off->magic_bonus;
    }
    note += (note == "unarmored" ? "shield" : ", shield");
    if (!proficient_with_shield(actor)) {
      actor.armor_proficient = false;
    }
  }

  const bool has_shield = off != nullptr && off->kind == ItemKind::Shield;
  const int unarmored = unarmored_defense_ac(actor, wearing_armor, has_shield);
  if (unarmored > 0) {
    ac = unarmored;
    note = "unarmored defense";
    if (has_shield) {
      ac += off->ac_bonus > 0 ? off->ac_bonus : 2;
      if (off->magic_bonus > 0 && off->ac_bonus <= 2) {
        ac += off->magic_bonus;
      }
      note += ", shield";
    }
  }

  if (wearing_armor && actor.fighting_style == "defense") {
    ac += 1;
  }

  for (const ItemStack& stack : actor.inventory.items) {
    const ItemDef* gear = find_item(catalog, stack.item_id);
    if (gear != nullptr && gear->kind == ItemKind::Gear && gear->ac_bonus > 0) {
      ac += gear->ac_bonus;
    }
  }

  if (bus != nullptr) {
    GameEvent event;
    event.type = EventType::ArmorClass;
    event.source_id = actor.id;
    event.value = ac;
    bus->emit(event);
    ac = event.value;
  }
  actor.armor_class = ac;
  actor.armor_note = note;
  actor.speed += feature_speed_bonus(actor, wearing_armor, has_shield);

  if (!actor.inventory.items.empty() || !actor.inventory.equipped.main_hand.empty()) {
    actor.attacks.clear();
    const ItemStack* main_stack =
        equipped_stack(actor.inventory, actor.inventory.equipped.main_hand);
    const ItemDef* main = main_stack == nullptr ? nullptr : find_item(catalog, main_stack->item_id);
    const bool off_empty = actor.inventory.equipped.off_hand.empty();
    if (main != nullptr && main->kind == ItemKind::Weapon) {
      const bool versatile = off_empty && item_has_property(*main, "versatile");
      actor.attacks.push_back(attack_from_weapon(actor, *main, versatile));
    }
    if (off != nullptr && off->kind == ItemKind::Weapon) {
      actor.attacks.push_back(attack_from_weapon(actor, *off, false));
    }
    if (actor.attacks.empty()) {
      WeaponAttack unarmed;
      unarmed.name = "Unarmed Strike";
      unarmed.kind = "melee";
      unarmed.ability = Ability::Strength;
      unarmed.ability_set = true;
      unarmed.proficient = true;
      const int mod = actor.abilities.modifier(Ability::Strength);
      unarmed.bonus = mod + actor.proficiency();
      unarmed.bonus_set = true;
      unarmed.damage = std::string("1") + signed_mod(mod);
      unarmed.damage_type = DamageType::Bludgeoning;
      actor.attacks.push_back(std::move(unarmed));
    }
    apply_martial_arts_unarmed(actor);
    const bool off_weapon = off != nullptr && off->kind == ItemKind::Weapon;
    const int duel = dueling_bonus(actor, off_weapon, has_shield);
    if (duel > 0 && !actor.attacks.empty()) {
      actor.attacks.front().damage += "+" + std::to_string(duel);
    }
  }
}

}  // namespace hexcore

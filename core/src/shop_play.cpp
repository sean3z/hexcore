// SPDX-License-Identifier: Apache-2.0
#include "hexcore/combat.hpp"

#include "hexcore/error.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/shop.hpp"

#include <algorithm>
#include <cctype>

namespace hexcore {
namespace {

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

}  // namespace

void Encounter::restore_shop_stock(
    const std::unordered_map<std::string, std::vector<ShopStockRuntime>>& stock) {
  shop_stock_ = stock;
}

void Encounter::grant_gold(Actor& actor, int copper, const std::string& reason) {
  if (copper <= 0) {
    return;
  }
  actor.copper += copper;
  log_line(actor.name + " gains " + format_coins(copper) +
           (reason.empty() ? "" : " (" + reason + ")"));
  GameplayEvent event;
  event.key = "gold";
  event.source_id = actor.id;
  event.x_feet = actor.world.x;
  event.y_feet = actor.world.y;
  emit_gameplay(std::move(event));
}

bool Encounter::spend_gold(Actor& actor, int copper, const std::string& reason) {
  if (copper <= 0) {
    return true;
  }
  if (actor.copper < copper) {
    return false;
  }
  actor.copper -= copper;
  log_line(actor.name + " spends " + format_coins(copper) +
           (reason.empty() ? "" : " (" + reason + ")"));
  return true;
}

void Encounter::split_gold_among_party(Actor& picker, int copper, const std::string& source) {
  if (copper <= 0) {
    return;
  }
  std::vector<Actor*> party;
  for (Actor& member : actors_) {
    if (member.side == Side::Party) {
      party.push_back(&member);
    }
  }
  if (party.empty()) {
    grant_gold(picker, copper, source);
    return;
  }
  const int share = copper / static_cast<int>(party.size());
  int remainder = copper % static_cast<int>(party.size());
  for (Actor* member : party) {
    int give = share;
    if (member->id == picker.id) {
      give += remainder;
      remainder = 0;
    }
    grant_gold(*member, give, source);
  }
  if (remainder > 0) {
    grant_gold(picker, remainder, source);
  }
}

void Encounter::apply_gold_effect(Actor& speaker, const DialogueEffect& effect, bool give) {
  const int copper = effect.copper;
  if (copper <= 0) {
    return;
  }
  std::vector<Actor*> party;
  for (Actor& member : actors_) {
    if (member.side == Side::Party) {
      party.push_back(&member);
    }
  }
  if (effect.each) {
    for (Actor* member : party) {
      if (give) {
        grant_gold(*member, copper, give ? "dialogue" : "");
      } else if (!spend_gold(*member, copper, "dialogue")) {
        log_line(member->name + " cannot pay " + format_coins(copper));
      }
    }
    return;
  }
  if (effect.split) {
    const int n = std::max(1, static_cast<int>(party.size()));
    const int share = copper / n;
    const int remainder = copper % n;
    for (Actor* member : party) {
      int amount = share;
      if (member->id == speaker.id) {
        amount += remainder;
      }
      if (give) {
        grant_gold(*member, amount, "dialogue");
      } else if (!spend_gold(*member, amount, "dialogue")) {
        log_line(member->name + " cannot pay " + format_coins(amount));
      }
    }
    return;
  }
  if (give) {
    grant_gold(speaker, copper, "dialogue");
  } else if (!spend_gold(speaker, copper, "dialogue")) {
    log_line(speaker.name + " cannot pay " + format_coins(copper));
  }
}

void Encounter::close_shop() { shop_ = ShopView{}; }

void Encounter::refresh_shop_view(const Actor& actor) {
  if (!shop_.active) {
    return;
  }
  const auto found = shops_.find(shop_.shop_id);
  if (found == shops_.end()) {
    close_shop();
    return;
  }
  const ShopDef& shop = found->second;
  shop_.stock.clear();
  auto runtime = shop_stock_.find(shop.id);
  for (std::size_t i = 0; i < shop.stock.size(); ++i) {
    const ShopStockEntry& entry = shop.stock[i];
    if (!evaluate_conditions(entry.conditions, actor, narrative_, *this)) {
      continue;
    }
    const ItemDef* item = find_item(items_, entry.item_id);
    if (item == nullptr) {
      continue;
    }
    ShopViewItem shown;
    shown.item_id = item->id;
    shown.name = item->name;
    shown.infinite = entry.infinite;
    shown.remaining = entry.infinite ? -1 : entry.quantity;
    if (runtime != shop_stock_.end() && i < runtime->second.size()) {
      shown.remaining = runtime->second[i].infinite ? -1 : runtime->second[i].remaining;
      shown.infinite = runtime->second[i].infinite;
    }
    if (!shown.infinite && shown.remaining <= 0) {
      continue;
    }
    shown.price_copper = shop_buy_price_copper(shop, entry, *item);
    shown.price_text = format_coins(shown.price_copper);
    shop_.stock.push_back(std::move(shown));
  }
}

void Encounter::open_shop(Actor& actor, const std::string& shop_id) {
  const ShopDef* shop = nullptr;
  auto found = shops_.find(shop_id);
  if (found != shops_.end()) {
    shop = &found->second;
  }
  if (shop == nullptr) {
    throw Error("unknown shop: " + shop_id);
  }
  if (shop_stock_.count(shop->id) == 0) {
    std::vector<ShopStockRuntime> runtime;
    for (const ShopStockEntry& entry : shop->stock) {
      ShopStockRuntime row;
      row.item_id = entry.item_id;
      row.infinite = entry.infinite;
      row.remaining = entry.infinite ? 0 : entry.quantity;
      runtime.push_back(row);
    }
    shop_stock_[shop->id] = std::move(runtime);
  }
  close_dialogue();
  shop_.active = true;
  shop_.shop_id = shop->id;
  shop_.name = shop->name;
  shop_.merchant_id = narrative_.dialogue.npc_id;
  shop_.buyer_id = actor.id;
  refresh_shop_view(actor);
  log_line(actor.name + " opens " + shop->name);
}

IntentResult Encounter::resolve_shop_buy(Actor& actor, const Intent& intent) {
  if (!shop_.active) {
    return reject("no shop is open");
  }
  if (mode_ == PlayMode::Combat) {
    return reject("shops are closed during combat");
  }
  const auto found = shops_.find(shop_.shop_id);
  if (found == shops_.end()) {
    return reject("unknown shop");
  }
  const ShopDef& shop = found->second;
  const std::string item_id = intent.action_id.empty() ? intent.target_id : intent.action_id;
  const int quantity = intent.quantity > 0 ? intent.quantity : 1;
  const ShopStockEntry* entry = nullptr;
  std::size_t index = 0;
  for (std::size_t i = 0; i < shop.stock.size(); ++i) {
    if (lower_copy(shop.stock[i].item_id) == lower_copy(item_id)) {
      entry = &shop.stock[i];
      index = i;
      break;
    }
  }
  if (entry == nullptr) {
    return reject("that item is not sold here");
  }
  if (!evaluate_conditions(entry->conditions, actor, narrative_, *this)) {
    return reject("that stock is not available");
  }
  const ItemDef* item = find_item(items_, entry->item_id);
  if (item == nullptr) {
    return reject("unknown item");
  }
  auto& runtime = shop_stock_[shop.id];
  if (index >= runtime.size()) {
    return reject("shop stock is missing");
  }
  if (!runtime[index].infinite && runtime[index].remaining < quantity) {
    return reject("the shop does not have that many");
  }
  const int unit = shop_buy_price_copper(shop, *entry, *item);
  if (unit <= 0) {
    return reject("that item has no price");
  }
  const int total = unit * quantity;
  if (!spend_gold(actor, total, shop.name)) {
    return reject("not enough gold");
  }
  add_item(actor.inventory, items_, item->id, quantity);
  if (!runtime[index].infinite) {
    runtime[index].remaining -= quantity;
  }
  recompute_loadout(actor, items_, bus_);
  refresh_collect_objectives();
  refresh_shop_view(actor);
  log_line(actor.name + " buys " + item->name + " x" + std::to_string(quantity));
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_shop_sell(Actor& actor, const Intent& intent) {
  if (!shop_.active) {
    return reject("no shop is open");
  }
  if (mode_ == PlayMode::Combat) {
    return reject("shops are closed during combat");
  }
  const auto found = shops_.find(shop_.shop_id);
  if (found == shops_.end()) {
    return reject("unknown shop");
  }
  const std::string instance = intent.item_instance.empty() ? intent.action_id : intent.item_instance;
  ItemStack* stack = find_stack_mut(actor.inventory, instance);
  if (stack == nullptr) {
    stack = const_cast<ItemStack*>(find_stack_by_item(actor.inventory, instance));
  }
  if (stack == nullptr || stack->quantity <= 0) {
    return reject("item is not in inventory");
  }
  const int quantity = intent.quantity > 0 ? std::min(intent.quantity, stack->quantity) : 1;
  const ItemDef* item = find_item(items_, stack->item_id);
  if (item == nullptr) {
    return reject("unknown item");
  }
  const int unit = shop_sell_price_copper(found->second, *item);
  if (unit <= 0) {
    return reject("the shop will not buy that item");
  }
  stack->quantity -= quantity;
  actor.inventory.items.erase(
      std::remove_if(actor.inventory.items.begin(), actor.inventory.items.end(),
                     [](const ItemStack& row) { return row.quantity <= 0; }),
      actor.inventory.items.end());
  grant_gold(actor, unit * quantity, found->second.name);
  recompute_loadout(actor, items_, bus_);
  refresh_collect_objectives();
  refresh_shop_view(actor);
  log_line(actor.name + " sells " + item->name + " x" + std::to_string(quantity));
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_give_gold(Actor& actor, const Intent& intent) {
  Actor* target = find_actor(intent.target_id);
  if (target == nullptr || target->side != Side::Party) {
    return reject("gold can only be given to a party member");
  }
  if (target->id == actor.id) {
    return reject("cannot give gold to yourself");
  }
  const int copper = intent.copper > 0 ? intent.copper : intent.quantity;
  if (copper <= 0) {
    return reject("gold amount must be positive");
  }
  if (!spend_gold(actor, copper, "transfer")) {
    return reject("not enough gold");
  }
  grant_gold(*target, copper, "transfer from " + actor.name);
  IntentResult result;
  result.ok = true;
  return result;
}

IntentResult Encounter::resolve_close_shop(Actor& actor, const Intent& intent) {
  (void)actor;
  (void)intent;
  close_shop();
  IntentResult result;
  result.ok = true;
  return result;
}

}  // namespace hexcore

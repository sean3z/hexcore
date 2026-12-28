// SPDX-License-Identifier: Apache-2.0
#include "hexcore/lint.hpp"

#include "hexcore/assets.hpp"
#include "hexcore/campaign.hpp"
#include "hexcore/content.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/error.hpp"
#include "hexcore/files.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/models.hpp"
#include "hexcore/narrative.hpp"
#include "hexcore/shop.hpp"
#include "hexcore/sounds.hpp"
#include "hexcore/pack.hpp"
#include "hexcore/rules.hpp"
#include "yaml_io.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string relative_to(const fs::path& root, const fs::path& path) {
  std::error_code ec;
  const fs::path rel = fs::relative(path, root, ec);
  if (ec || rel.empty()) {
    return path.string();
  }
  return rel.generic_string();
}

bool is_yaml(const fs::path& path) {
  return path.extension() == ".yaml" || path.extension() == ".yml";
}

std::vector<fs::path> list_yaml(const fs::path& dir) {
  std::vector<fs::path> files;
  if (!fs::exists(dir) || !fs::is_directory(dir)) {
    return files;
  }
  for (const auto& entry : fs::directory_iterator(dir)) {
    if (entry.is_regular_file() && is_yaml(entry.path())) {
      files.push_back(entry.path());
    }
  }
  std::sort(files.begin(), files.end());
  return files;
}

struct PackLayout {
  fs::path input;
  fs::path pack_root;
  fs::path data_root;
  fs::path schema_root;
  fs::path repo_root;
  fs::path asset_root;
  std::string pack_name = "srd51";
};

PackLayout resolve_layout(const fs::path& input) {
  PackLayout layout;
  layout.input = fs::absolute(input);
  fs::path cursor = layout.input;
  if (fs::is_regular_file(cursor)) {
    cursor = cursor.parent_path();
  }
  auto looks_like_pack = [](const fs::path& dir) {
    return fs::exists(dir / "campaigns") || fs::exists(dir / "items") || fs::exists(dir / "encounters") ||
           fs::exists(dir / "creatures");
  };
  if (looks_like_pack(cursor)) {
    layout.pack_root = cursor;
    layout.pack_name = cursor.filename().string();
    layout.data_root = cursor.parent_path();
  } else if (fs::exists(cursor / "srd51") && looks_like_pack(cursor / "srd51")) {
    layout.data_root = cursor;
    layout.pack_root = cursor / "srd51";
  } else {
    fs::path walk = cursor;
    bool found = false;
    while (walk.has_parent_path() && walk != walk.parent_path()) {
      if (looks_like_pack(walk)) {
        layout.pack_root = walk;
        layout.pack_name = walk.filename().string();
        layout.data_root = walk.parent_path();
        found = true;
        break;
      }
      if (fs::exists(walk / "srd51") && looks_like_pack(walk / "srd51")) {
        layout.data_root = walk;
        layout.pack_root = walk / "srd51";
        found = true;
        break;
      }
      if (fs::exists(walk / "data" / "srd51")) {
        layout.repo_root = walk;
        layout.data_root = walk / "data";
        layout.pack_root = walk / "data" / "srd51";
        found = true;
        break;
      }
      walk = walk.parent_path();
    }
    if (!found) {
      layout.pack_root = cursor;
      layout.data_root = cursor.parent_path();
      layout.pack_name = cursor.filename().string();
    }
  }

  auto find_repo = [](fs::path start) {
    fs::path walk = start;
    while (true) {
      if (fs::exists(walk / "schemas" / "v1") &&
          (fs::exists(walk / "assets") || fs::exists(walk / "data"))) {
        return walk;
      }
      if (!walk.has_parent_path() || walk == walk.parent_path()) {
        break;
      }
      walk = walk.parent_path();
    }
    return start;
  };
  if (layout.repo_root.empty()) {
    layout.repo_root = find_repo(layout.pack_root);
  }
  if (const char* schema_root = std::getenv("HEXCORE_SCHEMA_ROOT")) {
    if (schema_root[0] != '\0') {
      layout.schema_root = schema_root;
    }
  }
  if (layout.schema_root.empty()) {
    layout.schema_root = layout.input / "schemas" / "v1";
  }
  if (const char* data_root = std::getenv("HEXCORE_DATA_ROOT")) {
    if (data_root[0] != '\0') {
      layout.data_root = data_root;
    }
  }
  if (const char* asset_root = std::getenv("HEXCORE_ASSET_ROOT")) {
    if (asset_root[0] != '\0') {
      layout.asset_root = asset_root;
    }
  }
  return layout;
}

void catch_load(DiagnosticBag& bag, const std::string& file, auto&& fn) {
  try {
    fn();
  } catch (const std::exception& ex) {
    bag.add_from_exception(file, ex);
  }
}

bool asset_exists(const PackLayout& layout, const std::string& ref) {
  if (ref.empty()) {
    return true;
  }
  if (layout.asset_root.empty()) {
    return true;
  }
  std::vector<fs::path> candidates;
  if (ref.rfind("res://", 0) == 0) {
    const std::string rest = ref.substr(6);
    candidates.push_back(layout.asset_root / rest);
    if (rest.rfind("assets/", 0) == 0) {
      candidates.push_back(layout.asset_root / rest.substr(7));
    }
    if (rest.rfind("maps/", 0) == 0) {
      candidates.push_back(layout.asset_root / "maps" / rest.substr(5));
    }
  } else {
    candidates.push_back(layout.asset_root / ref);
    candidates.push_back(layout.pack_root / ref);
  }
  for (const fs::path& candidate : candidates) {
    if (fs::exists(candidate)) {
      return true;
    }
  }
  return false;
}

struct FileLoc {
  std::string file;
  int line = 1;
  int col = 1;
};

FileLoc locate_text(const fs::path& abs, const std::string& rel, const std::string& needle) {
  std::ifstream in(abs);
  std::string line;
  int number = 0;
  while (std::getline(in, line)) {
    ++number;
    const auto pos = line.find(needle);
    if (pos != std::string::npos) {
      return FileLoc{rel, number, static_cast<int>(pos) + 1};
    }
  }
  return FileLoc{rel, 1, 1};
}

std::string peek_id(const fs::path& path) {
  std::ifstream in(path);
  std::string line;
  while (std::getline(in, line)) {
    const auto pos = line.find("id:");
    if (pos == std::string::npos) {
      continue;
    }
    std::string value = line.substr(pos + 3);
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
      value.erase(value.begin());
    }
    if (!value.empty() && value.front() == '"' && value.back() == '"') {
      value = value.substr(1, value.size() - 2);
    }
    return value;
  }
  return path.stem().string();
}

void check_asset(DiagnosticBag& bag, const PackLayout& layout, const FileLoc& loc,
                 const std::string& ref, const std::string& key_path) {
  if (ref.empty() || layout.asset_root.empty()) {
    return;
  }
  if (looks_like_asset_id(ref)) {
    const ResolvedAsset resolved = resolve_asset(ref);
    if (!resolved.found) {
      bag.warning(loc.file, loc.line, loc.col, "missing asset: " + ref, key_path);
    }
    return;
  }
  const std::string resolved = resolve_asset_ref(layout.pack_root.string(), ref);
  if (!asset_exists(layout, resolved)) {
    bag.warning(loc.file, loc.line, loc.col, "missing asset: " + ref, key_path);
  }
}

void check_tint(DiagnosticBag& bag, const FileLoc& loc, const std::string& tint,
                const std::string& key_path) {
  if (!valid_model_tint(tint)) {
    bag.error(loc.file, loc.line, loc.col, "tint must be #RGB, #RRGGBB, or #RRGGBBAA", key_path);
  }
}

void check_model_ref(DiagnosticBag& bag, const PackLayout& layout, const ModelCatalog& models,
                     const FileLoc& loc, const std::string& ref, const std::string& key_path,
                     bool check_assets) {
  if (ref.empty()) {
    return;
  }
  if (looks_like_model_path(ref)) {
    if (check_assets) {
      check_asset(bag, layout, loc, ref, key_path);
    }
    return;
  }
  const ModelBase* base = find_model_base(models, ref);
  if (base == nullptr) {
    bag.error(loc.file, loc.line, loc.col, "unknown model id: " + ref, key_path);
    return;
  }
  if (check_assets) {
    if (!asset_exists(layout, looks_like_asset_id(base->path) ? resolve_model_asset(base->path).path
                                                              : base->path) &&
        extras_model_id(models, *base) && !model_id_fallback(models, base->id).empty()) {
      const ModelBase* fallback = find_model_base(models, model_id_fallback(models, base->id));
      if (fallback != nullptr) {
        check_asset(bag, layout, loc, fallback->path, key_path);
        return;
      }
    }
    check_asset(bag, layout, loc, base->path, key_path);
  }
}

struct LoadedPack {
  PackLayout layout;
  ItemCatalog items;
  std::unordered_map<std::string, Creature> creatures;
  std::unordered_map<std::string, Character> characters;
  std::unordered_map<std::string, EncounterDef> encounters;
  std::unordered_map<std::string, EncounterDef> encounters_by_rel;
  std::unordered_map<std::string, NpcDef> npcs;
  std::unordered_map<std::string, DialogueDef> dialogues;
  std::unordered_map<std::string, QuestDef> quests;
  std::unordered_map<std::string, CampaignDef> campaigns;
  std::unordered_map<std::string, ShopDef> shops;
  SoundMap sounds;
  bool sounds_loaded = false;
  std::unordered_map<std::string, ClassDef> classes;
  std::unordered_map<std::string, RaceDef> races;
  ModelCatalog models;
  std::unordered_map<std::string, std::string> files_by_id;
  std::unordered_map<std::string, fs::path> abs_by_id;
  std::unordered_map<std::string, FileLoc> loc_by_id;
  std::unordered_set<std::string> failed_dialogues;
  std::unordered_set<std::string> failed_quests;
  std::unordered_set<std::string> failed_encounters;
  std::unordered_set<std::string> failed_loot;
  bool dialogue_failed = false;
  bool quest_failed = false;
  bool campaign_failed = false;
};

FileLoc locate_id_node(const fs::path& abs, const std::string& rel) {
  try {
    yaml_io::SourceScope scope(abs.string(), {});
    auto parsed = yaml_io::parse_yaml_file(abs.string());
    const auto root = parsed.tree.rootref();
    if (yaml_io::has_child(root, "id")) {
      const yaml_io::SourceLocation loc = yaml_io::location_of(root["id"]);
      return FileLoc{rel, loc.line, loc.col};
    }
  } catch (...) {
  }
  return locate_text(abs, rel, "id:");
}

void remember_id(DiagnosticBag& bag, LoadedPack& pack, const std::string& id, const std::string& file,
                 const std::string& kind, const fs::path& path) {
  const std::string key = kind + ":" + lower_copy(id);
  const FileLoc loc = locate_id_node(path, file);
  auto found = pack.files_by_id.find(key);
  if (found != pack.files_by_id.end()) {
    const FileLoc& previous = pack.loc_by_id[key];
    bag.error(loc.file, loc.line, loc.col,
              "duplicate " + kind + " id: " + id + " (also defined at " + previous.file + ":" +
                  std::to_string(previous.line) + ":" + std::to_string(previous.col) + ")",
              "id");
    return;
  }
  pack.files_by_id[key] = file;
  pack.loc_by_id[key] = loc;
}

void remember_path(LoadedPack& pack, const std::string& id, const std::string& kind,
                   const fs::path& path) {
  pack.abs_by_id[kind + ":" + lower_copy(id)] = path;
}

FileLoc loc_for(const LoadedPack& pack, const std::string& kind, const std::string& id,
                const std::string& needle) {
  const std::string key = kind + ":" + lower_copy(id);
  const std::string file = pack.files_by_id.count(key) ? pack.files_by_id.at(key) : kind;
  auto abs = pack.abs_by_id.find(key);
  if (abs == pack.abs_by_id.end()) {
    return FileLoc{file, 1, 1};
  }
  return locate_text(abs->second, file, needle);
}

void load_pack(LoadedPack& pack, DiagnosticBag& bag) {
  const PackLayout& layout = pack.layout;
  const std::string schema = layout.schema_root.string();

  for (const fs::path& path : list_yaml(layout.pack_root / "items")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      ItemDef item = load_item_file(path.string(), schema + "/item.schema.yaml");
      remember_id(bag, pack, item.id, file, "item", path);
      remember_path(pack, item.id, "item", path);
      pack.items.items[lower_copy(item.id)] = std::move(item);
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "loot")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      LootTable table = load_loot_table_file(path.string(), schema + "/loot.schema.yaml");
      remember_id(bag, pack, table.id, file, "loot", path);
      remember_path(pack, table.id, "loot", path);
      pack.items.loot_tables[table.id] = table;
      pack.items.loot_tables[path.stem().string()] = std::move(table);
    });
    if (pack.items.loot_tables.count(path.stem().string()) == 0) {
      pack.failed_loot.insert(path.stem().string());
      pack.failed_loot.insert(peek_id(path));
      pack.failed_loot.insert(file);
      pack.failed_loot.insert("srd51/loot/" + path.filename().string());
      pack.failed_loot.insert("loot/" + path.filename().string());
    }
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "creatures")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      Creature creature = load_creature_file(path.string(), schema + "/creature.schema.yaml");
      remember_id(bag, pack, creature.id, file, "monster", path);
      remember_path(pack, creature.id, "monster", path);
      pack.creatures[creature.id] = creature;
      pack.creatures[path.stem().string()] = std::move(creature);
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "spells")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      const Spell spell = load_spell_file(path.string(), schema + "/spell.schema.yaml");
      const std::string resolution = spell.resolution;
      const bool implied = !spell.damage.empty() || !spell.healing.empty() || !spell.save_ability.empty() ||
                           !spell.attack_kind.empty() || resolution == "spell_attack" || resolution == "auto" ||
                           resolution == "save" || resolution == "heal" || resolution == "buff" ||
                           resolution == "effect" || resolution == "utility" || resolution == "teleport" ||
                           resolution == "reaction";
      if (!implied) {
        bag.error(file, 1, 1, "spell resolution is not implemented", "resolution");
      }
      if (resolution == "buff" && spell.description.find("not implemented") != std::string::npos) {
        bag.error(file, 1, 1, "buff or control spell has no implemented effect", "resolution");
      }
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "model_bases")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      ModelBase base = load_model_base_file(path.string(), schema + "/model_base.schema.yaml");
      std::string key = lower_copy(base.id);
      const auto dot = key.rfind('.');
      if (dot != std::string::npos) {
        key = key.substr(dot + 1);
      }
      pack.models.bases[key] = std::move(base);
    });
  }
  if (fs::exists(layout.pack_root / "model_fallbacks.yaml")) {
    catch_load(bag, relative_to(layout.input, layout.pack_root / "model_fallbacks.yaml"), [&] {
      pack.models.fallbacks = load_model_fallbacks_file(
          (layout.pack_root / "model_fallbacks.yaml").string(), schema + "/model_fallback.schema.yaml");
      pack.models.id_fallbacks = load_model_id_fallbacks_file(
          (layout.pack_root / "model_fallbacks.yaml").string(), schema + "/model_fallback.schema.yaml");
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "classes")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      ClassDef class_def = load_class_file(path.string(), schema + "/class.schema.yaml");
      pack.classes[lower_copy(class_def.name)] = std::move(class_def);
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "races")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      RaceDef race = load_race_file(path.string(), schema + "/race.schema.yaml");
      pack.races[lower_copy(race.name)] = std::move(race);
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "backgrounds")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file,
               [&] { load_background_file(path.string(), schema + "/background.schema.yaml"); });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "lights")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] { load_light_file(path.string(), schema + "/light.schema.yaml"); });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "characters")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      Character character = load_character_file(path.string(), schema + "/character.schema.yaml");
      remember_id(bag, pack, character.id, file, "character", path);
      pack.characters[character.id] = std::move(character);
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "dialogue")) {
    const std::string file = relative_to(layout.input, path);
    try {
      DialogueDef dialogue = load_dialogue_file(path.string(), schema + "/dialogue.schema.yaml");
      remember_id(bag, pack, dialogue.id, file, "dialogue", path);
      remember_path(pack, dialogue.id, "dialogue", path);
      pack.dialogues[dialogue.id] = dialogue;
      pack.dialogues[path.stem().string()] = std::move(dialogue);
    } catch (const std::exception& ex) {
      bag.add_from_exception(file, ex);
      pack.dialogue_failed = true;
      pack.failed_dialogues.insert(peek_id(path));
      pack.failed_dialogues.insert(path.stem().string());
    }
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "quests")) {
    const std::string file = relative_to(layout.input, path);
    try {
      QuestDef quest = load_quest_file(path.string(), schema + "/quest.schema.yaml");
      remember_id(bag, pack, quest.id, file, "quest", path);
      remember_path(pack, quest.id, "quest", path);
      pack.quests[quest.id] = quest;
      pack.quests[path.stem().string()] = std::move(quest);
    } catch (const std::exception& ex) {
      bag.add_from_exception(file, ex);
      pack.quest_failed = true;
      pack.failed_quests.insert(peek_id(path));
    }
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "npcs")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      NpcDef npc = load_npc_file(path.string(), schema + "/npc.schema.yaml",
                                 schema + "/creature.schema.yaml", layout.data_root.string());
      remember_id(bag, pack, npc.id, file, "npc", path);
      remember_path(pack, npc.id, "npc", path);
      pack.npcs[npc.id] = npc;
      pack.npcs[path.stem().string()] = std::move(npc);
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "encounters")) {
    const std::string file = relative_to(layout.input, path);
    try {
      EncounterDef encounter = load_encounter_file(path.string(), schema + "/encounter.schema.yaml");
      remember_id(bag, pack, encounter.id, file, "encounter", path);
      remember_path(pack, encounter.id, "encounter", path);
      pack.encounters[encounter.id] = encounter;
      const std::string rel = layout.pack_name + "/encounters/" + path.filename().string();
      pack.encounters_by_rel[rel] = encounter;
      pack.encounters_by_rel["srd51/encounters/" + path.filename().string()] = encounter;
      pack.encounters_by_rel["encounters/" + path.filename().string()] = std::move(encounter);
    } catch (const std::exception& ex) {
      bag.add_from_exception(file, ex);
      pack.failed_encounters.insert(layout.pack_name + "/encounters/" + path.filename().string());
      pack.failed_encounters.insert("encounters/" + path.filename().string());
    }
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "shops")) {
    const std::string file = relative_to(layout.input, path);
    catch_load(bag, file, [&] {
      ShopDef shop = load_shop_file(path.string(), schema + "/shop.schema.yaml");
      remember_id(bag, pack, shop.id, file, "shop", path);
      remember_path(pack, shop.id, "shop", path);
      pack.shops[shop.id] = shop;
      pack.shops[path.stem().string()] = std::move(shop);
    });
  }
  for (const fs::path& path : list_yaml(layout.pack_root / "campaigns")) {
    const std::string file = relative_to(layout.input, path);
    try {
      CampaignDef campaign = load_campaign_file(path.string(), schema + "/campaign.schema.yaml");
      remember_id(bag, pack, campaign.id, file, "campaign", path);
      remember_path(pack, campaign.id, "campaign", path);
      pack.campaigns[campaign.id] = std::move(campaign);
    } catch (const std::exception& ex) {
      bag.add_from_exception(file, ex);
      pack.campaign_failed = true;
    }
  }

  const fs::path sounds_path = layout.pack_root / "sounds.yaml";
  if (fs::exists(sounds_path)) {
    catch_load(bag, relative_to(layout.input, sounds_path), [&] {
      pack.sounds = load_sound_map_file(sounds_path.string(), schema + "/sounds.schema.yaml");
      pack.sounds_loaded = true;
    });
  }

  fs::path rules_path = layout.data_root / "rules.yaml";
  if (!fs::exists(rules_path)) {
    rules_path = layout.repo_root / "examples" / "rules.yaml";
  }
  if (fs::exists(rules_path)) {
    catch_load(bag, relative_to(layout.input, rules_path), [&] {
      load_rules_file(rules_path.string(), schema + "/rules.schema.yaml");
    });
  }
}

bool has_item(const LoadedPack& pack, const std::string& id) {
  return find_item(pack.items, id) != nullptr;
}

bool loot_failed(const LoadedPack& pack, const std::string& id) {
  if (pack.failed_loot.count(id) != 0) {
    return true;
  }
  const auto slash = id.find_last_of('/');
  if (slash != std::string::npos) {
    std::string stem = id.substr(slash + 1);
    if (stem.size() > 5 && stem.substr(stem.size() - 5) == ".yaml") {
      stem = stem.substr(0, stem.size() - 5);
    }
    return pack.failed_loot.count(stem) != 0;
  }
  return false;
}

bool has_loot(const LoadedPack& pack, const std::string& id) {
  if (pack.items.loot_tables.count(id) != 0) {
    return true;
  }
  const auto slash = id.find_last_of('/');
  if (slash != std::string::npos) {
    std::string stem = id.substr(slash + 1);
    if (stem.size() > 5 && stem.substr(stem.size() - 5) == ".yaml") {
      stem = stem.substr(0, stem.size() - 5);
    }
    return pack.items.loot_tables.count(stem) != 0;
  }
  return false;
}

void validate_cross_refs(LoadedPack& pack, DiagnosticBag& bag, const LintOptions& options) {
  const PackLayout& layout = pack.layout;

  for (const auto& [id, table] : pack.items.loot_tables) {
    if (id != table.id && pack.items.loot_tables.count(table.id) != 0 && id == table.id) {
      continue;
    }
    if (id != table.id) {
      continue;
    }
    for (const LootEntry& entry : table.fixed) {
      if (!has_item(pack, entry.item_id)) {
        const FileLoc loc = loc_for(pack, "loot", id, entry.item_id);
        bag.error(loc.file, loc.line, loc.col, "loot table references unknown item: " + entry.item_id,
                  "fixed.item");
      }
    }
    for (const LootRoll& roll : table.rolls) {
      for (const LootEntry& entry : roll.entries) {
        if (!has_item(pack, entry.item_id)) {
          const FileLoc loc = loc_for(pack, "loot", id, entry.item_id);
          bag.error(loc.file, loc.line, loc.col,
                    "loot table references unknown item: " + entry.item_id, "rolls.item");
        }
      }
    }
  }

  for (const auto& [id, shop] : pack.shops) {
    if (id != shop.id) {
      continue;
    }
    for (const ShopStockEntry& entry : shop.stock) {
      if (!has_item(pack, entry.item_id)) {
        const FileLoc loc = loc_for(pack, "shop", id, entry.item_id);
        bag.error(loc.file, loc.line, loc.col, "shop stock references unknown item: " + entry.item_id,
                  "stock.item");
      }
      for (const DialogueCondition& condition : entry.conditions) {
        const std::string kind = lower_copy(condition.kind);
        if (kind == "item" &&
            !has_item(pack, condition.key.empty() ? condition.value : condition.key)) {
          const std::string item = condition.key.empty() ? condition.value : condition.key;
          const FileLoc loc = loc_for(pack, "shop", id, item);
          bag.error(loc.file, loc.line, loc.col, "unknown item id: " + item, "stock.conditions.item");
        } else if (kind == "quest" && pack.quests.count(condition.key) == 0) {
          const FileLoc loc = loc_for(pack, "shop", id, condition.key);
          bag.error(loc.file, loc.line, loc.col, "unknown quest id: " + condition.key,
                    "stock.conditions.quest");
        }
      }
    }
  }

  if (options.check_assets) {
    for (const auto& [id, base] : pack.models.bases) {
      (void)id;
      const FileLoc loc{"model_bases/" + base.id + ".yaml", 1, 1};
      if (!asset_exists(layout, looks_like_asset_id(base.path) ? resolve_model_asset(base.path).path
                                                               : base.path) &&
          extras_model_id(pack.models, base)) {
        const std::string fallback_id = model_id_fallback(pack.models, base.id);
        if (fallback_id.empty()) {
          bag.error(loc.file, loc.line, loc.col, "extras model id missing fallback: " + base.id,
                    "path");
          continue;
        }
        const ModelBase* fallback = find_model_base(pack.models, fallback_id);
        if (fallback == nullptr) {
          bag.error(loc.file, loc.line, loc.col, "unknown model id: " + fallback_id, "path");
          continue;
        }
        check_asset(bag, layout, loc, fallback->path, "path");
        continue;
      }
      check_asset(bag, layout, loc, base.path, "path");
    }
  }
  for (const ModelFallback& entry : pack.models.fallbacks) {
    if (find_model_base(pack.models, entry.base) == nullptr) {
      bag.error("model_fallbacks.yaml", 1, 1, "unknown model id: " + entry.base, "entries.base");
    }
  }
  for (const auto& [id, base] : pack.models.bases) {
    (void)id;
    if (!extras_model_id(pack.models, base)) {
      continue;
    }
    const std::string fallback_id = model_id_fallback(pack.models, base.id);
    if (fallback_id.empty()) {
      bag.error("model_bases/" + base.id + ".yaml", 1, 1,
                "extras model id missing fallback: " + base.id, "id");
    } else if (find_model_base(pack.models, fallback_id) == nullptr) {
      bag.error("model_fallbacks.yaml", 1, 1, "unknown model id: " + fallback_id, "models.base");
    }
  }
  for (const ModelIdFallback& entry : pack.models.id_fallbacks) {
    if (find_model_base(pack.models, entry.id) == nullptr) {
      bag.error("model_fallbacks.yaml", 1, 1, "unknown model id: " + entry.id, "models.id");
    }
    if (find_model_base(pack.models, entry.base) == nullptr) {
      bag.error("model_fallbacks.yaml", 1, 1, "unknown model id: " + entry.base, "models.base");
    }
  }
  for (const auto& [id, item] : pack.items.items) {
    if (id != lower_copy(item.id)) {
      continue;
    }
    check_model_ref(bag, layout, pack.models, loc_for(pack, "item", item.id, "model:"), item.model,
                    "model", options.check_assets);
  }
  for (const auto& [id, class_def] : pack.classes) {
    check_model_ref(bag, layout, pack.models, FileLoc{"classes/" + id + ".yaml", 1, 1}, class_def.model,
                    "model", options.check_assets);
    check_tint(bag, FileLoc{"classes/" + id + ".yaml", 1, 1}, class_def.model_tint, "model_tint");
  }
  for (const auto& [id, race] : pack.races) {
    check_model_ref(bag, layout, pack.models, FileLoc{"races/" + id + ".yaml", 1, 1}, race.model,
                    "model", options.check_assets);
    check_tint(bag, FileLoc{"races/" + id + ".yaml", 1, 1}, race.model_tint, "model_tint");
  }

  for (const auto& [id, character] : pack.characters) {
    if (options.check_assets && !character.portrait.empty()) {
      check_asset(bag, layout, FileLoc{"characters/" + id + ".yaml", 1, 1}, character.portrait,
                  "portrait");
    }
  }

  for (const auto& [id, creature] : pack.creatures) {
    if (id != creature.id) {
      continue;
    }
    if (!creature.loot_table.empty() && !has_loot(pack, creature.loot_table)) {
      const FileLoc loc = loc_for(pack, "monster", id, "loot_table:");
      if (loot_failed(pack, creature.loot_table)) {
        bag.note(loc.file, loc.line, loc.col,
                 "loot table not checked because it failed to load: " + creature.loot_table,
                 "loot_table");
      } else {
        bag.error(loc.file, loc.line, loc.col, "unknown loot table: " + creature.loot_table,
                  "loot_table");
      }
    }
    check_model_ref(bag, layout, pack.models, loc_for(pack, "monster", id, "model:"), creature.model,
                    "model", options.check_assets);
    check_tint(bag, loc_for(pack, "monster", id, "model_tint:"), creature.model_tint, "model_tint");
    if (options.check_assets && !creature.portrait.empty()) {
      check_asset(bag, layout, loc_for(pack, "monster", id, creature.portrait), creature.portrait,
                  "portrait");
    }
    if (creature.legendary.count > 0) {
      for (const LegendaryOption& option : creature.legendary.options) {
        if (option.kind == "attack" && !option.attack.empty()) {
          bool found_attack = false;
          for (const WeaponAttack& attack : creature.attacks) {
            if (attack.name == option.attack) {
              found_attack = true;
            }
          }
          if (!found_attack) {
            const FileLoc loc = loc_for(pack, "monster", id, option.attack);
            bag.error(loc.file, loc.line, loc.col,
                      "legendary action references unknown attack: " + option.attack,
                      "legendary_actions.attack");
          }
        }
      }
    }
  }

  for (const auto& [id, npc] : pack.npcs) {
    if (id != npc.id) {
      continue;
    }
    if (!npc.pose.empty() && npc.pose != "idle" && npc.pose != "sit") {
      const FileLoc loc = loc_for(pack, "npc", id, "pose:");
      bag.error(loc.file, loc.line, loc.col, "pose must be idle or sit", "pose");
    }
    if (!npc.dialogue.empty() && pack.dialogues.count(npc.dialogue) == 0) {
      const FileLoc loc = loc_for(pack, "npc", id, "dialogue:");
      if (pack.failed_dialogues.count(npc.dialogue) != 0 || pack.dialogue_failed) {
        bag.note(loc.file, loc.line, loc.col,
                 "dialogue id not checked because dialogue failed to load: " + npc.dialogue,
                 "dialogue");
      } else {
        bag.error(loc.file, loc.line, loc.col, "unknown dialogue id: " + npc.dialogue, "dialogue");
      }
    }
    if (!npc.stat_block.empty()) {
      const fs::path stat = layout.data_root / npc.stat_block;
      if (!fs::exists(stat) && !fs::exists(layout.pack_root / npc.stat_block)) {
        const FileLoc loc = loc_for(pack, "npc", id, "stat_block:");
        bag.error(loc.file, loc.line, loc.col, "unknown stat_block: " + npc.stat_block, "stat_block");
      }
    }
    check_model_ref(bag, layout, pack.models, loc_for(pack, "npc", id, "model:"), npc.model, "model",
                    options.check_assets);
    check_tint(bag, loc_for(pack, "npc", id, "model_tint:"), npc.model_tint, "model_tint");
    if (options.check_assets && !npc.portrait.empty()) {
      check_asset(bag, layout, loc_for(pack, "npc", id, npc.portrait), npc.portrait, "portrait");
    }
  }

  std::unordered_set<std::string> flags_set;
  std::unordered_set<std::string> flags_read;
  std::unordered_map<std::string, std::string> flag_read_file;

  auto note_effects = [&](const std::vector<DialogueEffect>& effects, const std::string& kind,
                          const std::string& id) {
    for (const DialogueEffect& effect : effects) {
      const std::string type = lower_copy(effect.type);
      if (type == "set_flag") {
        flags_set.insert(effect.key);
      } else if (type == "give_item" || type == "take_item") {
        if (!has_item(pack, effect.key)) {
          const FileLoc loc = loc_for(pack, kind, id, effect.key);
          bag.error(loc.file, loc.line, loc.col, "unknown item id: " + effect.key, type + ".key");
        }
      } else if (type == "start_quest" || type == "advance_quest") {
        if (pack.quests.count(effect.key) == 0) {
          const FileLoc loc = loc_for(pack, kind, id, effect.key);
          if (pack.failed_quests.count(effect.key) != 0 || pack.quest_failed) {
            bag.note(loc.file, loc.line, loc.col,
                     "quest id not checked because quest failed to load: " + effect.key, type + ".key");
          } else {
            bag.error(loc.file, loc.line, loc.col, "unknown quest id: " + effect.key, type + ".key");
          }
        }
      } else if (type == "open_shop") {
        if (pack.shops.count(effect.key) == 0) {
          const FileLoc loc = loc_for(pack, kind, id, effect.key);
          bag.error(loc.file, loc.line, loc.col, "unknown shop id: " + effect.key, type + ".key");
        }
      } else if (type == "open_door") {
        bool found = false;
        for (const auto& [cid, campaign] : pack.campaigns) {
          for (const CampaignDoor& door : campaign.doors) {
            if (door.id == effect.key) {
              found = true;
            }
          }
        }
        if (!found) {
          const FileLoc loc = loc_for(pack, kind, id, effect.key);
          if (pack.campaign_failed) {
            bag.note(loc.file, loc.line, loc.col,
                     "door id not checked because campaign failed to load: " + effect.key,
                     type + ".key");
          } else {
            bag.error(loc.file, loc.line, loc.col, "unknown door id: " + effect.key, type + ".key");
          }
        }
      }
    }
  };

  for (const auto& [id, dialogue] : pack.dialogues) {
    if (id != dialogue.id) {
      continue;
    }
    for (const DialogueNode& node : dialogue.nodes) {
      note_effects(node.effects, "dialogue", id);
      for (const DialogueResponse& response : node.responses) {
        note_effects(response.effects, "dialogue", id);
        if (response.check.present && !response.check.skill.empty() &&
            std::string(skill_ability(response.check.skill)).empty()) {
          const FileLoc loc = loc_for(pack, "dialogue", id, response.check.skill);
          bag.error(loc.file, loc.line, loc.col, "unknown skill: " + response.check.skill,
                    "check.skill");
        }
        for (const DialogueCondition& condition : response.conditions) {
          const std::string kind = lower_copy(condition.kind);
          if (kind == "flag") {
            flags_read.insert(condition.key);
            flag_read_file[condition.key] = loc_for(pack, "dialogue", id, condition.key).file;
          } else if (kind == "item" && !has_item(pack, condition.key.empty() ? condition.value
                                                                            : condition.key)) {
            const std::string item = condition.key.empty() ? condition.value : condition.key;
            const FileLoc loc = loc_for(pack, "dialogue", id, item);
            bag.error(loc.file, loc.line, loc.col, "unknown item id: " + item, "conditions.item");
          } else if (kind == "quest" && pack.quests.count(condition.key) == 0) {
            const FileLoc loc = loc_for(pack, "dialogue", id, condition.key);
            bag.error(loc.file, loc.line, loc.col, "unknown quest id: " + condition.key,
                      "conditions.quest");
          } else if (kind == "gold") {
            if (!condition.has_min || condition.min < 0) {
              const FileLoc loc = loc_for(pack, "dialogue", id, "gold");
              bag.error(loc.file, loc.line, loc.col, "gold condition needs a non-negative min (gp)",
                        "conditions.gold");
            }
          } else if (kind == "skill" &&
                     std::string(skill_ability(condition.key.empty() ? condition.value : condition.key))
                         .empty()) {
            const std::string skill = condition.key.empty() ? condition.value : condition.key;
            const FileLoc loc = loc_for(pack, "dialogue", id, skill);
            bag.error(loc.file, loc.line, loc.col, "unknown skill: " + skill, "conditions.skill");
          }
        }
      }
    }
  }

  std::unordered_set<std::string> spawn_ids;
  std::unordered_set<std::string> npc_spawns;
  std::unordered_set<std::string> monster_spawns;
  std::unordered_set<std::string> room_ids;
  std::unordered_set<std::string> produced_items;

  for (const auto& [id, encounter] : pack.encounters) {
    if (id != encounter.id) {
      continue;
    }
    if (options.check_assets) {
      check_asset(bag, layout, loc_for(pack, "encounter", id, "scene:"), encounter.map_scene,
                  "map.scene");
      if (!encounter.immersion.ambient.empty()) {
        check_asset(bag, layout, loc_for(pack, "encounter", id, encounter.immersion.ambient),
                    encounter.immersion.ambient, "immersion.ambient");
      }
      if (!encounter.immersion.music.empty()) {
        check_asset(bag, layout, loc_for(pack, "encounter", id, encounter.immersion.music),
                    encounter.immersion.music, "immersion.music");
      }
    }
    if (encounter.rest != "none" && encounter.rest != "short" && encounter.rest != "long") {
      const FileLoc loc = loc_for(pack, "encounter", id, "rest:");
      bag.error(loc.file, loc.line, loc.col, "rest must be none, short, or long", "rest");
    }
    if (!encounter.rest_interrupt.encounter.empty()) {
      if (encounter.rest_interrupt.chance < 0 || encounter.rest_interrupt.chance > 100) {
        const FileLoc loc = loc_for(pack, "encounter", id, "chance:");
        bag.error(loc.file, loc.line, loc.col, "rest_interrupt chance must be between 0 and 100",
                  "rest_interrupt.chance");
      }
      const std::string ref = encounter.rest_interrupt.encounter;
      const bool known = pack.encounters.count(ref) != 0 || pack.encounters_by_rel.count(ref) != 0;
      if (!known) {
        const FileLoc loc = loc_for(pack, "encounter", id, ref);
        bag.error(loc.file, loc.line, loc.col, "unknown rest_interrupt encounter: " + ref,
                  "rest_interrupt.encounter");
      }
    }
    if (!encounter.immersion.lighting.ambient_color.empty() &&
        !valid_model_tint(encounter.immersion.lighting.ambient_color)) {
      const FileLoc loc = loc_for(pack, "encounter", id, "ambient_color:");
      bag.error(loc.file, loc.line, loc.col, "ambient_color must be #RGB, #RRGGBB, or #RRGGBBAA",
                "immersion.lighting.ambient_color");
    }
    std::unordered_set<std::string> local_ids;
    auto take_spawn = [&](const std::string& spawn_id, const char* kind) {
      if (spawn_id.empty()) {
        return;
      }
      if (!local_ids.insert(spawn_id).second) {
        const FileLoc loc = loc_for(pack, "encounter", id, "id: " + spawn_id);
        bag.error(loc.file, loc.line, loc.col, std::string("duplicate spawn id: ") + spawn_id, kind);
      }
      spawn_ids.insert(spawn_id);
    };
    for (const EncounterSpawn& spawn : encounter.party) {
      take_spawn(spawn.instance_id, "party.id");
      const fs::path character = layout.pack_root / spawn.file;
      if (!fs::exists(character)) {
        const FileLoc loc = loc_for(pack, "encounter", id, spawn.file);
        bag.error(loc.file, loc.line, loc.col, "unknown character file: " + spawn.file, "party.file");
      } else {
        catch_load(bag, loc_for(pack, "encounter", id, spawn.file).file, [&] {
          Character pc = load_character_file(character.string(),
                                             layout.schema_root.string() + "/character.schema.yaml");
          for (const std::string& item : pc.equipment) {
            produced_items.insert(lower_copy(item));
          }
        });
      }
    }
    for (const EncounterSpawn& spawn : encounter.enemies) {
      take_spawn(spawn.instance_id, "enemies.id");
      monster_spawns.insert(spawn.instance_id);
      const fs::path creature = layout.pack_root / spawn.file;
      if (!fs::exists(creature)) {
        const FileLoc loc = loc_for(pack, "encounter", id, spawn.file);
        bag.error(loc.file, loc.line, loc.col, "unknown monster file: " + spawn.file, "enemies.file");
      }
    }
    for (const EncounterNpc& spawn : encounter.npcs) {
      take_spawn(spawn.instance_id, "npcs.id");
      npc_spawns.insert(spawn.instance_id);
      const fs::path npc_file = layout.pack_root / spawn.file;
      if (!fs::exists(npc_file)) {
        const FileLoc loc = loc_for(pack, "encounter", id, spawn.file);
        bag.error(loc.file, loc.line, loc.col, "unknown npc file: " + spawn.file, "npcs.file");
      }
      for (const EncounterSpawn& party : encounter.party) {
        if (!spawn.instance_id.empty() && spawn.instance_id == party.instance_id) {
          const FileLoc loc = loc_for(pack, "encounter", id, "id: " + spawn.instance_id);
          bag.error(loc.file, loc.line, loc.col,
                    "npc id shadows party member id: " + spawn.instance_id, "npcs.id");
        }
      }
    }
    std::unordered_set<std::string> door_ids;
    for (const EncounterDoor& door : encounter.doors) {
      if (!door_ids.insert(door.id).second) {
        const FileLoc loc = loc_for(pack, "encounter", id, "id: " + door.id);
        bag.error(loc.file, loc.line, loc.col, "duplicate door id: " + door.id, "doors.id");
      }
      if (door.cells.empty()) {
        const FileLoc loc = loc_for(pack, "encounter", id, door.id);
        bag.error(loc.file, loc.line, loc.col, "door needs cells", "doors.cells");
      }
      if (door.area.empty()) {
        const FileLoc loc = loc_for(pack, "encounter", id, door.id);
        bag.error(loc.file, loc.line, loc.col, "door needs an area cell list", "doors.area");
      }
      for (const DoorOpenEffect& effect : door.on_open) {
        const std::string type = lower_copy(effect.type);
        if (type == "start_dialogue" || type == "set_hostile") {
          bool found_npc = false;
          for (const EncounterNpc& spawn : encounter.npcs) {
            if (spawn.instance_id == effect.key) {
              found_npc = true;
              break;
            }
          }
          if (!found_npc) {
            const FileLoc loc = loc_for(pack, "encounter", id, effect.key);
            bag.error(loc.file, loc.line, loc.col,
                      "on_door_open references unknown npc: " + effect.key, "doors.on_open.key");
          }
        } else if (type == "start_encounter") {
          const bool known =
              pack.encounters.count(effect.key) != 0 || pack.encounters_by_rel.count(effect.key) != 0;
          if (!known) {
            const FileLoc loc = loc_for(pack, "encounter", id, effect.key);
            bag.error(loc.file, loc.line, loc.col,
                      "on_door_open references unknown encounter: " + effect.key,
                      "doors.on_open.key");
          }
        }
      }
    }
    for (const EncounterContainer& container : encounter.containers) {
      if (!has_loot(pack, container.loot_table)) {
        const FileLoc loc = loc_for(pack, "encounter", id, container.loot_table);
        if (loot_failed(pack, container.loot_table)) {
          bag.note(loc.file, loc.line, loc.col,
                   "loot table not checked because it failed to load: " + container.loot_table,
                   "containers.loot_table");
        } else {
          bag.error(loc.file, loc.line, loc.col, "unknown loot table: " + container.loot_table,
                    "containers.loot_table");
        }
      } else {
        const LootTable* table = nullptr;
        auto found = pack.items.loot_tables.find(container.loot_table);
        if (found != pack.items.loot_tables.end()) {
          table = &found->second;
        } else {
          const auto slash = container.loot_table.find_last_of('/');
          std::string stem = slash == std::string::npos ? container.loot_table
                                                        : container.loot_table.substr(slash + 1);
          if (stem.size() > 5 && stem.substr(stem.size() - 5) == ".yaml") {
            stem.resize(stem.size() - 5);
          }
          found = pack.items.loot_tables.find(stem);
          if (found != pack.items.loot_tables.end()) {
            table = &found->second;
          }
        }
        if (table != nullptr) {
          for (const LootEntry& entry : table->fixed) {
            produced_items.insert(lower_copy(entry.item_id));
          }
          for (const LootRoll& roll : table->rolls) {
            for (const LootEntry& entry : roll.entries) {
              produced_items.insert(lower_copy(entry.item_id));
            }
          }
        }
      }
    }
    if (!encounter.lair.creature.empty()) {
      bool found_boss = false;
      for (const EncounterSpawn& spawn : encounter.enemies) {
        if (spawn.instance_id == encounter.lair.creature) {
          found_boss = true;
        }
      }
      if (!found_boss) {
        const FileLoc loc = loc_for(pack, "encounter", id, encounter.lair.creature);
        bag.error(loc.file, loc.line, loc.col,
                  "lair creature is not an enemy spawn: " + encounter.lair.creature, "lair.creature");
      }
    }
  }

  for (const auto& [id, dialogue] : pack.dialogues) {
    if (id != dialogue.id) {
      continue;
    }
    auto collect_give = [&](const std::vector<DialogueEffect>& effects) {
      for (const DialogueEffect& effect : effects) {
        if (lower_copy(effect.type) == "give_item") {
          produced_items.insert(lower_copy(effect.key));
        }
      }
    };
    for (const DialogueNode& node : dialogue.nodes) {
      collect_give(node.effects);
      for (const DialogueResponse& response : node.responses) {
        collect_give(response.effects);
      }
    }
  }

  for (const auto& [id, quest] : pack.quests) {
    if (id != quest.id) {
      continue;
    }
    for (const QuestStage& stage : quest.stages) {
      note_effects(stage.effects, "quest", id);
      for (const QuestObjective& objective : stage.objectives) {
        const std::string kind = lower_copy(objective.kind);
        const FileLoc loc = loc_for(pack, "quest", id, "target: " + objective.target);
        if (kind == "talk") {
          if (npc_spawns.count(objective.target) == 0 && pack.npcs.count(objective.target) == 0) {
            bag.error(loc.file, loc.line, loc.col,
                      "quest objective target does not exist: " + objective.target, "objectives.target");
          }
        } else if (kind == "kill") {
          if (monster_spawns.count(objective.target) == 0 && pack.creatures.count(objective.target) == 0) {
            bag.error(loc.file, loc.line, loc.col,
                      "quest objective target does not exist: " + objective.target, "objectives.target");
          }
        } else if (kind == "collect") {
          if (!has_item(pack, objective.target)) {
            bag.error(loc.file, loc.line, loc.col,
                      "quest objective target does not exist: " + objective.target, "objectives.target");
          } else if (produced_items.count(lower_copy(objective.target)) == 0) {
            if (pack.dialogue_failed) {
              bag.note(loc.file, loc.line, loc.col,
                       "quest objective production not checked because dialogue failed to load: " +
                           objective.target,
                       "objectives.target");
            } else {
              bag.error(loc.file, loc.line, loc.col,
                        "quest objective can never be produced: " + objective.target,
                        "objectives.target");
            }
          }
        } else if (kind == "reach") {
          bool found = false;
          for (const auto& [cid, campaign] : pack.campaigns) {
            for (const CampaignRoom& room : campaign.rooms) {
              if (room.id == objective.target) {
                found = true;
              }
            }
          }
          if (!found) {
            bag.error(loc.file, loc.line, loc.col,
                      "quest objective target does not exist: " + objective.target, "objectives.target");
          }
        } else if (kind == "flag") {
          flags_read.insert(objective.target);
          flag_read_file[objective.target] = loc.file;
          if (flags_set.count(objective.target) == 0) {
            // Recheck after all effects; delay by recording.
          }
        }
      }
    }
  }

  for (const auto& [id, campaign] : pack.campaigns) {
    std::unordered_map<std::string, const EncounterDef*> room_maps;
    for (const CampaignRoom& room : campaign.rooms) {
      room_ids.insert(room.id);
      auto found = pack.encounters_by_rel.find(room.encounter);
      if (found == pack.encounters_by_rel.end()) {
        const FileLoc loc = loc_for(pack, "campaign", id, room.encounter);
        if (pack.failed_encounters.count(room.encounter) != 0) {
          bag.note(loc.file, loc.line, loc.col,
                   "encounter not checked because it failed to load: " + room.encounter,
                   "rooms.encounter");
        } else {
          bag.error(loc.file, loc.line, loc.col, "unknown encounter: " + room.encounter,
                    "rooms.encounter");
        }
        continue;
      }
      room_maps[room.id] = &found->second;
      if (options.check_assets) {
        if (!room.immersion.ambient.empty()) {
          check_asset(bag, layout, loc_for(pack, "campaign", id, room.immersion.ambient),
                      room.immersion.ambient, "rooms.immersion.ambient");
        }
        if (!room.immersion.music.empty()) {
          check_asset(bag, layout, loc_for(pack, "campaign", id, room.immersion.music),
                      room.immersion.music, "rooms.immersion.music");
        }
      }
      if (!room.rest.empty() && room.rest != "none" && room.rest != "short" && room.rest != "long") {
        const FileLoc loc = loc_for(pack, "campaign", id, "rest:");
        bag.error(loc.file, loc.line, loc.col, "rest must be none, short, or long", "rooms.rest");
      }
      if (!room.rest_interrupt.encounter.empty()) {
        if (room.rest_interrupt.chance < 0 || room.rest_interrupt.chance > 100) {
          const FileLoc loc = loc_for(pack, "campaign", id, "chance:");
          bag.error(loc.file, loc.line, loc.col, "rest_interrupt chance must be between 0 and 100",
                    "rooms.rest_interrupt.chance");
        }
        const std::string ref = room.rest_interrupt.encounter;
        const bool known = pack.encounters.count(ref) != 0 || pack.encounters_by_rel.count(ref) != 0;
        if (!known) {
          const FileLoc loc = loc_for(pack, "campaign", id, ref);
          bag.error(loc.file, loc.line, loc.col, "unknown rest_interrupt encounter: " + ref,
                    "rooms.rest_interrupt.encounter");
        }
      }
      const EncounterDef& encounter = found->second;
      for (const CampaignEntry& entry : room.entries) {
        if (entry.x < 0 || entry.y < 0 || entry.x >= encounter.width || entry.y >= encounter.height) {
          const FileLoc loc = loc_for(pack, "campaign", id, "x: " + std::to_string(entry.x));
          bag.error(loc.file, loc.line, loc.col, "entry cell is outside the map", "rooms.entries");
        }
      }
    }
    for (const CampaignDoor& door : campaign.doors) {
      auto from = room_maps.find(door.from_room);
      if (from == room_maps.end()) {
        continue;
      }
      for (const auto& cell : door.cells) {
        if (cell.first < 0 || cell.second < 0 || cell.first >= from->second->width ||
            cell.second >= from->second->height) {
          const FileLoc loc =
              loc_for(pack, "campaign", id, "[" + std::to_string(cell.first) + ",");
          bag.error(loc.file, loc.line, loc.col, "door cell is outside the map", "doors.cells");
        }
      }
    }
    if (!campaign.ending.boss.empty()) {
      auto room = room_maps.find(campaign.ending.room);
      if (room != room_maps.end()) {
        bool found_boss = false;
        for (const EncounterSpawn& spawn : room->second->enemies) {
          if (spawn.instance_id == campaign.ending.boss) {
            found_boss = true;
          }
        }
        if (!found_boss) {
          const FileLoc loc = loc_for(pack, "campaign", id, campaign.ending.boss);
          bag.error(loc.file, loc.line, loc.col,
                    "ending boss is not spawned in the ending room: " + campaign.ending.boss,
                    "ending.boss");
        }
      }
    }
  }

  for (const auto& [id, quest] : pack.quests) {
    if (id != quest.id) {
      continue;
    }
    for (const QuestStage& stage : quest.stages) {
      for (const QuestObjective& objective : stage.objectives) {
        if (lower_copy(objective.kind) == "flag" && flags_set.count(objective.target) == 0) {
          const FileLoc loc = loc_for(pack, "quest", id, "target: " + objective.target);
          bag.error(loc.file, loc.line, loc.col,
                    "quest objective can never be produced: " + objective.target, "objectives.target");
        }
      }
    }
  }

  for (const std::string& flag : flags_read) {
    if (flags_set.count(flag) == 0) {
      const std::string file = flag_read_file[flag];
      FileLoc loc{file, 1, 1};
      for (const auto& [kind_id, path] : pack.abs_by_id) {
        if (pack.files_by_id[kind_id] == file) {
          loc = locate_text(path, file, flag);
          break;
        }
      }
      bag.warning(loc.file, loc.line, loc.col, "flag is read but never set: " + flag, "flag");
    }
  }

  if (pack.sounds_loaded && options.check_assets) {
    const fs::path sounds_file = pack.layout.pack_root / "sounds.yaml";
    const std::string rel = relative_to(pack.layout.input, sounds_file);
    for (const SoundCue& cue : pack.sounds.cues) {
      for (const std::string& file : cue.files) {
        check_asset(bag, pack.layout, locate_text(sounds_file, rel, file), file, "cues.files");
      }
    }
  }
}

DiagnosticBag lint_layout(const PackLayout& layout, const LintOptions& options) {
  DiagnosticBag bag;
  if (!fs::exists(layout.pack_root)) {
    bag.error(layout.input.string(), 1, 1, "content directory not found");
    return bag;
  }
  if (!directory_exists(layout.schema_root.string())) {
    bag.error(layout.schema_root.string(), 1, 1, "schema directory not found");
    return bag;
  }
  LoadedPack pack;
  pack.layout = layout;
  if (!options.schema_root.empty()) {
    pack.layout.schema_root = options.schema_root;
  }
  if (!options.data_root.empty()) {
    pack.layout.data_root = options.data_root;
  }
  if (!options.asset_root.empty()) {
    pack.layout.asset_root = options.asset_root;
  }
  if (!pack.layout.asset_root.empty()) {
#ifdef _WIN32
    _putenv_s("HEXCORE_ASSET_ROOT", pack.layout.asset_root.string().c_str());
#else
    setenv("HEXCORE_ASSET_ROOT", pack.layout.asset_root.string().c_str(), 1);
#endif
    clear_asset_cache();
  }
  load_pack(pack, bag);
  validate_cross_refs(pack, bag, options);
  DiagnosticBag rewritten;
  for (const Diagnostic& item : bag.items()) {
    Diagnostic copy = item;
    fs::path file_path(copy.file);
    if (file_path.is_absolute()) {
      copy.file = relative_to(layout.input, file_path);
    }
    rewritten.add(std::move(copy));
  }
  rewritten.dedupe();
  return rewritten;
}

}  // namespace

std::string resolve_lint_root(const std::string& path) {
  return resolve_layout(path).pack_root.string();
}

std::expected<DiagnosticBag, std::string> lint_path(const std::string& path, const LintOptions& options) {
  if (path.empty()) {
    return std::unexpected("usage: hexcore-lint <campaign-or-content-dir>");
  }
  if (!fs::exists(path)) {
    return std::unexpected("path not found: " + path);
  }
  const fs::path input = fs::absolute(path);
  const bool zip = fs::is_regular_file(input) && input.extension() == ".zip";
  const bool pack_folder = fs::is_directory(input) &&
                           (fs::exists(input / "pack.yaml") || fs::exists(input / "campaigns")) &&
                           input.filename() != "srd51";
  if (zip || pack_folder) {
    DiagnosticBag bag = lint_campaign_pack(resolve_game_root(path), path);
    return bag;
  }
  LintOptions resolved = options;
  if (resolved.schema_root.empty()) {
    if (const char* schema_root = std::getenv("HEXCORE_SCHEMA_ROOT")) {
      resolved.schema_root = schema_root;
    }
  }
  if (resolved.data_root.empty()) {
    if (const char* data_root = std::getenv("HEXCORE_DATA_ROOT")) {
      resolved.data_root = data_root;
    }
  }
  if (resolved.asset_root.empty()) {
    if (const char* asset_root = std::getenv("HEXCORE_ASSET_ROOT")) {
      resolved.asset_root = asset_root;
    }
  }
  if (resolved.asset_root.empty()) {
    resolved.check_assets = false;
  }
  PackLayout layout = resolve_layout(path);
  if (!resolved.schema_root.empty()) {
    layout.schema_root = resolved.schema_root;
  }
  if (!resolved.data_root.empty()) {
    layout.data_root = resolved.data_root;
  }
  return lint_layout(layout, resolved);
}

DiagnosticBag validate_campaign_pack(const std::string& data_root,
                                     const std::string& campaign_or_encounter_relative,
                                     const LintOptions& options) {
  (void)campaign_or_encounter_relative;
  const std::string play_root = play_data_root(data_root);
  auto result = lint_path(play_root, options);
  if (!result) {
    DiagnosticBag bag;
    bag.error(play_root, 1, 1, result.error());
    return bag;
  }
  return *result;
}

}  // namespace hexcore

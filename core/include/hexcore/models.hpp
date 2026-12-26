// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"
#include "hexcore/content.hpp"
#include "hexcore/inventory.hpp"
#include "hexcore/narrative.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace hexcore {

struct ModelBase {
  int schema_version = 0;
  std::string id;
  std::string name;
  std::string path;
  float scale = 1.0f;
  float width = 1.0f;
  std::string tint;
  std::vector<std::string> keep;
  std::string role;  // monster, class, both
};

struct ModelFallback {
  std::string type;
  std::string size;
  std::string subtype;
  std::string base;
};

struct ModelIdFallback {
  std::string id;
  std::string base;
};

struct ModelCatalog {
  std::unordered_map<std::string, ModelBase> bases;
  std::vector<ModelFallback> fallbacks;
  std::vector<ModelIdFallback> id_fallbacks;
  std::vector<std::string> asset_roots;
};

bool looks_like_model_path(const std::string& ref);
bool valid_model_tint(const std::string& tint);

ModelBase load_model_base_file(const std::string& path, const std::string& schema_path);
std::vector<ModelFallback> load_model_fallbacks_file(const std::string& path,
                                                     const std::string& schema_path);
std::vector<ModelIdFallback> load_model_id_fallbacks_file(const std::string& path,
                                                          const std::string& schema_path);
ModelCatalog load_model_catalog(const std::string& pack_dir, const std::string& schema_root);

const ModelBase* find_model_base(const ModelCatalog& catalog, const std::string& id);
const ModelBase* resolve_available_base(const ModelCatalog& catalog, const std::string& id);
std::string model_id_fallback(const ModelCatalog& catalog, const std::string& id);
bool extras_model_id(const ModelBase& base);
bool extras_model_id(const ModelCatalog& catalog, const ModelBase& base);
bool model_asset_exists(const ModelCatalog& catalog, const std::string& ref);
std::string fallback_model_base(const ModelCatalog& catalog, const std::string& type,
                                const std::string& size, const std::string& subtype);

void resolve_creature_model(Creature& creature, const ModelCatalog& catalog);
void resolve_npc_model(NpcDef& npc, const ModelCatalog& catalog);
void resolve_class_model(ClassDef& class_def, const ModelCatalog& catalog);
void resolve_race_model(RaceDef& race, const ModelCatalog& catalog);
void resolve_actor_model(Actor& actor, const ModelCatalog& catalog, const std::string& type,
                         const std::string& subtype);
void resolve_item_model(ItemDef& item, const ModelCatalog& catalog);
std::string resolved_item_model_path(const ItemDef& item, const ModelCatalog& catalog);

}  // namespace hexcore

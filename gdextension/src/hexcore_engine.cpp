// SPDX-License-Identifier: Apache-2.0
#include "hexcore_engine.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void Hexcore::_bind_methods() {
  ClassDB::bind_method(D_METHOD("get_dice"), &Hexcore::get_dice);
  ClassDB::bind_method(D_METHOD("get_rules"), &Hexcore::get_rules);
  ClassDB::bind_method(D_METHOD("get_content"), &Hexcore::get_content);
  ClassDB::bind_method(D_METHOD("get_party"), &Hexcore::get_party);
  ClassDB::bind_method(D_METHOD("get_combat"), &Hexcore::get_combat);
  ClassDB::bind_method(D_METHOD("get_areas"), &Hexcore::get_areas);
  ClassDB::bind_method(D_METHOD("get_saves"), &Hexcore::get_saves);
  ClassDB::bind_method(D_METHOD("get_net"), &Hexcore::get_net);
  ClassDB::bind_method(D_METHOD("get_packs"), &Hexcore::get_packs);
  ClassDB::bind_method(D_METHOD("get_assets"), &Hexcore::get_assets);
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "dice"), "", "get_dice");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "rules"), "", "get_rules");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "content"), "", "get_content");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "party"), "", "get_party");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "combat"), "", "get_combat");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "areas"), "", "get_areas");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "saves"), "", "get_saves");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "net"), "", "get_net");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "packs"), "", "get_packs");
  ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "assets"), "", "get_assets");
}

Hexcore::Hexcore() {
  dice_.instantiate();
  rules_.instantiate();
  content_.instantiate();
  party_.instantiate();
  combat_.instantiate();
  areas_.instantiate();
  saves_.instantiate();
  net_.instantiate();
  packs_.instantiate();
  assets_.instantiate();
}

HexcoreDice* Hexcore::get_dice() const { return dice_.ptr(); }
HexcoreCreator* Hexcore::get_rules() const { return rules_.ptr(); }
HexcorePack* Hexcore::get_content() const { return content_.ptr(); }
HexcoreCreator* Hexcore::get_party() const { return party_.ptr(); }
HexcoreEncounter* Hexcore::get_combat() const { return combat_.ptr(); }
HexcoreEncounter* Hexcore::get_areas() const { return areas_.ptr(); }
HexcoreEncounter* Hexcore::get_saves() const { return saves_.ptr(); }
HexcoreSession* Hexcore::get_net() const { return net_.ptr(); }
HexcorePack* Hexcore::get_packs() const { return packs_.ptr(); }
HexcoreAssets* Hexcore::get_assets() const { return assets_.ptr(); }

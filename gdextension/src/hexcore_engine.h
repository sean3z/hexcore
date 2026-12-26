// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore_assets.h"
#include "hexcore_creator.h"
#include "hexcore_dice.h"
#include "hexcore_encounter.h"
#include "hexcore_pack.h"
#include "hexcore_session.h"

#include <godot_cpp/classes/object.hpp>

namespace godot {

class Hexcore : public Object {
  GDCLASS(Hexcore, Object)

 protected:
  static void _bind_methods();

 public:
  Hexcore();

  HexcoreDice* get_dice() const;
  HexcoreCreator* get_rules() const;
  HexcorePack* get_content() const;
  HexcoreCreator* get_party() const;
  HexcoreEncounter* get_combat() const;
  HexcoreEncounter* get_areas() const;
  HexcoreEncounter* get_saves() const;
  HexcoreSession* get_net() const;
  HexcorePack* get_packs() const;
  HexcoreAssets* get_assets() const;

 private:
  Ref<HexcoreDice> dice_;
  Ref<HexcoreCreator> rules_;
  Ref<HexcorePack> content_;
  Ref<HexcoreCreator> party_;
  Ref<HexcoreEncounter> combat_;
  Ref<HexcoreEncounter> areas_;
  Ref<HexcoreEncounter> saves_;
  Ref<HexcoreSession> net_;
  Ref<HexcorePack> packs_;
  Ref<HexcoreAssets> assets_;
};

}  // namespace godot

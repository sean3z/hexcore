// SPDX-License-Identifier: Apache-2.0
#include "register_types.h"

#include "hexcore_area_nodes.h"
#include "hexcore_assets.h"
#include "hexcore_creator.h"
#include "hexcore_dice.h"
#include "hexcore_encounter.h"
#include "hexcore_engine.h"
#include "hexcore_pack.h"
#include "hexcore_session.h"
#include "godot_file_access.h"
#include "hexcore/files.hpp"

#include <gdextension_interface.h>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

namespace {
Hexcore* hexcore_singleton = nullptr;
}

void initialize_hexcore_module(ModuleInitializationLevel level) {
  if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }
  hexcore::install_godot_file_access();
  GDREGISTER_CLASS(HexcoreDice);
  GDREGISTER_CLASS(HexcoreEncounter);
  GDREGISTER_CLASS(HexcoreSession);
  GDREGISTER_CLASS(HexcoreCreator);
  GDREGISTER_CLASS(HexcorePack);
  GDREGISTER_CLASS(HexcoreAssets);
  GDREGISTER_CLASS(HexcoreArea);
  GDREGISTER_CLASS(HexcoreSpawnPoint);
  GDREGISTER_CLASS(HexcoreActorSpawn);
  GDREGISTER_CLASS(HexcoreEncounterTrigger);
  GDREGISTER_CLASS(HexcoreDoor);
  GDREGISTER_CLASS(HexcoreAreaLink);
  GDREGISTER_CLASS(HexcoreCombatGrid);
  GDREGISTER_CLASS(Hexcore);
  hexcore_singleton = memnew(Hexcore);
  Engine::get_singleton()->register_singleton("Hexcore", hexcore_singleton);
}

void uninitialize_hexcore_module(ModuleInitializationLevel level) {
  if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }
  if (hexcore_singleton != nullptr) {
    Engine::get_singleton()->unregister_singleton("Hexcore");
    memdelete(hexcore_singleton);
    hexcore_singleton = nullptr;
  }
  hexcore::set_file_access(nullptr);
  hexcore::clear_yaml_sources();
}

extern "C" {
GDExtensionBool GDE_EXPORT hexcore_library_init(
    GDExtensionInterfaceGetProcAddress get_proc_address,
    GDExtensionClassLibraryPtr library,
    GDExtensionInitialization* initialization) {
  godot::GDExtensionBinding::InitObject init_obj(get_proc_address, library,
                                                 initialization);
  init_obj.register_initializer(initialize_hexcore_module);
  init_obj.register_terminator(uninitialize_hexcore_module);
  init_obj.set_minimum_library_initialization_level(
      MODULE_INITIALIZATION_LEVEL_SCENE);
  return init_obj.init();
}
}

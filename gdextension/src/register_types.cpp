// SPDX-License-Identifier: Apache-2.0
#include "register_types.h"

#include "hexcore_creator.h"
#include "hexcore_dice.h"
#include "hexcore_encounter.h"
#include "hexcore_pack.h"
#include "hexcore_session.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

void initialize_hexcore_module(ModuleInitializationLevel level) {
  if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }
  GDREGISTER_CLASS(HexcoreDice);
  GDREGISTER_CLASS(HexcoreEncounter);
  GDREGISTER_CLASS(HexcoreSession);
  GDREGISTER_CLASS(HexcoreCreator);
  GDREGISTER_CLASS(HexcorePack);
}

void uninitialize_hexcore_module(ModuleInitializationLevel level) {
  if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }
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

enable_language(C)
find_package(Python3 3.4 REQUIRED)

add_library(hexcore_tweetnacl STATIC
  third_party/tweetnacl/tweetnacl.c
  third_party/tweetnacl/randombytes.c
)
target_include_directories(hexcore_tweetnacl PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/tweetnacl
)
set_target_properties(hexcore_tweetnacl PROPERTIES
  C_STANDARD 11
  POSITION_INDEPENDENT_CODE ON
)
if(NOT MSVC)
  target_compile_options(hexcore_tweetnacl PRIVATE -w)
endif()
if(WIN32)
  target_link_libraries(hexcore_tweetnacl PUBLIC bcrypt)
endif()

add_library(hexcore_miniz STATIC
  third_party/miniz/miniz.c
)
target_include_directories(hexcore_miniz PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz
)
set_target_properties(hexcore_miniz PROPERTIES
  C_STANDARD 11
  POSITION_INDEPENDENT_CODE ON
)
if(NOT MSVC)
  target_compile_options(hexcore_miniz PRIVATE -w)
endif()
if(NOT HEXCORE_GLIBC_COMPAT)
  set_source_files_properties(src/glibc_compat.c PROPERTIES HEADER_FILE_ONLY TRUE)
else()
  set_source_files_properties(src/glibc_compat.c PROPERTIES COMPILE_FLAGS "-std=gnu17")
endif()

set(HEXCORE_EMBEDDED_SCHEMAS ${CMAKE_CURRENT_BINARY_DIR}/embedded_schemas.cpp)
add_custom_command(
  OUTPUT ${HEXCORE_EMBEDDED_SCHEMAS}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/embed_schemas.py
          ${CMAKE_SOURCE_DIR}/schemas/v1 ${HEXCORE_EMBEDDED_SCHEMAS}
  DEPENDS ${CMAKE_SOURCE_DIR}/tools/embed_schemas.py
          ${CMAKE_SOURCE_DIR}/schemas/v1/assets.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/model_base.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/campaign.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/item.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/pack.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/background.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/character.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/class.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/creature.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/dialogue.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/encounter.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/light.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/loot.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/model_fallback.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/npc.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/quest.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/race.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/rules.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/shop.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/sounds.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/spell.schema.yaml
          ${CMAKE_SOURCE_DIR}/schemas/v1/surface.schema.yaml
  VERBATIM
)

add_library(hexcore STATIC
  src/glibc_compat.c
  src/files.cpp
  ${HEXCORE_EMBEDDED_SCHEMAS}
  src/ability.cpp
  src/actor.cpp
  src/check.cpp
  src/combat.cpp
  src/condition.cpp
  src/content.cpp
  src/damage.cpp
  src/dice.cpp
  src/signals.cpp
  src/runtime.cpp
  src/grid.cpp
  src/initiative.cpp
  src/modifier.cpp
  src/class_features.cpp
  src/rules.cpp
  src/vision.cpp
  src/world.cpp
  src/exploration.cpp
  src/cover.cpp
  src/rules_depth.cpp
  src/rules_play.cpp
  src/rules_travel.cpp
  src/rest.cpp
  src/protocol.cpp
  src/session.cpp
  src/creation.cpp
  src/xp.cpp
  src/campaign.cpp
  src/campaign_map.cpp
  src/assets.cpp
  src/inventory.cpp
  src/shop.cpp
  src/shop_play.cpp
  src/dialogue_text.cpp
  src/narrative.cpp
  src/narrative_play.cpp
  src/yaml_io.cpp
  src/diagnostic.cpp
  src/lint.cpp
  src/models.cpp
  src/hazards.cpp
  src/doors.cpp
  src/areas.cpp
  src/procgen.cpp
  src/immersion.cpp
  src/sounds.cpp
  src/surface.cpp
  src/spell_vfx.cpp
  src/pack.cpp
  src/map_scene.cpp
  src/zip_io.cpp
  src/sha256.cpp
  src/hxpak.cpp
)

add_library(hexcore::core ALIAS hexcore)

target_include_directories(hexcore
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(hexcore PUBLIC ryml::ryml hexcore_miniz hexcore_tweetnacl)
target_include_directories(hexcore PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/tweetnacl
)

target_compile_features(hexcore PUBLIC cxx_std_26)

if(MSVC)
  target_compile_options(hexcore PRIVATE /W4 /EHsc)
else()
  target_compile_options(hexcore PRIVATE -Wall -Wextra -Wpedantic -fexceptions)
  target_compile_definitions(hexcore PRIVATE _GLIBCXX_ASSERTIONS)
endif()

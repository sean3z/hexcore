add_library(hexcore STATIC
  src/ability.cpp
  src/actor.cpp
  src/check.cpp
  src/combat.cpp
  src/condition.cpp
  src/content.cpp
  src/damage.cpp
  src/dice.cpp
  src/grid.cpp
  src/initiative.cpp
  src/modifier.cpp
  src/rules.cpp
  src/vision.cpp
  src/world.cpp
  src/exploration.cpp
  src/cover.cpp
  src/rules_depth.cpp
  src/protocol.cpp
  src/session.cpp
  src/creation.cpp
  src/xp.cpp
  src/campaign.cpp
  src/inventory.cpp
  src/narrative.cpp
  src/narrative_play.cpp
  src/yaml_io.cpp
  src/diagnostic.cpp
  src/lint.cpp
  src/hazards.cpp
)

add_library(hexcore::core ALIAS hexcore)

target_include_directories(hexcore
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(hexcore PUBLIC ryml::ryml)

target_compile_features(hexcore PUBLIC cxx_std_26)

if(MSVC)
  target_compile_options(hexcore PRIVATE /W4 /EHsc)
else()
  target_compile_options(hexcore PRIVATE -Wall -Wextra -Wpedantic -fexceptions)
  target_compile_definitions(hexcore PRIVATE _GLIBCXX_ASSERTIONS)
endif()

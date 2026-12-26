add_executable(hexcore_tests
  test_main.cpp
  test_ability.cpp
  test_checks.cpp
  test_content.cpp
  test_models.cpp
  test_combat.cpp
  test_dice.cpp
  test_initiative.cpp
  test_modifiers.cpp
  test_vision.cpp
  test_rules_depth.cpp
  test_protocol.cpp
  test_session.cpp
  test_creation.cpp
  test_encounter.cpp
  test_campaign.cpp
  test_inventory.cpp
  test_dialogue.cpp
  test_hazards.cpp
  test_pack.cpp
  test_class_features.cpp
  test_immersion.cpp
  test_sounds.cpp
  test_spell_vfx.cpp
  test_shop.cpp
  test_rest.cpp
  test_doors.cpp
  test_hxpak.cpp
  test_rules_batch.cpp
)

target_link_libraries(hexcore_tests PRIVATE hexcore::core)
target_include_directories(hexcore_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(hexcore_tests PRIVATE
  HEXCORE_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)

if(MSVC)
  target_compile_options(hexcore_tests PRIVATE /W4)
else()
  target_compile_options(hexcore_tests PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_definitions(hexcore_tests PRIVATE _GLIBCXX_ASSERTIONS)
  if(HEXCORE_GLIBC_COMPAT)
    target_link_options(hexcore_tests PRIVATE
      -static-libstdc++ -static-libgcc
      -Wl,--undefined=__isoc23_strtol
      -Wl,--undefined=__isoc23_strtoul
      -Wl,--undefined=__isoc23_strtoll
      -Wl,--undefined=__isoc23_strtoull)
  endif()
endif()

add_test(NAME hexcore_tests COMMAND hexcore_tests)
set_tests_properties(hexcore_tests PROPERTIES ENVIRONMENT "HEXCORE_PACK_CACHE=/tmp/hexcore-pack-cache-tests;HEXCORE_ASSET_ROOT=${CMAKE_SOURCE_DIR}/sample")
add_test(NAME hexcore_lint_shipped COMMAND hexcore-lint ${CMAKE_SOURCE_DIR}/data/srd51)
add_test(NAME hexcore_lint_example_pack COMMAND hexcore-lint ${CMAKE_SOURCE_DIR}/tests/fixtures/briarwatch_manor)
set_tests_properties(hexcore_lint_example_pack PROPERTIES ENVIRONMENT "HEXCORE_PACK_CACHE=/tmp/hexcore-pack-cache-manor;HEXCORE_ASSET_ROOT=${CMAKE_SOURCE_DIR}/sample")
add_test(NAME hexcore_lint_goblin_den COMMAND hexcore-lint ${CMAKE_SOURCE_DIR}/tests/fixtures/goblin_den)
set_tests_properties(hexcore_lint_goblin_den PROPERTIES ENVIRONMENT "HEXCORE_PACK_CACHE=/tmp/hexcore-pack-cache-den;HEXCORE_ASSET_ROOT=${CMAKE_SOURCE_DIR}/sample")
add_test(NAME hexcore_lint_mothwick_vale COMMAND hexcore-lint ${CMAKE_SOURCE_DIR}/campaign/mothwick_vale)
set_tests_properties(hexcore_lint_mothwick_vale PROPERTIES ENVIRONMENT "HEXCORE_PACK_CACHE=/tmp/hexcore-pack-cache-mothwick;HEXCORE_ASSET_ROOT=${CMAKE_SOURCE_DIR}/sample")
add_test(NAME hexcore_lint_corpus COMMAND ${CMAKE_SOURCE_DIR}/tests/lint_corpus.sh)
set_tests_properties(hexcore_lint_shipped PROPERTIES ENVIRONMENT "HEXCORE_PACK_CACHE=/tmp/hexcore-pack-cache-srd;HEXCORE_ASSET_ROOT=${CMAKE_SOURCE_DIR}/sample")
set_tests_properties(hexcore_lint_corpus PROPERTIES ENVIRONMENT "LINT_BIN=$<TARGET_FILE:hexcore-lint>;HEXCORE_PACK_CACHE=/tmp/hexcore-pack-cache-corpus;HEXCORE_ASSET_ROOT=${CMAKE_SOURCE_DIR}/sample")
add_test(NAME hexcore_package_layout COMMAND ${CMAKE_SOURCE_DIR}/tests/package_layout.sh)
add_test(NAME hexcore_map_scene_security COMMAND ${CMAKE_SOURCE_DIR}/tests/map_scene_security.sh)
find_program(HEXCORE_GODOT NAMES godot godot4 Godot)
add_test(NAME hexcore_mothwick_smoke COMMAND ${CMAKE_SOURCE_DIR}/tests/mothwick_smoke.sh)
add_test(NAME hexcore_mothwick_campaign_smoke COMMAND ${CMAKE_SOURCE_DIR}/tests/mothwick_campaign_smoke.sh)
add_test(NAME hexcore_mothwick_level_ui_smoke COMMAND ${CMAKE_SOURCE_DIR}/tests/mothwick_level_ui_smoke.sh)
add_test(NAME hexcore_frame_time COMMAND ${CMAKE_SOURCE_DIR}/tests/frame_time.sh)
add_test(NAME hexcore_model_idle COMMAND ${CMAKE_SOURCE_DIR}/tests/model_idle.sh)
add_test(NAME hexcore_coop_party COMMAND ${CMAKE_SOURCE_DIR}/tests/coop_party_smoke.sh)
if(HEXCORE_GODOT)
  set_tests_properties(hexcore_mothwick_smoke hexcore_mothwick_campaign_smoke hexcore_mothwick_level_ui_smoke hexcore_frame_time hexcore_model_idle
    PROPERTIES ENVIRONMENT "GODOT_BIN=${HEXCORE_GODOT}")
endif()

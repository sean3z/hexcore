add_executable(hexcore_tests
  test_main.cpp
  test_ability.cpp
  test_checks.cpp
  test_content.cpp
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
endif()

add_test(NAME hexcore_tests COMMAND hexcore_tests)

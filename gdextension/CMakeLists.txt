find_package(Python3 3.4 REQUIRED)
find_program(GIT git REQUIRED)

set(GODOTCPP_TARGET "template_debug" CACHE STRING "godot-cpp target")

FetchContent_Declare(godot-cpp
  GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
  GIT_TAG godot-4.5-stable
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(godot-cpp)

add_library(hexcore_gdextension SHARED
  src/hexcore_dice.cpp
  src/register_types.cpp
)

target_include_directories(hexcore_gdextension PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(hexcore_gdextension PRIVATE
  hexcore::core
  godot-cpp
)

set_property(TARGET hexcore_gdextension PROPERTY CXX_STANDARD 20)

get_target_property(GODOTCPP_SUFFIX godot-cpp GODOTCPP_SUFFIX)
if(NOT GODOTCPP_SUFFIX)
  get_target_property(GODOTCPP_SUFFIX godot::cpp GODOTCPP_SUFFIX)
endif()

set_target_properties(hexcore_gdextension PROPERTIES
  PREFIX "lib"
  OUTPUT_NAME "hexcore${GODOTCPP_SUFFIX}"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
)

if(MSVC)
  target_compile_options(hexcore_gdextension PRIVATE /W4)
else()
  target_compile_options(hexcore_gdextension PRIVATE -Wall -Wextra -Wpedantic)
endif()

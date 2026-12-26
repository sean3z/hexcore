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
  src/hexcore_encounter.cpp
  src/hexcore_session.cpp
  src/hexcore_creator.cpp
  src/hexcore_pack.cpp
  src/hexcore_assets.cpp
  src/hexcore_engine.cpp
  src/register_types.cpp
)

target_include_directories(hexcore_gdextension PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(hexcore_gdextension PRIVATE
  hexcore::core
  godot-cpp
)

# Official Godot binaries statically link libstdc++. Keep iostreams inside the
# extension so windowed runs do not crash in locale/codecvt facets.
if(NOT MSVC)
  target_link_options(hexcore_gdextension PRIVATE -static-libstdc++ -static-libgcc)
  if(HEXCORE_GLIBC_COMPAT)
    target_link_options(hexcore_gdextension PRIVATE
      -Wl,--undefined=__isoc23_strtol
      -Wl,--undefined=__isoc23_strtoul
      -Wl,--undefined=__isoc23_strtoll
      -Wl,--undefined=__isoc23_strtoull)
  endif()
  if(MINGW OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
    # Keep the GDExtension DLL free of MinGW runtime DLL dependencies.
    target_link_options(hexcore_gdextension PRIVATE -static)
  endif()
endif()

set_property(TARGET hexcore_gdextension PROPERTY CXX_STANDARD 26)
set_property(TARGET hexcore_gdextension PROPERTY CXX_STANDARD_REQUIRED ON)
if(NOT MSVC)
  target_compile_options(hexcore_gdextension PRIVATE -fexceptions)
endif()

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
  target_compile_options(hexcore_gdextension PRIVATE /W4 /EHsc)
else()
  target_compile_options(hexcore_gdextension PRIVATE -Wall -Wextra -Wpedantic)
  # godot-cpp adds -fno-exceptions; the core throws hexcore::Error.
  set_source_files_properties(src/hexcore_encounter.cpp src/hexcore_session.cpp src/hexcore_creator.cpp src/hexcore_dice.cpp src/hexcore_pack.cpp PROPERTIES COMPILE_FLAGS "-fexceptions")
endif()

add_custom_command(TARGET hexcore_gdextension POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/sample/bin"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "$<TARGET_FILE:hexcore_gdextension>"
          "${CMAKE_SOURCE_DIR}/sample/bin/$<TARGET_FILE_NAME:hexcore_gdextension>"
)

if(WIN32 OR MINGW OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
  add_custom_command(TARGET hexcore_gdextension POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:hexcore_gdextension>"
            "${CMAKE_SOURCE_DIR}/gdextension/bin/libhexcore.windows.template_release.x86_64.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:hexcore_gdextension>"
            "${CMAKE_SOURCE_DIR}/sample/bin/libhexcore.windows.template_release.x86_64.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:hexcore_gdextension>"
            "${CMAKE_SOURCE_DIR}/sample/bin/libhexcore.windows.template_debug.x86_64.dll"
  )
endif()

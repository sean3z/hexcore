cmake_minimum_required(VERSION 3.30)
project(hexcore
  VERSION 0.1.0
  DESCRIPTION "5E-compatible rules framework for Godot 4.5"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT MSVC)
  add_compile_options("-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.")
endif()

option(HEXCORE_BUILD_TESTS "Build Hexcore unit tests" ON)
option(HEXCORE_BUILD_GDEXTENSION "Build the Godot 4.5 GDExtension" ON)
option(HEXCORE_GLIBC_COMPAT "Provide C23 glibc symbols for the Debian 12 sysroot" OFF)

include(FetchContent)

set(RYML_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(RYML_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(RYML_INSTALL OFF CACHE BOOL "" FORCE)
set(RYML_DEFAULT_CALLBACK_USES_EXCEPTIONS ON CACHE BOOL "" FORCE)

FetchContent_Declare(ryml
  GIT_REPOSITORY https://github.com/biojppm/rapidyaml.git
  GIT_TAG v0.16.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(ryml)

add_subdirectory(core)

add_executable(hexcore-lint tools/hexcore_lint.cpp)
target_link_libraries(hexcore-lint PRIVATE hexcore::core)
add_executable(hexcore-pack tools/hexcore_pack.cpp)
target_link_libraries(hexcore-pack PRIVATE hexcore::core)
if(NOT MSVC)
  target_compile_options(hexcore-lint PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_definitions(hexcore-lint PRIVATE _GLIBCXX_ASSERTIONS)
  # Ship a lint binary that runs on a stock distro without gcc-16 libstdc++.
  target_link_options(hexcore-lint PRIVATE -static-libstdc++ -static-libgcc)
  target_compile_options(hexcore-pack PRIVATE -Wall -Wextra -Wpedantic)
  target_link_options(hexcore-pack PRIVATE -static-libstdc++ -static-libgcc)
  if(HEXCORE_GLIBC_COMPAT)
    target_link_options(hexcore-lint PRIVATE
      -Wl,--undefined=__isoc23_strtol
      -Wl,--undefined=__isoc23_strtoul
      -Wl,--undefined=__isoc23_strtoll
      -Wl,--undefined=__isoc23_strtoull)
  endif()
  if(MINGW OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_link_options(hexcore-lint PRIVATE -static)
    target_link_options(hexcore-pack PRIVATE -static)
  endif()
endif()

if(HEXCORE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(HEXCORE_BUILD_GDEXTENSION)
  add_subdirectory(gdextension)
endif()

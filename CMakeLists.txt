cmake_minimum_required(VERSION 3.25)
project(hexcore
  VERSION 0.1.0
  DESCRIPTION "5E-compatible rules framework for Godot 4.5"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(HEXCORE_BUILD_TESTS "Build Hexcore unit tests" ON)
option(HEXCORE_BUILD_GDEXTENSION "Build the Godot 4.5 GDExtension" ON)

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

if(HEXCORE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(HEXCORE_BUILD_GDEXTENSION)
  add_subdirectory(gdextension)
endif()

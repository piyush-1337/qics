cmake_minimum_required(VERSION 4.4.4)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
project(qics DESCRIPTION "Quantum Incremental Circuit Simulation" LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(stim
  URL https://codeload.github.com/quantumlib/Stim/tar.gz/refs/tags/v1.15.0
  URL_HASH SHA256=3d606e8ae61bc8a3b40af2aa5ee88a2d4793c38d0d89472195fff069792e5233
  EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(stim)
target_compile_options(libstim PRIVATE -include cstdint)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_MODULE_STD ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(qics_core STATIC src/tableau.cpp src/edit_cache.cpp)
target_link_libraries(qics_core PRIVATE libstim)
target_sources(qics_core PUBLIC FILE_SET CXX_MODULES FILES
  src/qics.cppm src/circuit.cppm src/tableau.cppm src/edit_cache.cppm)

add_executable(qics src/main.cpp)
target_link_libraries(qics PRIVATE qics_core)

include(CTest)
if(BUILD_TESTING)
  add_executable(test_tableau tests/tableau.cpp)
  target_link_libraries(test_tableau PRIVATE qics_core)
  add_test(NAME signed-generator-images COMMAND test_tableau)
  add_executable(test_edits tests/edits.cpp)
  target_link_libraries(test_edits PRIVATE qics_core)
  add_test(NAME cached-gate-edits COMMAND test_edits)
endif()

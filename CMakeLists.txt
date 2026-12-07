cmake_minimum_required(VERSION 4.4.4)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
project(qics DESCRIPTION "Quantum Incremental Circuit Simulation" LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(csv_parser
  URL https://codeload.github.com/vincentlaucsb/csv-parser/tar.gz/105b44d819a37d9329df16ca4417c3b3f6c2ad98
  SOURCE_SUBDIR headers_only)
FetchContent_Declare(qasmtools
  URL https://codeload.github.com/softwareQinc/qasmtools/tar.gz/b48beafb358e948eea39e5885040a0d51c30494b
  SOURCE_SUBDIR headers_only)
FetchContent_MakeAvailable(csv_parser qasmtools)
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

set(CLI11_MODULES ON)
FetchContent_Declare(cli11
  URL https://codeload.github.com/CLIUtils/CLI11/tar.gz/cbd58a3696887b34c70949aef21a71735a0c2ad5
  EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(cli11)

add_library(qics_core STATIC src/simulation/tableau.cpp src/simulation/edit_cache.cpp)
target_sources(qics_core PRIVATE src/input/qasm.cpp src/input/cliffordopt.cpp src/app/results.cpp)
target_include_directories(qics_core SYSTEM PRIVATE
  ${csv_parser_SOURCE_DIR}/single_include ${qasmtools_SOURCE_DIR}/include)
target_link_libraries(qics_core PRIVATE libstim)
target_sources(qics_core PUBLIC FILE_SET CXX_MODULES FILES
  src/qics.cppm src/simulation/circuit.cppm src/simulation/tableau.cppm
  src/simulation/edit_cache.cppm src/simulation/adaptive_cache.cppm src/input/qasm.cppm src/input/cliffordopt.cppm
  src/app/trace.cppm src/app/comparison.cppm src/app/timing.cppm src/app/results.cppm src/app/verify.cppm)

add_executable(qics src/app/main.cpp)
target_link_libraries(qics PRIVATE qics_core CLI11::Module)

include(CTest)
if(BUILD_TESTING)
  add_test(NAME verify-corpus COMMAND qics ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv --verify-corpus)
  set_tests_properties(verify-corpus PROPERTIES PASS_REGULAR_EXPRESSION "circuits=2 slots=2 signed_comparisons=7")
  add_executable(test_output tests/output.cpp)
  target_link_libraries(test_output PRIVATE qics_core libstim)
  add_test(NAME output-matches-stim-strings COMMAND test_output)
  add_executable(test_adaptive tests/adaptive.cpp)
  target_link_libraries(test_adaptive PRIVATE qics_core)
  add_test(NAME adaptive-reference-changes COMMAND test_adaptive)
  add_test(NAME compare-multiple-edits COMMAND qics ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv example
    --batches 5 --variants 3 --alternate-variants 1 --edits 2 --period 2 --seed 17 --profile --csv)
  set_tests_properties(compare-multiple-edits PROPERTIES PASS_REGULAR_EXPRESSION "example,2,2,5,3,1,2,all,2,17,adaptive,")
  add_executable(test_trace tests/trace.cpp)
  target_link_libraries(test_trace PRIVATE qics_core)
  add_test(NAME edit-trace COMMAND test_trace)
  add_executable(test_input tests/input.cpp)
  target_link_libraries(test_input PRIVATE qics_core)
  add_test(NAME circuit-input COMMAND test_input ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv)
  add_executable(test_tableau tests/tableau.cpp)
  target_link_libraries(test_tableau PRIVATE qics_core)
  add_test(NAME signed-generator-images COMMAND test_tableau)
  add_executable(test_edits tests/edits.cpp)
  target_link_libraries(test_edits PRIVATE qics_core)
  add_test(NAME cached-gate-edits COMMAND test_edits)
endif()

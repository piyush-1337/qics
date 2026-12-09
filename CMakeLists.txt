cmake_minimum_required(VERSION 4.4.4)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
project(qics DESCRIPTION "Quantum Incremental Circuit Simulation" LANGUAGES CXX)

include(FetchContent)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS dependencies.json)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/dependencies.json" dependency_manifest)
function(qics_dependency name)
  string(JSON url GET "${dependency_manifest}" ${name} url)
  string(JSON sha256 GET "${dependency_manifest}" ${name} sha256)
  FetchContent_Declare(${name} URL "${url}" URL_HASH SHA256=${sha256} ${ARGN})
endfunction()
qics_dependency(csv_parser SOURCE_SUBDIR headers_only)
qics_dependency(qasmtools SOURCE_SUBDIR headers_only)
FetchContent_MakeAvailable(csv_parser qasmtools)
qics_dependency(stim EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(stim)
target_compile_options(libstim PRIVATE -include cstdint)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_MODULE_STD ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CLI11_MODULES ON)
qics_dependency(cli11 EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(cli11)

add_library(qics_core STATIC src/simulation/tableau.cpp src/simulation/edit_cache.cpp)
find_package(OpenMP REQUIRED COMPONENTS CXX)
target_sources(qics_core PRIVATE src/input/qasm.cpp src/input/cliffordopt.cpp src/app/results.cpp)
target_include_directories(qics_core SYSTEM PRIVATE
  ${csv_parser_SOURCE_DIR}/single_include ${qasmtools_SOURCE_DIR}/include)
target_link_libraries(qics_core PRIVATE libstim OpenMP::OpenMP_CXX)
target_sources(qics_core PUBLIC FILE_SET CXX_MODULES FILES
  src/qics.cppm src/simulation/circuit.cppm src/simulation/tableau.cppm
  src/simulation/edit_cache.cppm src/simulation/adaptive_cache.cppm src/input/qasm.cppm src/input/cliffordopt.cppm
  src/app/trace.cppm src/app/batch.cppm src/app/comparison.cppm src/app/timing.cppm src/app/results.cppm src/app/verify.cppm)

add_executable(qics src/app/main.cpp)
target_sources(qics PRIVATE FILE_SET CXX_MODULES FILES src/app/cli.cppm)
target_link_libraries(qics PRIVATE qics_core CLI11::Module)
install(TARGETS qics RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
  add_test(NAME parallel-siblings COMMAND qics ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv example
    --workers 3 --variants 7 --alternate-variants 1 --batches 6 --alternate-edits 2
    --slots 0,1 --cache-selected --defer-cache --bypass-edits 2 --profile)
  set_tests_properties(parallel-siblings PROPERTIES PASS_REGULAR_EXPRESSION "bypassed batches=3")
  add_test(NAME defer-cache-through-dense-batches COMMAND qics ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv example
    --batches 10 --variants 4 --alternate-variants 1 --edits 2 --alternate-edits 1 --defer-cache --bypass-edits 2 --profile)
  set_tests_properties(defer-cache-through-dense-batches PROPERTIES PASS_REGULAR_EXPRESSION "bypassed batches=1")
  add_test(NAME resume-cache-after-dense-batch COMMAND qics ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv example
    --batches 5 --variants 3 --edits 1 --alternate-edits 2 --bypass-edits 2 --profile)
  set_tests_properties(resume-cache-after-dense-batch PROPERTIES PASS_REGULAR_EXPRESSION "bypassed batches=2")
  add_test(NAME delayed-cache-start COMMAND qics ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv example
    --batches 5 --variants 1 --seed 17 --profile --defer-cache)
  set_tests_properties(delayed-cache-start PROPERTIES PASS_REGULAR_EXPRESSION "decisions: unchanged=1")
  add_test(NAME resume-corpus COMMAND qics ${CMAKE_CURRENT_SOURCE_DIR}/tests/circuits.csv --verify-corpus --first-record 2 --last-record 2 --progress)
  set_tests_properties(resume-corpus PROPERTIES PASS_REGULAR_EXPRESSION "circuits=1 slots=0 signed_comparisons=1")
  add_test(NAME multi-chunk-csv COMMAND ${CMAKE_COMMAND} -DQICS=$<TARGET_FILE:qics>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/large_csv.cmake)
  add_executable(test_selected_slots tests/selected_slots.cpp)
  target_link_libraries(test_selected_slots PRIVATE qics_core)
  add_test(NAME selected-gate-slots COMMAND test_selected_slots)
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

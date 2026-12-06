cmake_minimum_required(VERSION 4.4.4)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
project(qics DESCRIPTION "Quantum Incremental Circuit Simulation" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_MODULE_STD ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(qics src/main.cpp)
target_sources(qics PRIVATE FILE_SET CXX_MODULES FILES src/qics.cppm)

include(CTest)
if(BUILD_TESTING)
  add_test(NAME prints-project-name COMMAND qics)
  set_tests_properties(prints-project-name PROPERTIES PASS_REGULAR_EXPRESSION "Quantum Incremental Circuit Simulation")
endif()

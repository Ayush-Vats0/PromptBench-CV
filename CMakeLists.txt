cmake_minimum_required(VERSION 3.16)

project(PromptBenchCV
    VERSION 0.1.0
    LANGUAGES CXX
)

find_package(nlohmann_json 3.2.0 REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(promptbench_environment INTERFACE)

target_include_directories(promptbench_environment
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/cpp/include
)

add_executable(environment_contract_test
   cpp/src/in_memory_inspection_environment.cpp
   cpp/tests/environment_contract_test.cpp
)

add_executable(inspection_loader_test
    cpp/src/inspection_loader.cpp
    cpp/tests/inspection_loader_test.cpp
    cpp/src/in_memory_inspection_environment.cpp
)

target_link_libraries(environment_contract_test
    PRIVATE
        promptbench_environment
        nlohmann_json::nlohmann_json
)

target_link_libraries(inspection_loader_test
    PRIVATE
        promptbench_environment
        nlohmann_json::nlohmann_json
)

target_compile_definitions(inspection_loader_test
    PRIVATE
        PROMPTBENCH_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures"
)

enable_testing()

add_test(
    NAME environment_contract_test
    COMMAND environment_contract_test
)

add_test(
    NAME inspection_loader_test
    COMMAND inspection_loader_test
)

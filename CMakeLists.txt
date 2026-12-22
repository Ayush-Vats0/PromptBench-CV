cmake_minimum_required(VERSION 3.16)

project(PromptBenchCV
    VERSION 0.1.0
    LANGUAGES CXX
)

find_package(nlohmann_json 3.2.0 REQUIRED)

find_package(
    Python
    COMPONENTS Interpreter Development.Module
    REQUIRED
)

find_package(pybind11 CONFIG REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(promptbench_environment
    cpp/src/inspection_loader.cpp
    cpp/src/in_memory_inspection_environment.cpp
    cpp/src/inspection_snapshot.cpp
    cpp/src/semantic_validator.cpp
    cpp/src/decision_policy.cpp
    cpp/src/evaluation_engine.cpp
    cpp/src/agent_processing_facade.cpp
    cpp/src/inspection_integrity_validator.cpp
    cpp/src/evaluation_facade.cpp
)

set_target_properties(
    promptbench_environment
    PROPERTIES
        POSITION_INDEPENDENT_CODE ON
)

target_include_directories(promptbench_environment
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/cpp/include
)

target_link_libraries(promptbench_environment
    PUBLIC
        nlohmann_json::nlohmann_json
)

add_executable(environment_contract_test
    cpp/tests/environment_contract_test.cpp
)

target_link_libraries(environment_contract_test
    PRIVATE
        promptbench_environment
)

add_executable(inspection_loader_test
    cpp/tests/inspection_loader_test.cpp
)

target_link_libraries(inspection_loader_test
    PRIVATE
        promptbench_environment
)

target_compile_definitions(inspection_loader_test
    PRIVATE
        PROMPTBENCH_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures"
)

add_executable(decision_policy_test
    cpp/tests/decision_policy_test.cpp
)

target_link_libraries(decision_policy_test
    PRIVATE
        promptbench_environment
)

add_executable(evaluation_engine_test
    cpp/tests/evaluation_engine_test.cpp
)

target_link_libraries(evaluation_engine_test
    PRIVATE promptbench_environment
)

add_executable(agent_processing_facade_test
    cpp/tests/agent_processing_facade_test.cpp
)

target_link_libraries(agent_processing_facade_test
    PRIVATE promptbench_environment
)

target_compile_definitions(agent_processing_facade_test
    PRIVATE
        PROMPTBENCH_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures"
)

add_executable(inspection_integrity_validator_test
    cpp/tests/inspection_integrity_validator_test.cpp
)

target_link_libraries(inspection_integrity_validator_test
    PRIVATE promptbench_environment
)

pybind11_add_module(
    _promptbench_core
    cpp/src/python_bindings.cpp
)

target_link_libraries(
    _promptbench_core
    PRIVATE promptbench_environment
)

set_target_properties(
    _promptbench_core
    PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY
        "${CMAKE_BINARY_DIR}/python"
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

add_test(
    NAME decision_policy_test
    COMMAND decision_policy_test
)

add_test(
    NAME evaluation_engine_test
    COMMAND evaluation_engine_test
)

add_test(
    NAME agent_processing_facade_test
    COMMAND agent_processing_facade_test
)
add_test(
    NAME inspection_integrity_validator_test
    COMMAND inspection_integrity_validator_test
)

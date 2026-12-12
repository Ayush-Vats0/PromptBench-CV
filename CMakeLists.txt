cmake_minimum_required(VERSION 3.16)

project(PromptBenchCV
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(promptbench_environment INTERFACE)

target_include_directories(promptbench_environment
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/cpp/include
)

add_executable(environment_contract_test
    cpp/tests/environment_contract_test.cpp
    cpp/src/in_memory_inspection_environment.cpp
)

target_link_libraries(environment_contract_test
    PRIVATE
        promptbench_environment
)

enable_testing()

add_test(
    NAME environment_contract_test
    COMMAND environment_contract_test
)


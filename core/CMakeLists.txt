cmake_minimum_required(VERSION 3.16)
project(runic_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(runic_core
    src/engine.cpp
)
target_include_directories(runic_core PUBLIC include)

enable_testing()

add_executable(test_insert tests/test_insert.cpp)
target_link_libraries(test_insert PRIVATE runic_core)
add_test(NAME test_insert COMMAND test_insert)

add_executable(test_erase tests/test_erase.cpp)
target_link_libraries(test_erase PRIVATE runic_core)
add_test(NAME test_erase COMMAND test_erase)

add_executable(test_sync tests/test_sync.cpp)
target_link_libraries(test_sync PRIVATE runic_core)
add_test(NAME test_sync COMMAND test_sync)
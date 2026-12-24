cmake_minimum_required(VERSION 3.16)
project(runic_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(runic_core
    src/engine.cpp
)
target_include_directories(runic_core PUBLIC include)

enable_testing()
add_executable(engine_test tests/engine_test.cpp)
target_link_libraries(engine_test PRIVATE runic_core)
add_test(NAME engine_test COMMAND engine_test)
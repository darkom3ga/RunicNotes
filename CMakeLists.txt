cmake_minimum_required(VERSION 3.16)
project(RunicNotes LANGUAGES CXX)

include(CTest)
include(FetchContent)

set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(nlohmann_json)

add_subdirectory(core)
add_subdirectory(protocol)
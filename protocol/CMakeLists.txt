add_library(runic_protocol
    src/protocol.cpp
)

target_include_directories(runic_protocol PUBLIC include)
target_link_libraries(runic_protocol
    PUBLIC runic_core
    PRIVATE nlohmann_json::nlohmann_json
)

add_executable(test_protocol tests/test_protocol.cpp)
target_link_libraries(test_protocol PRIVATE runic_protocol)
add_test(NAME test_protocol COMMAND test_protocol)
target_sources(spectator-registry
    PRIVATE
    registry.cpp
)

target_include_directories(spectator-registry
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(registry-test test_registry.cpp)
target_link_libraries(registry-test PRIVATE
    GTest::gtest
    GTest::gtest_main
    spectator-registry
)
add_test(NAME registry-test COMMAND registry-test)
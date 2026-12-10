target_sources(spectator-registry
    PRIVATE
    config.cpp
)

target_include_directories(spectator-registry
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(config-tests
    test_config.cpp
)

target_link_libraries(config-tests PRIVATE
    spectator-registry
    GTest::gtest
    GTest::gtest_main
)

add_test(
    NAME config-tests
    COMMAND config-tests
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

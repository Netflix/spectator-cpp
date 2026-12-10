add_library(spectator-config 
    config.cpp
)

target_include_directories(spectator-config
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(spectator-config
    PUBLIC
    spectator-writer-config
    spectator-utils
    # Only the sources use the logger (spdlog); the public header does not include it.
    PRIVATE
    spectator-logger
)

add_executable(config-tests
    test_config.cpp
)

target_link_libraries(config-tests PRIVATE 
    spectator-config 
    spectator-writer-config
    GTest::gtest 
    GTest::gtest_main
)

add_test(
    NAME config-tests
    COMMAND config-tests
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

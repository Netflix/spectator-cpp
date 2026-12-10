target_sources(spectator-registry
    PRIVATE
    writer_config.cpp
    writer_config.h
)

target_include_directories(spectator-registry
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(test_writer_config
    test_writer_config.cpp)

target_link_libraries(test_writer_config
    PRIVATE
    spectator-registry
    GTest::gtest
    GTest::gmock
    GTest::gtest_main
)

add_test(NAME writer_config_test COMMAND test_writer_config)

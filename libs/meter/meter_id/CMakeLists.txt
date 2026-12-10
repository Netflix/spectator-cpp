target_sources(spectator-registry
    PRIVATE
    meter_id.cpp
)

target_include_directories(spectator-registry
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(MeterID-test
    test_meter_id.cpp
)

target_link_libraries(MeterID-test PRIVATE
    GTest::gtest
    GTest::gtest_main
    spectator-registry
)

add_test(NAME MeterID-test COMMAND MeterID-test)
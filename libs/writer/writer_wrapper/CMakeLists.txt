add_library(spectator-writer-wrapper
    buffered_writer.cpp
    writer.cpp
)

target_include_directories(spectator-writer-wrapper
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(spectator-writer-wrapper
    PUBLIC
    spectator-utils
    spectator-writer-types
    # Only the sources use the logger (spdlog); the public headers do not include it.
    PRIVATE
    spectator-logger
)

add_executable(writer_test
    test_writer.cpp
)

target_link_libraries(writer_test
    PRIVATE
    GTest::GTest
    GTest::Main
    spectator-writer-wrapper
    spectator-meter-types
    spectator-meter-id
    uds_server_lib
    # test_writer.cpp uses Boost.Asio and the logger itself.
    Boost::boost
    spectator-logger
)
add_test(NAME writer_test COMMAND writer_test)

add_executable(buffered_writer_test
    test_buffered_writer.cpp
)

target_link_libraries(buffered_writer_test
    PRIVATE
    GTest::GTest
    GTest::Main
    spectator-writer-wrapper
    # test_buffered_writer.cpp uses the logger and spdlog itself.
    spectator-logger
)
add_test(NAME buffered_writer_test COMMAND buffered_writer_test)
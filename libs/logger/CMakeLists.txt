# Header-only. spectator-registry links spdlog, which logger.h includes.
target_include_directories(spectator-registry
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
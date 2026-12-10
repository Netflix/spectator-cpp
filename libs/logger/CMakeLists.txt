# Header-only. logger.h is not a public header, because it includes spdlog.
target_include_directories(spectator-registry
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# For tests that use the logger themselves; they link spectator-registry as well. spectator-registry does not link this
# target, so it never becomes part of what consumers link.
add_library(spectator-logger INTERFACE)

target_include_directories(spectator-logger
    INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(spectator-logger
    INTERFACE
    spdlog::spdlog
)

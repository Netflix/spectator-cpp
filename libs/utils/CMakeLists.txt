target_sources(spectator-registry
    PRIVATE
    src/util.cpp
    include/singleton.h
    include/util.h
)

target_include_directories(spectator-registry
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
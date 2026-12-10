cmake_minimum_required(VERSION 3.15)
project(spectator-cpp LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-pedantic -Werror -Wall -Wno-missing-braces -fno-omit-frame-pointer)

# Find dependencies (handled by Conan)
find_package(spdlog REQUIRED)
find_package(GTest REQUIRED)
find_package(Boost REQUIRED)
# Boost.Asio is header-only (Boost::boost), so nothing else pulls in the thread library for us.
find_package(Threads REQUIRED)

include(CTest)

# The library that consumers link, and the only library the project builds; the tests link it too. spectator/ and each
# directory under libs/ add their own sources and include directories to it, so it has to exist before those
# directories are added.
add_library(spectator-registry)

target_link_libraries(spectator-registry
    PUBLIC
    Threads::Threads
    # Only the sources use spdlog and Boost; the public headers include neither, so consumers do not need their headers.
    PRIVATE
    spdlog::spdlog
    Boost::boost
)

# Add subdirectories
add_subdirectory(libs)
add_subdirectory(spectator)
add_subdirectory(performance_tests)

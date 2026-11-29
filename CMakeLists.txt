cmake_minimum_required(VERSION 3.20)
project(AetherFS CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(AETHER_MAIN ON)
set(AETHER_TEST OFF)
set(AETHER_BENCHMARK OFF)

if (AETHER_MAIN)
    message(STATUS "Building Aether at regular mode")
    add_subdirectory(src)

elseif(AETHER_TEST)
    message(STATUS "Building Aether for tests")
    add_subdirectory(tests)

endif()


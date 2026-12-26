cmake_minimum_required(VERSION 3.20)
project(Mo2_3D VERSION 3.0.0 LANGUAGES CXX)

# Keep a portable baseline while the native architecture is established.
# A later phase may raise this to C++23 after all target toolchains are verified.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MO2_BUILD_NATIVE_TESTS "Build Mo2-3D native core tests" ON)
option(MO2_ENABLE_WARNINGS "Enable useful compiler warnings on native targets" ON)
option(MO2_BUILD_BENCHMARKS "Build optional Mo2-3D native microbenchmarks" OFF)

add_subdirectory(native)

option(MO2_ENABLE_PACKAGING "Enable native CPack packages and install rules" ON)
if(MO2_ENABLE_PACKAGING)
    include(cmake/Packaging.cmake)
endif()

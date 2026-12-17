cmake_minimum_required(VERSION 3.20)
project(Mo2_3D LANGUAGES CXX)

option(MO2_BUILD_NATIVE_TESTS "Build Mo2-3D native core tests" ON)

add_subdirectory(native)

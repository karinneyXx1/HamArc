cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(HamArc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

add_subdirectory(bin)

enable_testing()
add_subdirectory(tests)

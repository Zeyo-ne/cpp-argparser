cmake_minimum_required(VERSION 3.14)
project(labwork3_argparser CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(lib)
add_subdirectory(bin)

add_subdirectory(tests)
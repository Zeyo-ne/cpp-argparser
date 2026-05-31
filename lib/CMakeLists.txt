cmake_minimum_required(VERSION 3.14)

add_library(argparser
    argparser.cpp
)

target_include_directories(argparser PUBLIC
    ${CMAKE_SOURCE_DIR}
)
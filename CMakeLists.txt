cmake_minimum_required(VERSION 4.2)
project(filescout CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(filescout)

target_compile_options(filescout
        PRIVATE
        -Wall
        -Wextra
        -Wpedantic)

target_sources(filescout
        PRIVATE
        src/main.cpp
        src/scanner.hpp
        src/scanner.cpp
        src/searcher.hpp
        src/searcher.cpp
        src/thread_pool.hpp
        src/thread_pool.cpp)

option(FILESCOUT_TIMING "Turn this on to view program time breakdown" OFF)

if(FILESCOUT_TIMING)
    target_compile_definitions(filescout PRIVATE FILESCOUT_TIMING)
endif()

cmake_minimum_required(VERSION 3.20)
project(ticker VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /O2 /permissive- /Zc:preprocessor)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O3 -march=native)
endif()

include_directories(include)

# CLI Binary
add_executable(ticker src/main.cpp)

# Unit Tests
add_executable(test_itch_parser tests/test_itch_parser.cpp)

# Benchmarks
add_executable(benchmark_parser benchmarks/benchmark_parser.cpp)

enable_testing()
add_test(NAME ItchParserTests COMMAND test_itch_parser)

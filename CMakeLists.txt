cmake_minimum_required(VERSION 3.28)
project(kv LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_executable(kv_tests tests/test_store.cpp)
target_include_directories(kv_tests PRIVATE extern/doctest)
target_compile_options(kv_tests PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME kv_tests COMMAND kv_tests)

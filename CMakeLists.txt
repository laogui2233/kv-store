cmake_minimum_required(VERSION 3.28)
project(kv LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

enable_testing()

add_library(kv_core src/store.cpp src/file_storage.cpp src/in_memory_index.cpp src/wal_codec.cpp)
target_include_directories(kv_core PUBLIC include)
target_compile_options(kv_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(kv_tests tests/test_store.cpp)
target_include_directories(kv_tests PRIVATE extern/doctest)
target_compile_options(kv_tests PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(kv_tests PRIVATE kv_core)
add_test(NAME kv_tests COMMAND kv_tests)

add_executable(kv_demo src/main.cpp)
target_link_libraries(kv_demo PRIVATE kv_core)
target_compile_options(kv_demo PRIVATE -Wall -Wextra -Wpedantic)

add_executable(kv_bench src/bench.cpp)
target_link_libraries(kv_bench PRIVATE kv_core)
target_compile_options(kv_bench PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS kv_demo kv_bench RUNTIME DESTINATION bin)
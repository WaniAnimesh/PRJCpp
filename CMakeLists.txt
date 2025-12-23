cmake_minimum_required(VERSION 3.16)
project(lob-matching-engine VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-march=native -O3 -pipe -fno-exceptions -fno-rtti)

# library
add_library(lob STATIC
    src/OrderBook.cpp
)

target_include_directories(lob PUBLIC include)
target_compile_definitions(lob PUBLIC LOB_ENABLE_ASSERTS=1)

# benchmark executable (requires Google Benchmark installed)
find_package(benchmark QUIET)

if (benchmark_FOUND)
  add_executable(bench_matching benchmarks/bench_matching.cpp)
  target_link_libraries(bench_matching PRIVATE lob benchmark::benchmark)
else()
  message(STATUS "Google Benchmark not found. Benchmarks will not be built.")
endif()

# example small runner (optional)
add_executable(lob_demo src/main.cpp)
target_link_libraries(lob_demo PRIVATE lob)

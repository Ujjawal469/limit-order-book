cmake_minimum_required(VERSION 3.20)
project(lob_google_benchmark LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(LOB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_library(lob_bench STATIC
  ${LOB_ROOT}/src/order_book.cpp
  ${LOB_ROOT}/src/pooled_order_book.cpp
  ${LOB_ROOT}/src/instrument_router.cpp
  ${LOB_ROOT}/src/itch_decoder.cpp
  ${LOB_ROOT}/src/itch_replay.cpp
  ${LOB_ROOT}/src/rdtscp_bench.cpp
  ${LOB_ROOT}/src/perf_counters.cpp
  ${LOB_ROOT}/src/mold_udp64_receiver.cpp
  ${LOB_ROOT}/src/spsc_queue.cpp
  ${LOB_ROOT}/src/itch_pipeline.cpp
)
target_include_directories(lob_bench PUBLIC ${LOB_ROOT}/include)
target_compile_options(lob_bench PRIVATE -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Wshadow)

include(FetchContent)
FetchContent_Declare(
  googlebenchmark
  URL https://github.com/google/benchmark/archive/refs/tags/v1.9.1.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

add_executable(lob_benchmark lob_benchmark.cpp)
target_link_libraries(lob_benchmark PRIVATE lob_bench benchmark::benchmark)
target_compile_options(lob_benchmark PRIVATE -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Wshadow)

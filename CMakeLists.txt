cmake_minimum_required(VERSION 3.20)
project(limit_order_book LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(lob src/order_book.cpp)
target_include_directories(lob PUBLIC include)
target_compile_options(lob PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(st1_rejects tests/st1_rejects.cpp)
target_link_libraries(st1_rejects PRIVATE lob GTest::gtest_main)
target_compile_options(st1_rejects PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st1 COMMAND st1_rejects)

add_executable(st2_rest tests/st2_rest.cpp)
target_link_libraries(st2_rest PRIVATE lob GTest::gtest_main)
target_compile_options(st2_rest PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st2 COMMAND st2_rest)

add_executable(st3_match tests/st3_match.cpp)
target_link_libraries(st3_match PRIVATE lob GTest::gtest_main)
target_compile_options(st3_match PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st3 COMMAND st3_match)

add_executable(st4_ioc tests/st4_ioc.cpp)
target_link_libraries(st4_ioc PRIVATE lob GTest::gtest_main)
target_compile_options(st4_ioc PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st4 COMMAND st4_ioc)

add_executable(st5_fok tests/st5_fok.cpp)
target_link_libraries(st5_fok PRIVATE lob GTest::gtest_main)
target_compile_options(st5_fok PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st5 COMMAND st5_fok)

add_executable(st6_post_only tests/st6_post_only.cpp)
target_link_libraries(st6_post_only PRIVATE lob GTest::gtest_main)
target_compile_options(st6_post_only PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st6 COMMAND st6_post_only)

add_executable(st7_trace tests/st7_trace.cpp)
target_link_libraries(st7_trace PRIVATE lob GTest::gtest_main)
target_compile_options(st7_trace PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st7 COMMAND st7_trace)

add_executable(st8_cancel tests/st8_cancel.cpp)
target_link_libraries(st8_cancel PRIVATE lob GTest::gtest_main)
target_compile_options(st8_cancel PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st8 COMMAND st8_cancel)

add_executable(st9_modify tests/st9_modify.cpp)
target_link_libraries(st9_modify PRIVATE lob GTest::gtest_main)
target_compile_options(st9_modify PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st9 COMMAND st9_modify)

add_executable(st10_cross tests/st10_cross.cpp)
target_link_libraries(st10_cross PRIVATE lob GTest::gtest_main)
target_compile_options(st10_cross PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st10 COMMAND st10_cross)

add_executable(st11_quotes tests/st11_quotes.cpp)
target_link_libraries(st11_quotes PRIVATE lob GTest::gtest_main)
target_compile_options(st11_quotes PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st11 COMMAND st11_quotes)

add_executable(st12_depth tests/st12_depth.cpp)
target_link_libraries(st12_depth PRIVATE lob GTest::gtest_main)
target_compile_options(st12_depth PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st12 COMMAND st12_depth)

add_executable(st13_find tests/st13_find.cpp)
target_link_libraries(st13_find PRIVATE lob GTest::gtest_main)
target_compile_options(st13_find PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st13 COMMAND st13_find)

add_executable(st14_tif tests/st14_tif.cpp)
target_link_libraries(st14_tif PRIVATE lob GTest::gtest_main)
target_compile_options(st14_tif PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
add_test(NAME st14 COMMAND st14_tif)

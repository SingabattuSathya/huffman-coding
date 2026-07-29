cmake_minimum_required(VERSION 3.15)
project(huffman LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Shared code, reused by the huff tool and the tests.
add_library(huffcore
    src/bitio/BitWriter.cpp
    src/bitio/BitReader.cpp)
target_include_directories(huffcore PUBLIC src)

add_executable(huff src/main.cpp)
target_link_libraries(huff PRIVATE huffcore)

if(MSVC)
    target_compile_options(huffcore PRIVATE /W4)
    target_compile_options(huff PRIVATE /W4)
else()
    target_compile_options(huffcore PRIVATE -Wall -Wextra)
    target_compile_options(huff PRIVATE -Wall -Wextra)
endif()

enable_testing()

add_executable(test_bitio tests/test_bitio.cpp)
target_link_libraries(test_bitio PRIVATE huffcore)
add_test(NAME bitio COMMAND test_bitio)

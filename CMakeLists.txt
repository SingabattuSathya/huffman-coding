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
    src/bitio/BitReader.cpp
    src/io/FileIO.cpp
    src/huffman/Frequencies.cpp
    src/huffman/HuffmanTree.cpp
    src/huffman/CanonicalHuffman.cpp
    src/Encoder.cpp
    src/Decoder.cpp)
target_include_directories(huffcore PUBLIC src)

add_executable(huff src/main.cpp)
target_link_libraries(huff PRIVATE huffcore)

add_executable(benchmark benchmarks/benchmark.cpp)
target_link_libraries(benchmark PRIVATE huffcore)

if(MSVC)
    target_compile_options(huffcore PRIVATE /W4)
    target_compile_options(huff PRIVATE /W4)
    target_compile_options(benchmark PRIVATE /W4)
else()
    target_compile_options(huffcore PRIVATE -Wall -Wextra)
    target_compile_options(huff PRIVATE -Wall -Wextra)
    target_compile_options(benchmark PRIVATE -Wall -Wextra)
endif()

enable_testing()

# Register a test executable. Tests rely on assert(), so we undefine NDEBUG to
# keep assertions live even in a Release build (which would otherwise strip them).
function(add_huff_test name)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE huffcore)
    target_compile_options(${name} PRIVATE $<$<CONFIG:Release>:-UNDEBUG>)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_huff_test(test_bitio)
add_huff_test(test_frequencies)
add_huff_test(test_huffmantree)
add_huff_test(test_canonical)
add_huff_test(test_encoder)
add_huff_test(test_roundtrip)
add_huff_test(test_edgecases)
add_huff_test(test_property)

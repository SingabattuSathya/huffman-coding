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

add_executable(test_frequencies tests/test_frequencies.cpp)
target_link_libraries(test_frequencies PRIVATE huffcore)
add_test(NAME frequencies COMMAND test_frequencies)

add_executable(test_huffmantree tests/test_huffmantree.cpp)
target_link_libraries(test_huffmantree PRIVATE huffcore)
add_test(NAME huffmantree COMMAND test_huffmantree)

add_executable(test_canonical tests/test_canonical.cpp)
target_link_libraries(test_canonical PRIVATE huffcore)
add_test(NAME canonical COMMAND test_canonical)

add_executable(test_encoder tests/test_encoder.cpp)
target_link_libraries(test_encoder PRIVATE huffcore)
add_test(NAME encoder COMMAND test_encoder)

add_executable(test_roundtrip tests/test_roundtrip.cpp)
target_link_libraries(test_roundtrip PRIVATE huffcore)
add_test(NAME roundtrip COMMAND test_roundtrip)

add_executable(test_edgecases tests/test_edgecases.cpp)
target_link_libraries(test_edgecases PRIVATE huffcore)
add_test(NAME edgecases COMMAND test_edgecases)

add_executable(test_property tests/test_property.cpp)
target_link_libraries(test_property PRIVATE huffcore)
add_test(NAME property COMMAND test_property)

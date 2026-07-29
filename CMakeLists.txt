cmake_minimum_required(VERSION 3.15)

project(huffman
    VERSION 0.1.0
    DESCRIPTION "A Huffman-based file compressor"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to a Release build if the user didn't pick one.
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(huff
    src/main.cpp)

# Turn on a sensible set of warnings.
if(MSVC)
    target_compile_options(huff PRIVATE /W4)
else()
    target_compile_options(huff PRIVATE -Wall -Wextra)
endif()

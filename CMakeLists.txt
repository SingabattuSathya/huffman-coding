cmake_minimum_required(VERSION 3.15)
project(huffman LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(huff
    src/main.cpp
    src/bitio/BitWriter.cpp
    src/bitio/BitReader.cpp)

target_include_directories(huff PRIVATE src)

if(MSVC)
    target_compile_options(huff PRIVATE /W4)
else()
    target_compile_options(huff PRIVATE -Wall -Wextra)
endif()

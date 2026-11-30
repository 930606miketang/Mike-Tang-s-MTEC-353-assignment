cmake_minimum_required(VERSION 3.16)
project(SimpleReverb VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(SimpleReverb
    src/main.cpp
    src/SimpleReverb.cpp
)

target_include_directories(SimpleReverb PRIVATE src)

if(MSVC)
    target_compile_options(SimpleReverb PRIVATE /W4 /O2)
else()
    target_compile_options(SimpleReverb PRIVATE -Wall -Wextra -O3)
endif()

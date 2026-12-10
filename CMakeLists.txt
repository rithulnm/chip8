cmake_minimum_required(VERSION 3.20)
project(chip8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

add_executable(chip8 src/main.cpp
    src/platform.cpp
    src/cpu.cpp
    src/machine.cpp)

target_link_libraries(chip8 PRIVATE SDL2::SDL2main SDL2::SDL2)
target_compile_options(chip8 PRIVATE -Wall -Wextra)

add_executable(chip8_tests tests/test_cpu.cpp src/cpu.cpp)
target_include_directories(chip8_tests PRIVATE src)

add_executable(xorshift_tests tests/tests_xorshift.cpp)
target_include_directories(xorshift_tests PRIVATE src)
target_compile_options(xorshift_tests PRIVATE -Wall -Wextra)
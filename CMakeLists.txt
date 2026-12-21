cmake_minimum_required(VERSION 3.20)
project(chip8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)

#core lib (emulation+testing)
add_library(chip8_core STATIC
            src/cpu.cpp
            src/machine.cpp
            src/disassembler.cpp)
    
target_include_directories(chip8_core PUBLIC src)
target_compile_options(chip8_core PRIVATE -Wall -Wextra)

add_executable(chip8
                src/main.cpp
                src/platform.cpp
                src/audio.cpp
                src/events.cpp
                src/splash.cpp
                src/ui.cpp
                src/ui/panels.cpp
                src/ui/watch_tab.cpp
                src/ui/disassembly_tab.cpp
                src/ui/registers_tab.cpp
                src/ui/memory_tab.cpp

                ${IMGUI_DIR}/imgui.cpp
                ${IMGUI_DIR}/imgui_draw.cpp
                ${IMGUI_DIR}/imgui_tables.cpp
                ${IMGUI_DIR}/imgui_widgets.cpp
                ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
                ${IMGUI_DIR}/backends/imgui_impl_sdlrenderer2.cpp)

target_include_directories(chip8 PRIVATE
                        ${IMGUI_DIR}
                        ${IMGUI_DIR}/backends)

target_link_libraries(chip8 PRIVATE
                        chip8_core
                        SDL2::SDL2main
                        SDL2::SDL2)

target_compile_options(chip8 PRIVATE -Wall -Wextra)

enable_testing()

add_executable(chip8_tests tests/test_cpu.cpp)
add_executable(xorshift_tests tests/tests_xorshift.cpp)
add_executable(hash_tests tests/test_hash.cpp)
add_executable(disassembler_tests tests/test_disassembler.cpp)
add_executable(breakpoint_tests tests/test_breakpoint.cpp)

foreach(test_name IN ITEMS
    chip8_tests
    xorshift_tests
    hash_tests
    disassembler_tests
    breakpoint_tests)
    target_link_libraries(${test_name} PRIVATE chip8_core)
    target_compile_options(${test_name} PRIVATE -Wall -Wextra)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()


cmake_minimum_required(VERSION 3.20)
project(chip8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)

add_executable(chip8
    src/main.cpp
    src/platform.cpp
    src/cpu.cpp
    src/machine.cpp
    src/disassembler.cpp
    src/audio.cpp
    
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp

    ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdlrenderer2.cpp
    src/events.cpp
    src/splash.cpp
    src/ui/watch_tab.cpp
    src/ui.cpp
    src/ui/panels.cpp
    src/ui/disassembly_tab.cpp
    src/ui/registers_tab.cpp
    src/ui/memory_tab.cpp
    
)

target_include_directories(chip8 PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_link_libraries(chip8 PRIVATE
    SDL2::SDL2main
    SDL2::SDL2
)

target_compile_options(chip8 PRIVATE -Wall -Wextra)

add_executable(chip8_tests tests/test_cpu.cpp src/cpu.cpp)
target_include_directories(chip8_tests PRIVATE src)

add_executable(xorshift_tests tests/tests_xorshift.cpp)
target_include_directories(xorshift_tests PRIVATE src)
target_compile_options(xorshift_tests PRIVATE -Wall -Wextra)

add_executable(hash_tests
    tests/test_hash.cpp
    src/cpu.cpp
    src/machine.cpp
)
target_include_directories(hash_tests PRIVATE src)
target_compile_options(hash_tests PRIVATE -Wall -Wextra)

add_executable(disassembler_tests
    tests/test_disassembler.cpp
    src/disassembler.cpp
)
target_include_directories(disassembler_tests PRIVATE src)
target_compile_options(disassembler_tests PRIVATE -Wall -Wextra)

add_executable(breakpoint_tests
    tests/test_breakpoint.cpp
    src/machine.cpp
    src/cpu.cpp
)
target_include_directories(breakpoint_tests PRIVATE src)
target_compile_options(breakpoint_tests PRIVATE -Wall -Wextra)

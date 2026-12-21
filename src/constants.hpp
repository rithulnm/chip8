#pragma once

#include <cstdint>
#include <cstddef>

constexpr int WIDTH = 64;
constexpr int HEIGHT = 32;

constexpr int SCALE = 10;
constexpr float DISPLAY_SCALE = 11.0f;

constexpr int V_REG_SIZE = 16;
constexpr std::uint16_t MEMORY_SIZE = 4096;
constexpr std::uint16_t PROGRAM_START = 0x200;

constexpr int STACK_SIZE = 16;

constexpr std::uint16_t FONT_START = 0x050;

constexpr std::size_t STATE_SIZE = 6246; //sum of all the reg and var in cpu state


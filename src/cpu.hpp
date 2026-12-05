#pragma once

#include <cstdint>
#include "constants.hpp"
#include <array>
#include <random>

struct CPU {
    std::array<std::uint8_t, MEMORY_SIZE> memory {};
    std::array<std::uint8_t, V_REG_SIZE> V{};
    std::uint8_t disp[HEIGHT][WIDTH] {};

    std::uint16_t pc = PROGRAM_START;
    std::uint16_t I = 0;
    std::uint16_t romEnd = PROGRAM_START;

    std::array<std::uint16_t, STACK_SIZE> stack {};
    uint8_t sp {0};

    std::mt19937 gen {std::random_device{}()};
    std::uniform_int_distribution<> distrib {0, 255};
};

bool loadROM(CPU& cpu, const char* filename);
bool executeInstruction(CPU& cpu);
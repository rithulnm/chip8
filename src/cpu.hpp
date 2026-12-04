#pragma once

#include <cstdint>
#include "constants.hpp"

struct CPU {
    std::uint8_t memory[MEMORY_SIZE] {};
    std::uint8_t V[16] {};
    std::uint8_t disp[32][64] {};

    std::uint16_t pc = PROGRAM_START;
    std::uint16_t I = 0;
    std::uint16_t romEnd = PROGRAM_START;
};

bool loadROM(CPU& cpu, const char* filename);
bool executeInstruction(CPU& cpu);
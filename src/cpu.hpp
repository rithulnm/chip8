#pragma once

#include <cstdint>
#include "constants.hpp"
#include <array>
#include <random>
#include <string>

enum class CPUFault {
    None,
    StackOverflow,
    StackUnderflow,
    PCOutOfRange,
    MemoryOutOfRange,
    UnknownOpcode
};

struct Quirks {
    bool shiftUsesVY = false;
    bool loadStoreIncrementsI = false;
    bool clipSprites = true;
    bool jumpUsesVX = true;
    bool logicResetsVF = false;
    bool displayWait = false;
};

struct CPU {

    CPU();
    Quirks quirks;
    CPUFault fault = CPUFault::None;
    
    std::array<std::uint8_t, MEMORY_SIZE> memory {};
    std::array<std::uint8_t, V_REG_SIZE> V{};
    std::uint8_t disp[HEIGHT][WIDTH] {};

    std::uint16_t pc = PROGRAM_START;
    std::uint16_t I = 0;
    std::uint16_t romEnd = PROGRAM_START;

    std::array<std::uint16_t, STACK_SIZE> stack {};
    uint8_t sp {0};

    uint8_t delayTimer = 0;
    uint8_t soundTimer = 0;
    std::array<bool, 16> keys{};
    std::array<bool, 16> keyPressed{};
    bool waitingForKey = false;
    bool keyLatched = false;
    uint8_t latchedKey = 0;
    uint8_t keyRegister = 0;
    
    std::mt19937 gen {std::random_device{}()};
    std::uniform_int_distribution<> distrib {0, 255};

    bool drawReady = false;
    bool drawWaiting = false; 
};

bool loadROM(CPU& cpu, const char* filename);
bool executeInstruction(CPU& cpu);
void tickTimers(CPU& cpu);
void handleKeyPress(CPU& cpu);
bool resetCPU(CPU& cpu, const char* filename);
bool setQuirks(CPU& cpu, const std::string& preset);
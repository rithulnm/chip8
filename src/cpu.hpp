#pragma once

#include <cstdint>
#include <array>
#include <string>
#include "constants.hpp"
#include "xorshift.hpp"
#include <vector>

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
    std::uint16_t romSize = 0;

    std::array<std::uint16_t, STACK_SIZE> stack {};
    std::uint8_t sp {0};

    std::uint8_t delayTimer = 0;
    std::uint8_t soundTimer = 0;
    std::uint32_t cyclesInFrame = 0;
    
    std::array<bool, 16> keys{};
    std::array<bool, 16> keyPressed{};
    bool waitingForKey = false;
    bool keyLatched = false;
    std::uint8_t latchedKey = 0;
    std::uint8_t keyRegister = 0;
    
    std::uint32_t initialSeed = 0;
    Xorshift32 rng;

    bool drawReady = false;
    bool drawWaiting = false;
    
    const char* presetLabel = nullptr;
    std::vector<std::uint16_t> memoryWrites {};
};

bool loadROM(CPU& cpu, const char* filename);
bool executeInstruction(CPU& cpu);
void tickTimers(CPU& cpu);
void handleKeyPress(CPU& cpu);
bool resetCPU(CPU& cpu, const char* filename);
bool setQuirks(CPU& cpu, const std::string& preset);
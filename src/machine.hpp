#pragma once

#include <cstdint>
#include <vector>
#include <cstddef>
#include <utility>
#include "cpu.hpp"
#include "input.hpp"

using mState = std::vector<std::uint8_t>;

struct byteChange {
    std::uint16_t index = 0;
    std::uint8_t before = 0;
    std::uint8_t after = 0;
};

struct Breakpoints{
    std::vector<std::uint16_t> addresses;
};

struct StepRecord {
    std::vector<byteChange> changes;
    bool instructionExecuted = false;

    inputSample inputBefore;
    inputSample inputAfter;
};

constexpr std::size_t HISTORY_LIMIT = 10000;
struct History {
    std::vector<StepRecord> records;
    std::size_t cursor = 0;
};

void runFrame(CPU& cpu, std::uint32_t K, inputSample& sample);
void boundary(CPU& cpu, inputSample& sample);
bool step(CPU& cpu, std::uint32_t K, inputSample& sample, bool* instructionExecuted = nullptr);
std::uint64_t hashState(const CPU& cpu);
mState saveState(const CPU& cpu);
bool loadState(CPU& cpu, const mState& state);
StepRecord compareStates(const mState& before, const mState& after);

bool recordStep(CPU& cpu, std::uint32_t K, inputSample& sample, History& history, bool* instructionExecuted = nullptr);
bool stepBack(CPU& cpu, inputSample& sample, History& history);
bool stepForward(CPU& cpu, inputSample& sample, History& history);

void addBreakpoint(Breakpoints& breakpoints, std::uint16_t address);
void removeBreakpoint(Breakpoints& breakpoints, std::uint16_t address);
bool hasBreakpoint(const Breakpoints& breakpoints, std::uint16_t address);
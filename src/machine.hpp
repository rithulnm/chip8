#pragma once

#include <cstdint>
#include <vector>
#include <cstddef>
#include <utility>
#include "cpu.hpp"
#include "input.hpp"
#include <deque>

using mState = std::vector<std::uint8_t>;

struct ByteChange {
    std::uint16_t index = 0;
    std::uint8_t before = 0;
    std::uint8_t after = 0;
};


enum class ConditionOperator {
    Equal,
    NotEqual,
    Less,
    Greater,
    LessEqual,
    GreaterEqual
};

struct BPCondition {
    std::uint16_t address = 0;
    std::uint8_t registerIndex = 0;
    ConditionOperator operation = ConditionOperator::Equal;
    std::uint16_t value = 0;
};

struct Breakpoints {
    std::vector<std::uint16_t> addresses;
    std::vector<BPCondition> conditions;
    std::vector<std::uint16_t> memoryWriteAddresses;
};


struct StepRecord {
    std::vector<ByteChange> changes;
    std::vector<std::uint16_t> memoryWrites;
    bool instructionExecuted = false;

    InputSample inputBefore;
    InputSample inputAfter;
};

constexpr std::size_t HISTORY_LIMIT = 10000;
struct History {
    std::deque<StepRecord> records;
    std::size_t cursor = 0;
};

void runFrame(CPU& cpu, std::uint32_t K, InputSample& sample);
void boundary(CPU& cpu, InputSample& sample);
bool step(CPU& cpu, std::uint32_t K, InputSample& sample, bool* instructionExecuted = nullptr);
std::uint64_t hashState(const CPU& cpu);
mState saveState(const CPU& cpu);
bool loadState(CPU& cpu, const mState& state);
StepRecord compareStates(const mState& before, const mState& after);

bool recordStep(CPU& cpu, std::uint32_t K, InputSample& sample, History& history, bool* instructionExecuted = nullptr);
bool stepBack(CPU& cpu, InputSample& sample, History& history);
bool stepForward(CPU& cpu, InputSample& sample, History& history);

void addBreakpoint(Breakpoints& breakpoints, std::uint16_t address);
void removeBreakpoint(Breakpoints& breakpoints, std::uint16_t address);
bool hasBreakpoint(const Breakpoints& breakpoints, std::uint16_t address);

void setBreakpointCondition(Breakpoints& breakpoints, std::uint16_t address, std::uint8_t registerIndex, 
    ConditionOperator operation, std::uint16_t value);
void clearBreakpointCondition( Breakpoints& breakpoints, std::uint16_t address);
bool breakpointMatches( const Breakpoints& breakpoints, const CPU& cpu, std::uint16_t address);


void addMemoryWriteBreakpoint(Breakpoints& breakpoints, std::uint16_t address);
void removeMemoryWriteBreakpoint(Breakpoints& breakpoints, std::uint16_t address);
bool hasMemoryWriteBreakpoint(const Breakpoints& breakpoints, std::uint16_t address);
bool memoryWriteBreakpointMatches(const Breakpoints& breakpoints, const CPU& cpu, std::uint16_t* hitAddress = nullptr);
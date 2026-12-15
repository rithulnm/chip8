#include "machine.hpp"
#include <cassert>

namespace {
    bool isBlocked(const CPU& cpu) {
        return cpu.fault != CPUFault::None || cpu.waitingForKey || (cpu.drawWaiting && !cpu.drawReady);
    }

    std::uint64_t addByte(std::uint64_t hash, std::uint8_t byte){
        constexpr std::uint64_t kPrime = 0x100000001b3ULL;
        hash ^= static_cast<std::uint64_t>(byte);
        hash *= kPrime;
        return hash;
    }

    std::uint64_t add16(std::uint64_t hash, std::uint16_t value) {
        hash = addByte(hash, static_cast<std::uint8_t>(value & 0xFF));
        hash = addByte(hash, static_cast<std::uint8_t>((value >> 8) & 0xFF));
        return hash;
    }

    std::uint64_t add32(std::uint64_t hash, std::uint32_t value) {
        hash = addByte(hash, static_cast<std::uint8_t>(value & 0xFF));
        hash = addByte(hash, static_cast<std::uint8_t>((value >> 8) & 0xFF));
        hash = addByte(hash, static_cast<std::uint8_t>((value >> 16) & 0xFF));
        hash = addByte(hash, static_cast<std::uint8_t>((value >> 24) & 0xFF));
        return hash;
    }

    void append16(mState& state, std::uint16_t value) {
        state.push_back(static_cast<std::uint8_t>(value & 0xFF));
        state.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    }

    void append32(mState& state, std::uint32_t value) {
        for (int i = 0; i < 4; i++) {
            state.push_back(static_cast<std::uint8_t>(value & 0xFF));
            value >>= 8;
        }
    }

    std::uint16_t read16(const mState& state, std::size_t& pos) {
        std::uint16_t value = state[pos];
        value |= static_cast<std::uint16_t>(state[pos + 1]) << 8;
        pos += 2;
        return value;
    }

    std::uint32_t read32(const mState& state, std::size_t& pos) {
        std::uint32_t value = 0;

        for (int i = 0; i < 4; i++) {
            value |= static_cast<std::uint32_t>(state[pos + i]) << (8 * i);
        }

        pos += 4;
        return value;
    }

}

std::uint64_t hashState(const CPU& cpu) {
    constexpr std::uint64_t kOffsetBasis = 14695981039346656037ULL;
    std::uint64_t hash = kOffsetBasis;

    //V reg, Stack, I, pc, sp, 
    for (auto v : cpu.V) hash = addByte(hash, v);
    for (auto s :cpu.stack) hash = add16(hash, s);
    hash = add16(hash, cpu.I);
    hash = add16(hash, cpu.pc); 
    hash = addByte(hash, cpu.sp);

    //timers
    hash = addByte(hash, cpu.delayTimer);
    hash = addByte(hash, cpu.soundTimer);

    //keypad
    for (auto k : cpu.keys) hash = (addByte(hash, static_cast<std::uint8_t>(k ? 1 : 0)));
    for (auto kp : cpu.keyPressed) hash = (addByte(hash, static_cast<std::uint8_t>(kp ? 1 : 0)));

    //keywait
    hash = addByte(hash, static_cast<std::uint8_t>(cpu.waitingForKey ? 1 : 0));
    hash = addByte(hash, static_cast<std::uint8_t>(cpu.keyLatched ? 1 : 0));
    hash = addByte(hash, cpu.latchedKey);
    hash = addByte(hash, cpu.keyRegister);

    //drawReady
    hash = addByte(hash, static_cast<std::uint8_t>(cpu.drawReady ? 1 : 0));
    hash = addByte(hash, static_cast<std::uint8_t>(cpu.drawWaiting ? 1 : 0));

    //fault
    hash = addByte(hash, static_cast<std::uint8_t>(cpu.fault));

    //cyclesinframe
    hash = add32(hash,cpu.cyclesInFrame);

    //rng
    hash = add32(hash, cpu.rng.state);

    //display
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            hash = addByte(hash, static_cast<std::uint8_t>(cpu.disp[y][x]));
        }
    }

    //memory
    for (auto m : cpu.memory) hash = addByte(hash, m);

    return hash;
}

mState saveState(const CPU& cpu) {
    mState state;
    state.reserve(STATE_SIZE);

    //registers
    for (auto v : cpu.V) state.push_back(v);
    for (auto s : cpu.stack) append16(state, s);
    append16(state, cpu.I);
    append16(state, cpu.pc);
    state.push_back(cpu.sp);

    //timers
    state.push_back(cpu.delayTimer);
    state.push_back(cpu.soundTimer);

    //keypad
    for (auto k : cpu.keys) state.push_back(k);
    for (auto kp : cpu.keyPressed) state.push_back(kp);

    //key wait
    state.push_back(cpu.waitingForKey);
    state.push_back(cpu.keyLatched);
    state.push_back(cpu.latchedKey);
    state.push_back(cpu.keyRegister);

    //draw
    state.push_back(cpu.drawReady);
    state.push_back(cpu.drawWaiting);

    //fault
    state.push_back(static_cast<std::uint8_t>(cpu.fault));

    //cylcesinframe and rng
    append32(state, cpu.cyclesInFrame);
    append32(state, cpu.rng.state);

    //display
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            state.push_back(cpu.disp[y][x]);
        }
    }

    //memory
    for (auto m : cpu.memory) state.push_back(m);

    assert(state.size() == STATE_SIZE);
    return state;
}

bool loadState(CPU& cpu, const mState& state) {
    if (state.size() != STATE_SIZE) {
        return false;
    }

    std::size_t pos = 0;

    for (auto& v : cpu.V) v = state[pos++];
    for (auto& s : cpu.stack) s = read16(state, pos);

    cpu.I = read16(state, pos);
    cpu.pc = read16(state, pos);
    cpu.sp = state[pos++];

    cpu.delayTimer = state[pos++];
    cpu.soundTimer = state[pos++];

    for (auto& k : cpu.keys) k = state[pos++] != 0;
    for (auto& kp : cpu.keyPressed) kp = state[pos++] != 0;

    cpu.waitingForKey = state[pos++] != 0;
    cpu.keyLatched = state[pos++] != 0;
    cpu.latchedKey = state[pos++];
    cpu.keyRegister = state[pos++];

    cpu.drawReady = state[pos++] != 0;
    cpu.drawWaiting = state[pos++] != 0;

    cpu.fault = static_cast<CPUFault>(state[pos++]);

    cpu.cyclesInFrame = read32(state, pos);
    cpu.rng.state = read32(state, pos);

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            cpu.disp[y][x] = state[pos++];
        }
    }

    for (auto& m : cpu.memory) m = state[pos++];

    cpu.memoryWrites.clear();
    return true;
}

StepRecord compareStates(const mState& before, const mState& after) {
    assert(before.size() == after.size());
    StepRecord record;
    for (std::size_t i = 0; i < before.size(); i++) {
        if (before[i] != after[i]) {
            byteChange val = {static_cast<std::uint16_t>(i), before[i],after[i]};
            record.changes.push_back(val);
        }
    }
    return record;
}

bool recordStep(CPU& cpu, std::uint32_t K, inputSample& sample, History& history, bool* instructionExecutedOut) {

    inputSample inputBefore = sample;
    mState before = saveState(cpu);

    bool instructionExecuted = false;
    bool reachedBoundary = step(cpu, K, sample, &instructionExecuted);
    if (instructionExecutedOut) {
        *instructionExecutedOut = instructionExecuted;
    }
    mState after = saveState(cpu);

    StepRecord record = compareStates(before, after);
    record.instructionExecuted = instructionExecuted;
    if (instructionExecuted) {
        record.memoryWrites = cpu.memoryWrites;
    }
    record.inputBefore = inputBefore;
    record.inputAfter = sample;

    bool inputChanged = inputBefore.held != sample.held || inputBefore.pressed != sample.pressed;

    if (record.changes.empty() && !inputChanged && !instructionExecuted) {
        return reachedBoundary;
    }

    if (history.cursor < history.records.size()) {
        history.records.erase(
            history.records.begin() + history.cursor,
            history.records.end()
        );
    }

    history.records.push_back(std::move(record));
    history.cursor++;

    if (history.records.size() > HISTORY_LIMIT) {
        history.records.erase(history.records.begin());
        history.cursor--;
    }

    return reachedBoundary;
}

bool stepBack(CPU& cpu, inputSample& sample, History& history) {
    if (history.cursor == 0) return false;

    const StepRecord& record = history.records[history.cursor - 1];
    mState state = saveState(cpu);
    for (const auto& change : record.changes) {
        state[change.index] = change.before;
    }

    if (!loadState(cpu, state)) return false;
    sample = record.inputBefore;
    history.cursor--;

    cpu.memoryWrites.clear();
    return true;
}

bool stepForward(CPU& cpu, inputSample& sample, History& history) {
    if (history.cursor >= history.records.size()) return false;

    const StepRecord& record = history.records[history.cursor];
    mState state = saveState(cpu);

    for (const auto& change : record.changes) {
        state[change.index] = change.after;
    }

    if (!loadState(cpu, state)) return false;
    sample = record.inputAfter;
    
    cpu.memoryWrites = record.memoryWrites;
    history.cursor++;
    return true;
}

void boundary(CPU& cpu, inputSample& sample) {
    tickTimers(cpu);
    cpu.drawReady = true;

    for (int i = 0; i < 16; i++) {
        cpu.keys[i] = (sample.held & (1u << i)) != 0;
        cpu.keyPressed[i] = (sample.pressed & (1u << i)) != 0;
    }
    sample.pressed = 0;
    if (cpu.waitingForKey) {
        handleKeyPress(cpu);
    }

    cpu.cyclesInFrame = 0;
}

bool step(CPU& cpu, std::uint32_t K, inputSample& sample, bool* instructionExecuted) {
    if (instructionExecuted) {
        *instructionExecuted = false;
    }

    if (isBlocked(cpu)) {
        boundary(cpu, sample);
        return true;
    }

    bool retire = executeInstruction(cpu);

    if (instructionExecuted) {
        *instructionExecuted = retire;
    }

    if (retire && cpu.fault == CPUFault::None && !cpu.drawWaiting) {
        cpu.cyclesInFrame++;
    }

    if (cpu.cyclesInFrame >= K || isBlocked(cpu)) {
        boundary(cpu, sample);
        return true;
    }

    return false;
}

void runFrame(CPU& cpu, std::uint32_t K, inputSample& sample) {
    while (!step(cpu, K, sample)){}
}

void addBreakpoint(Breakpoints& breakpoints, std::uint16_t address) {
    if (!hasBreakpoint(breakpoints, address)) breakpoints.addresses.push_back(address);
}

void removeBreakpoint(Breakpoints& breakpoints, std::uint16_t address) {
    clearBreakpointCondition(breakpoints, address);

    for (std::size_t i = 0; i < breakpoints.addresses.size(); i++) {
        if (breakpoints.addresses[i] == address) {
            breakpoints.addresses.erase(breakpoints.addresses.begin() + i);
            return;
        }
    }
}

bool hasBreakpoint(const Breakpoints& breakpoints, std::uint16_t address) {
    for (std::uint16_t breakpoint : breakpoints.addresses) {
        if (breakpoint == address) {
            return true;
        }
    }
    return false;
}

void addMemoryWriteBreakpoint(Breakpoints& breakpoints, std::uint16_t address) {
    if (address >= MEMORY_SIZE) return;

    if (!hasMemoryWriteBreakpoint(breakpoints, address)) {
        breakpoints.memoryWriteAddresses.push_back(address);
    }
}

void removeMemoryWriteBreakpoint(Breakpoints& breakpoints, std::uint16_t address) {
    for (std::size_t i = 0; i < breakpoints.memoryWriteAddresses.size(); i++) {
        if (breakpoints.memoryWriteAddresses[i] == address) {
            breakpoints.memoryWriteAddresses.erase(
                breakpoints.memoryWriteAddresses.begin() + i
            );
            return;
        }
    }
}

bool hasMemoryWriteBreakpoint(const Breakpoints& breakpoints, std::uint16_t address) {
    for (std::uint16_t breakpoint : breakpoints.memoryWriteAddresses) {
        if (breakpoint == address) {
            return true;
        }
    }

    return false;
}

bool memoryWriteBreakpointMatches(
    const Breakpoints& breakpoints,
    const CPU& cpu,
    std::uint16_t* hitAddress
) {
    for (std::uint16_t writtenAddress : cpu.memoryWrites) {
        if (hasMemoryWriteBreakpoint(breakpoints, writtenAddress)) {
            if (hitAddress) {
                *hitAddress = writtenAddress;
            }
            return true;
        }
    }

    return false;
}


void setBreakpointCondition(
    Breakpoints& breakpoints,
    std::uint16_t address,
    std::uint8_t registerIndex,
    ConditionOperator operation,
    std::uint16_t value
) {
    if (!hasBreakpoint(breakpoints, address)) {
        addBreakpoint(breakpoints, address);
    }

    clearBreakpointCondition(breakpoints, address);

    BPCondition condition{};
    condition.address = address;
    condition.registerIndex = registerIndex;
    condition.operation = operation;
    condition.value = value;

    breakpoints.conditions.push_back(condition);
}

void clearBreakpointCondition(
    Breakpoints& breakpoints,
    std::uint16_t address
) {
    for (std::size_t i = 0; i < breakpoints.conditions.size(); i++) {
        if (breakpoints.conditions[i].address == address) {
            breakpoints.conditions.erase(
                breakpoints.conditions.begin() + i
            );
            return;
        }
    }
}

bool breakpointMatches(
    const Breakpoints& breakpoints,
    const CPU& cpu,
    std::uint16_t address
) {
    if (!hasBreakpoint(breakpoints, address)) {
        return false;
    }

    for (const auto& condition : breakpoints.conditions) {
        if (condition.address != address) {
            continue;
        }

        std::uint16_t registerValue = 0;

        if (condition.registerIndex < 16) {
            registerValue = cpu.V[condition.registerIndex];
        }
        else {
            switch (condition.registerIndex) {
                case 16: registerValue = cpu.I; break;
                case 17: registerValue = cpu.pc; break;
                case 18: registerValue = cpu.sp; break;
                case 19: registerValue = cpu.delayTimer; break;
                case 20: registerValue = cpu.soundTimer; break;
                default: return false;
            }
        }

        switch (condition.operation) {
            case ConditionOperator::Equal:
                return registerValue == condition.value;
            case ConditionOperator::NotEqual:
                return registerValue != condition.value;
            case ConditionOperator::Less:
                return registerValue < condition.value;
            case ConditionOperator::Greater:
                return registerValue > condition.value;
            case ConditionOperator::LessEqual:
                return registerValue <= condition.value;
            case ConditionOperator::GreaterEqual:
                return registerValue >= condition.value;
        }
    }

    return true;
}

#include "machine.hpp"

#include <cstddef>
#include <cstdint>
#include <iostream>

namespace {

int testsRun = 0;
int testsFailed = 0;

void expect(bool condition, const char* testName) {
    ++testsRun;
    if (condition) {
        return;
    }

    ++testsFailed;
    std::cerr << "FAIL: " << testName << '\n';
}

// Simple instruction sequence that changes V0: +1, +2, +3.
void prepareTestCPU(CPU& cpu) {
    cpu = CPU();
    cpu.pc = PROGRAM_START;

    cpu.memory[PROGRAM_START + 0] = 0x70;
    cpu.memory[PROGRAM_START + 1] = 0x01; // ADD V0, 0x01

    cpu.memory[PROGRAM_START + 2] = 0x70;
    cpu.memory[PROGRAM_START + 3] = 0x02; // ADD V0, 0x02

    cpu.memory[PROGRAM_START + 4] = 0x70;
    cpu.memory[PROGRAM_START + 5] = 0x03; // ADD V0, 0x03
}

// Two-instruction loop for long-running history tests.
void prepareLoopCPU(CPU& cpu) {
    cpu = CPU();
    cpu.pc = PROGRAM_START;

    cpu.memory[PROGRAM_START + 0] = 0x70;
    cpu.memory[PROGRAM_START + 1] = 0x01; // ADD V0, 1

    cpu.memory[PROGRAM_START + 2] = 0x12;
    cpu.memory[PROGRAM_START + 3] = 0x00; // JP PROGRAM_START
}

// In prepareLoopCPU(), odd steps (1, 3, 5, ...) execute ADD V0, 1.
std::uint8_t expectedLoopV0(std::size_t executedSteps) {
    return static_cast<std::uint8_t>(((executedSteps + 1) / 2) & 0xFF);
}

void testStateHashing() {
    CPU a;
    CPU b = a;

    expect(hashState(a) == hashState(b), "Identical states produce equal hashes");

    b.V[0] = 10;
    expect(hashState(a) != hashState(b), "Register change changes hash");

    a.I = 0x0123;
    b = a;
    b.I = 0x0223;
    expect(hashState(a) != hashState(b), "Upper byte of I changes hash");

    a.cyclesInFrame = 0x00000123;
    b = a;
    b.cyclesInFrame = 0x00000223;
    expect(hashState(a) != hashState(b), "cyclesInFrame change changes hash");

    a.rng.state = 0x12345678;
    b = a;
    b.rng.state = 0x22345678;
    expect(hashState(a) != hashState(b), "RNG state change changes hash");

    const mState saved = saveState(a);
    expect(saved.size() == STATE_SIZE, "saveState matches STATE_SIZE");

    const std::uint64_t originalHash = hashState(a);

    a.V[0] = 99;
    a.I = 0xABCD;
    a.pc = 0x456;
    a.delayTimer = 42;
    a.rng.state = 0xDEADBEEF;
    a.memory[0x300] = 0xFF;
    a.disp[5][5] = !a.disp[5][5];

    expect(hashState(a) != originalHash, "Mutated state changes hash");
    expect(loadState(a, saved), "loadState succeeds on valid state");
    expect(hashState(a) == originalHash, "save/load round trip preserves hash");

    mState invalid;
    expect(!loadState(a, invalid), "loadState rejects empty/invalid state");
}

void testCompareStates() {
    CPU cpu;
    const mState before = saveState(cpu);

    cpu.V[0] = 10;
    cpu.I = 0x1234;

    const mState after = saveState(cpu);
    const StepRecord record = compareStates(before, after);

    expect(record.changes.size() == 3, "compareStates records changed bytes (V0 + 2 bytes of I)");
}

void testEmptyHistoryBounds() {
    CPU cpu;
    prepareTestCPU(cpu);
    InputSample sample{};
    History history;

    expect(!stepBack(cpu, sample, history), "stepBack fails on empty history");
    expect(!stepForward(cpu, sample, history), "stepForward fails on empty history");
}

void testRecordAndReverseForward() {
    CPU cpu;
    prepareTestCPU(cpu);

    InputSample sample{};
    History history;

    const std::uint64_t initialHash = hashState(cpu);

    recordStep(cpu, 100, sample, history);
    recordStep(cpu, 100, sample, history);
    recordStep(cpu, 100, sample, history);

    expect(cpu.V[0] == 6, "Recording 3 instructions computes V0 == 6");
    expect(history.records.size() == 3, "History stores 3 records");
    expect(history.cursor == 3, "Cursor is at 3");
    expect(!stepForward(cpu, sample, history), "stepForward fails at end of history");

    const std::uint64_t finalHash = hashState(cpu);

    expect(stepBack(cpu, sample, history), "stepBack 1 succeeds");
    expect(stepBack(cpu, sample, history), "stepBack 2 succeeds");
    expect(stepBack(cpu, sample, history), "stepBack 3 succeeds");
    expect(history.cursor == 0, "Cursor returns to 0");
    expect(hashState(cpu) == initialHash, "Reverse execution restores initial hash");

    expect(stepForward(cpu, sample, history), "stepForward 1 succeeds");
    expect(stepForward(cpu, sample, history), "stepForward 2 succeeds");
    expect(stepForward(cpu, sample, history), "stepForward 3 succeeds");
    expect(history.cursor == 3, "Cursor returns to 3");
    expect(hashState(cpu) == finalHash, "Forward execution restores final hash");
}

void testBranching() {
    CPU cpu;
    prepareTestCPU(cpu);

    InputSample sample{};
    History history;

    recordStep(cpu, 100, sample, history);
    recordStep(cpu, 100, sample, history);
    recordStep(cpu, 100, sample, history);
    expect(cpu.V[0] == 6, "Initial branch V0 == 6");

    expect(stepBack(cpu, sample, history), "Branch stepBack 1");
    expect(stepBack(cpu, sample, history), "Branch stepBack 2");
    expect(cpu.V[0] == 1, "Rewound branch V0 == 1");
    expect(history.cursor == 1, "Rewound branch cursor == 1");

    recordStep(cpu, 100, sample, history);
    expect(history.records.size() == 2, "Old future discarded on branch");
    expect(history.cursor == 2, "Cursor updated after branch");
    expect(cpu.V[0] == 3, "New branch executed");
    expect(!stepForward(cpu, sample, history), "No future record after branch");
}

void testInputRestoration() {
    CPU cpu;
    prepareTestCPU(cpu);

    InputSample sample{};
    History history;

    sample.pressed = (1u << 5);
    const std::uint32_t originalPressed = sample.pressed;

    cpu.waitingForKey = true;
    cpu.keyLatched = false;

    recordStep(cpu, 100, sample, history);
    expect(sample.pressed == 0, "Input consumed during step");
    expect(history.records.size() == 1, "Boundary step recorded");

    expect(stepBack(cpu, sample, history), "stepBack restores input step");
    expect(sample.pressed == originalPressed, "Pending input restored");
    expect(cpu.waitingForKey, "waitingForKey restored");

    expect(stepForward(cpu, sample, history), "stepForward replays input step");
    expect(sample.pressed == 0, "Pending input consumed again");
}

void testBoundedHistory() {
    CPU cpu;
    prepareLoopCPU(cpu);

    InputSample sample{};
    History history;

    for (std::size_t i = 0; i < HISTORY_LIMIT + 1; ++i) {
        recordStep(cpu, 1, sample, history);
    }

    expect(history.records.size() == HISTORY_LIMIT, "History limit enforced");
    expect(history.cursor == HISTORY_LIMIT, "Cursor stays at HISTORY_LIMIT");

    for (std::size_t i = 0; i < HISTORY_LIMIT; ++i) {
        expect(stepBack(cpu, sample, history), "stepBack retained record");
    }

    expect(history.cursor == 0, "Cursor reaches 0 after rewinding all retained records");
    expect(cpu.V[0] == 1, "Oldest evicted instruction cannot be undone");
    expect(!stepBack(cpu, sample, history), "stepBack stops at eviction boundary");
}

void testForwardAfterEviction() {
    CPU cpu;
    prepareLoopCPU(cpu);

    InputSample sample{};
    History history;

    for (std::size_t i = 0; i < HISTORY_LIMIT + 1; ++i) {
        recordStep(cpu, 1, sample, history);
    }

    const std::uint64_t finalHash = hashState(cpu);

    for (int i = 0; i < 7; ++i) {
        expect(stepBack(cpu, sample, history), "stepBack after eviction");
    }
    for (int i = 0; i < 7; ++i) {
        expect(stepForward(cpu, sample, history), "stepForward after eviction");
    }

    expect(hashState(cpu) == finalHash, "Forward replay after eviction restores hash");
    expect(history.cursor == HISTORY_LIMIT, "Cursor restored to HISTORY_LIMIT");
}

void testExecutionAfterEviction() {
    CPU cpu;
    prepareLoopCPU(cpu);

    InputSample sample{};
    History history;

    const std::size_t steps = HISTORY_LIMIT + 1;
    for (std::size_t i = 0; i < steps; ++i) {
        recordStep(cpu, 1, sample, history);
    }

    const std::uint8_t vAtEnd = expectedLoopV0(steps);
    const std::uint8_t vBeforeLast = expectedLoopV0(steps - 1);

    expect(cpu.V[0] == vAtEnd, "Loop V0 matches expected value after eviction");
    expect(stepBack(cpu, sample, history), "stepBack after eviction");
    expect(cpu.V[0] == vBeforeLast, "Loop V0 decrements after undoing ADD");

    recordStep(cpu, 1, sample, history);
    expect(cpu.V[0] == vAtEnd, "Re-executing ADD after eviction restores V0");
    expect(history.records.size() == HISTORY_LIMIT, "History size remains bounded");
    expect(history.cursor == HISTORY_LIMIT, "Cursor remains at HISTORY_LIMIT");
    expect(!stepForward(cpu, sample, history), "No future after re-execution");
}

void testBranchAfterEviction() {
    CPU cpu;
    prepareLoopCPU(cpu);

    InputSample sample{};
    History history;

    const std::size_t steps = HISTORY_LIMIT + 5;
    for (std::size_t i = 0; i < steps; ++i) {
        recordStep(cpu, 1, sample, history);
    }

    expect(history.records.size() == HISTORY_LIMIT, "History bounded at +5 steps");
    expect(cpu.V[0] == expectedLoopV0(steps), "V0 matches at +5 steps");

    for (int i = 0; i < 3; ++i) {
        expect(stepBack(cpu, sample, history), "stepBack 3 records after eviction");
    }

    expect(history.cursor == HISTORY_LIMIT - 3, "Cursor at HISTORY_LIMIT - 3");
    expect(cpu.V[0] == expectedLoopV0(steps - 3), "V0 matches after 3 rewinds");

    recordStep(cpu, 1, sample, history);
    expect(cpu.V[0] == expectedLoopV0(steps - 2), "V0 matches after branching");
    expect(history.records.size() == HISTORY_LIMIT - 2, "Future truncated after eviction branch");
    expect(history.cursor == HISTORY_LIMIT - 2, "Cursor updated after eviction branch");
    expect(!stepForward(cpu, sample, history), "No future after eviction branch");

    const std::uint64_t branchHash = hashState(cpu);
    expect(stepBack(cpu, sample, history), "stepBack on eviction branch");
    expect(cpu.V[0] == expectedLoopV0(steps - 3), "V0 restored on eviction branch rewind");
    expect(stepForward(cpu, sample, history), "stepForward on eviction branch");
    expect(hashState(cpu) == branchHash, "Branch hash restored on replay");
}

} // namespace

int main() {
    testStateHashing();
    testCompareStates();
    testEmptyHistoryBounds();
    testRecordAndReverseForward();
    testBranching();
    testInputRestoration();
    testBoundedHistory();
    testForwardAfterEviction();
    testExecutionAfterEviction();
    testBranchAfterEviction();

    if (testsFailed == 0) {
        std::cout << "All " << testsRun << " state and history tests passed.\n";
        return 0;
    }

    std::cerr << testsFailed << " of " << testsRun << " state and history tests failed.\n";
    return 1;
}

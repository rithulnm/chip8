#include "machine.hpp"
#include <cassert>
#include <iostream>

namespace {
    void testStateHashing() {
        CPU a;
        CPU b = a;

        // Test 1: Identical states
        assert(hashState(a) == hashState(b));
        std::cout << "Test 1 passed: identical states\n";

        // Test 2: Register change
        b.V[0] = 10;
        assert(hashState(a) != hashState(b));
        std::cout << "Test 2 passed: register change\n";

        // Test 3: Upper byte of I
        a.I = 0x0123;
        b = a;
        b.I = 0x0223;
        assert(hashState(a) != hashState(b));
        std::cout << "Test 3 passed: upper byte of I\n";

        // Test 4: Upper bytes of cyclesInFrame
        a.cyclesInFrame = 0x00000123;
        b = a;
        b.cyclesInFrame = 0x00000223;
        assert(hashState(a) != hashState(b));
        std::cout << "Test 4 passed: cyclesInFrame\n";

        // Test 5: RNG state
        a.rng.state = 0x12345678;
        b = a;
        b.rng.state = 0x22345678;
        assert(hashState(a) != hashState(b));
        std::cout << "Test 5 passed: RNG state\n";

        // Test 6: Save/load round trip
        mState saved = saveState(a);
        std::uint64_t originalHash = hashState(a);

        a.V[0] = 99;
        a.I = 0xABCD;
        a.pc = 0x456;
        a.delayTimer = 42;
        a.rng.state = 0xDEADBEEF;
        a.memory[0x300] = 0xFF;
        a.disp[5][5] = !a.disp[5][5];

        assert(hashState(a) != originalHash);
        assert(loadState(a, saved));
        assert(hashState(a) == originalHash);

        std::cout << "Test 6 passed: save/load round trip\n";

        // Test 7: Invalid state size
        mState invalid;
        assert(!loadState(a, invalid));

        std::cout << "Test 7 passed: invalid state size\n";
    }

    // Use a simple instruction sequence that changes V0.
    void prepareTestCPU(CPU& cpu) {
        cpu = CPU();
        cpu.pc = PROGRAM_START;

        // 7001: ADD V0, 0x01
        cpu.memory[PROGRAM_START] = 0x70;
        cpu.memory[PROGRAM_START + 1] = 0x01;

        // 7002: ADD V0, 0x02
        cpu.memory[PROGRAM_START + 2] = 0x70;
        cpu.memory[PROGRAM_START + 3] = 0x02;

        // 7003: ADD V0, 0x03
        cpu.memory[PROGRAM_START + 4] = 0x70;
        cpu.memory[PROGRAM_START + 5] = 0x03;
    }

    // Prepare a two-instruction loop for long-running history tests.
    void prepareLoopCPU(CPU& cpu) {
        cpu = CPU();
        cpu.pc = PROGRAM_START;

        // 7001: ADD V0, 1
        cpu.memory[PROGRAM_START] = 0x70;
        cpu.memory[PROGRAM_START + 1] = 0x01;

        // 1200: JP PROGRAM_START
        cpu.memory[PROGRAM_START + 2] = 0x12;
        cpu.memory[PROGRAM_START + 3] = 0x00;
    }

    void testCompareStates() {
        CPU cpu;
        mState before = saveState(cpu);

        cpu.V[0] = 10;
        cpu.I = 0x1234;

        mState after = saveState(cpu);
        StepRecord record = compareStates(before, after);

        assert(record.changes.size() == 3);
        std::cout << "Test 8 passed: state comparison\n";
    }

    void testRecordAndReverseForward() {
        CPU cpu;
        prepareTestCPU(cpu);

        inputSample sample{};
        History history;

        std::uint64_t initialHash = hashState(cpu);

        // Record three instructions.
        recordStep(cpu, 100, sample, history);
        recordStep(cpu, 100, sample, history);
        recordStep(cpu, 100, sample, history);

        assert(cpu.V[0] == 6);
        assert(history.records.size() == 3);
        assert(history.cursor == 3);

        std::uint64_t finalHash = hashState(cpu);
        std::cout << "Test 9 passed: instruction recording\n";

        // Reverse all three instructions.
        assert(stepBack(cpu, sample, history));
        assert(stepBack(cpu, sample, history));
        assert(stepBack(cpu, sample, history));

        assert(history.cursor == 0);
        assert(hashState(cpu) == initialHash);
        std::cout << "Test 10 passed: reverse execution\n";

        // Replay the recorded history.
        assert(stepForward(cpu, sample, history));
        assert(stepForward(cpu, sample, history));
        assert(stepForward(cpu, sample, history));

        assert(history.cursor == 3);
        assert(hashState(cpu) == finalHash);
        std::cout << "Test 11 passed: forward execution\n";
    }

    void testBranching() {
        CPU cpu;
        prepareTestCPU(cpu);

        inputSample sample{};
        History history;

        recordStep(cpu, 100, sample, history);
        recordStep(cpu, 100, sample, history);
        recordStep(cpu, 100, sample, history);

        assert(cpu.V[0] == 6);

        // Reverse twice.
        assert(stepBack(cpu, sample, history));
        assert(stepBack(cpu, sample, history));

        assert(cpu.V[0] == 1);
        assert(history.cursor == 1);

        // Execute a new instruction.
        recordStep(cpu, 100, sample, history);

        // The old future should have been discarded.
        assert(history.records.size() == 2);
        assert(history.cursor == 2);
        assert(cpu.V[0] == 3);

        // No further future record exists.
        assert(!stepForward(cpu, sample, history));
        std::cout << "Test 12 passed: history branching\n";
    }

    void testInputRestoration() {
        CPU cpu;
        prepareTestCPU(cpu);

        inputSample sample{};
        History history;

        // Pending press for CHIP-8 key 5.
        sample.pressed = (1u << 5);
        std::uint32_t originalPressed = sample.pressed;

        // Force a boundary-only step.
        cpu.waitingForKey = true;
        cpu.keyLatched = false;

        recordStep(cpu, 100, sample, history);

        assert(sample.pressed == 0);
        assert(history.records.size() == 1);

        // Reverse should restore the pending input.
        assert(stepBack(cpu, sample, history));
        assert(sample.pressed == originalPressed);
        assert(cpu.waitingForKey);

        // Forward should consume the input again.
        assert(stepForward(cpu, sample, history));
        assert(sample.pressed == 0);

        std::cout << "Test 13 passed: input restoration\n";
    }

    void testBoundedHistory() {
        CPU cpu;
        prepareLoopCPU(cpu);

        inputSample sample{};
        History history;

        // Generate one more record than the history limit.
        for (std::size_t i = 0; i < HISTORY_LIMIT + 1; i++) {
            recordStep(cpu, 1, sample, history);
        }

        assert(history.records.size() == HISTORY_LIMIT);
        assert(history.cursor == HISTORY_LIMIT);
        std::cout << "Test 14 passed: history limit enforced\n";

        // Reverse every retained record.
        for (std::size_t i = 0; i < HISTORY_LIMIT; i++) {
            assert(stepBack(cpu, sample, history));
        }

        assert(history.cursor == 0);

        // The first instruction was discarded, so we can only
        // rewind to the state immediately after that instruction.
        assert(cpu.V[0] == 1);
        assert(!stepBack(cpu, sample, history));

        std::cout << "Test 15 passed: oldest history discarded correctly\n";
    }

    void testForwardAfterEviction() {
        CPU cpu;
        prepareLoopCPU(cpu);

        inputSample sample{};
        History history;

        for (std::size_t i = 0; i < HISTORY_LIMIT + 1; i++) {
            recordStep(cpu, 1, sample, history);
        }

        assert(history.records.size() == HISTORY_LIMIT);
        const std::uint64_t finalHash = hashState(cpu);

        // Reverse the last seven records.
        for (int i = 0; i < 7; i++) {
            assert(stepBack(cpu, sample, history));
        }

        // Replay those seven records.
        for (int i = 0; i < 7; i++) {
            assert(stepForward(cpu, sample, history));
        }

        assert(hashState(cpu) == finalHash);
        assert(history.cursor == HISTORY_LIMIT);

        std::cout << "Test 16 passed: forward replay after eviction\n";
    }

    void testExecutionAfterEviction() {
        CPU cpu;
        prepareLoopCPU(cpu);

        inputSample sample{};
        History history;

        for (std::size_t i = 0; i < HISTORY_LIMIT + 1; i++) {
            recordStep(cpu, 1, sample, history);
        }

        assert(history.records.size() == HISTORY_LIMIT);

        // The loop contains one ADD for every two instructions.
        // After HISTORY_LIMIT + 1 (10,001) instructions, V0 is 137
        // because CHIP-8 registers wrap modulo 256. Reversing the
        // last instruction removes one increment.
        assert(cpu.V[0] == 137);
        assert(stepBack(cpu, sample, history));
        assert(cpu.V[0] == 136);

        // Execute a new instruction from the rewound state.
        recordStep(cpu, 1, sample, history);

        assert(cpu.V[0] == 137);
        assert(history.records.size() == HISTORY_LIMIT);
        assert(history.cursor == HISTORY_LIMIT);
        assert(!stepForward(cpu, sample, history));

        std::cout << "Test 17 passed: execution after eviction\n";
    }

    void testBranchAfterEviction() {
        CPU cpu;
        prepareLoopCPU(cpu);

        inputSample sample{};
        History history;

        for (std::size_t i = 0; i < HISTORY_LIMIT + 5; i++) {
            recordStep(cpu, 1, sample, history);
        }

        assert(history.records.size() == HISTORY_LIMIT);
        assert(cpu.V[0] == 139);

        // Reverse the latest three records: ADD, JP, ADD.
        for (int i = 0; i < 3; i++) {
            assert(stepBack(cpu, sample, history));
        }

        assert(history.cursor == HISTORY_LIMIT - 3);
        assert(cpu.V[0] == 137);

        // Execute a new instruction from this earlier point.
        recordStep(cpu, 1, sample, history);

        assert(cpu.V[0] == 138);

        // Three future records were removed and one new record added.
        assert(history.records.size() == HISTORY_LIMIT - 2);
        assert(history.cursor == HISTORY_LIMIT - 2);
        assert(!stepForward(cpu, sample, history));

        // The new branch must still support reverse and replay.
        const std::uint64_t branchHash = hashState(cpu);

        assert(stepBack(cpu, sample, history));
        assert(cpu.V[0] == 137);

        assert(stepForward(cpu, sample, history));
        assert(hashState(cpu) == branchHash);

        std::cout << "Test 18 passed: branching after eviction\n";
    }
}

int main() {
    testStateHashing();
    testCompareStates();
    testRecordAndReverseForward();
    testBranching();
    testInputRestoration();
    testBoundedHistory();
    testForwardAfterEviction();
    testExecutionAfterEviction();
    testBranchAfterEviction();

    std::cout << "\nAll state and history tests passed!\n";
}

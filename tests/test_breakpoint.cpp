#include "machine.hpp"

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

void runAddTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    expect(hasBreakpoint(breakpoints, 0x220), "Add a breakpoint");
    expect(breakpoints.addresses.size() == 1, "Adding a breakpoint increases the size");

    addBreakpoint(breakpoints, 0x240);
    expect(hasBreakpoint(breakpoints, 0x240), "Add a second breakpoint");
    expect(breakpoints.addresses.size() == 2, "Two different breakpoints are stored");
}

void runDuplicateTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x220);
    expect(breakpoints.addresses.size() == 1, "Duplicate breakpoint is not added");
    expect(hasBreakpoint(breakpoints, 0x220), "Original breakpoint still exists after duplicate addition");
}

void runHasBreakpointTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x240);
    addBreakpoint(breakpoints, 0x280);

    expect(hasBreakpoint(breakpoints, 0x220), "Find first breakpoint");
    expect(hasBreakpoint(breakpoints, 0x240), "Find middle breakpoint");
    expect(hasBreakpoint(breakpoints, 0x280), "Find last breakpoint");
    expect(!hasBreakpoint(breakpoints, 0x260), "Address without breakpoint returns false");
    expect(!hasBreakpoint(breakpoints, 0x000), "Address zero returns false when not stored");
}

void runEmptyTests() {
    Breakpoints breakpoints;

    expect(breakpoints.addresses.empty(), "Breakpoint list starts empty");
    expect(!hasBreakpoint(breakpoints, 0x220), "Empty breakpoint list returns false");

    removeBreakpoint(breakpoints, 0x220);
    expect(breakpoints.addresses.empty(), "Removing from an empty list changes nothing");
}

void runRemoveTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x240);
    addBreakpoint(breakpoints, 0x280);

    removeBreakpoint(breakpoints, 0x240);
    expect(!hasBreakpoint(breakpoints, 0x240), "Remove a breakpoint");
    expect(breakpoints.addresses.size() == 2, "Removing a breakpoint decreases the size");
    expect(hasBreakpoint(breakpoints, 0x220), "Removing a breakpoint preserves earlier entries");
    expect(hasBreakpoint(breakpoints, 0x280), "Removing a breakpoint preserves later entries");
}

void runRemoveEdgeTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    removeBreakpoint(breakpoints, 0x999);
    expect(breakpoints.addresses.size() == 1, "Removing a nonexistent breakpoint changes nothing");

    removeBreakpoint(breakpoints, 0x220);
    expect(breakpoints.addresses.empty(), "Removing the only breakpoint leaves an empty list");

    removeBreakpoint(breakpoints, 0x220);
    expect(breakpoints.addresses.empty(), "Removing an already removed breakpoint is safe");
}

void runMultipleRemoveTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x240);
    addBreakpoint(breakpoints, 0x280);

    removeBreakpoint(breakpoints, 0x220);
    removeBreakpoint(breakpoints, 0x280);
    expect(breakpoints.addresses.size() == 1, "Multiple removals leave the correct number of breakpoints");
    expect(hasBreakpoint(breakpoints, 0x240), "Multiple removals preserve the remaining breakpoint");
}

void runReAddTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    removeBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x220);
    expect(breakpoints.addresses.size() == 1, "Re-adding a removed breakpoint works");
    expect(hasBreakpoint(breakpoints, 0x220), "Re-added breakpoint can be found");
}

void runUnconditionalMatchTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    addBreakpoint(breakpoints, 0x220);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Unconditional breakpoint matches");
    expect(!breakpointMatches(breakpoints, cpu, 0x240), "Unconditional breakpoint does not match another address");
}

void runComparisonTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    cpu.V[0] = 10;

    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Equal, 10);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Equal condition matches");
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Equal, 11);
    expect(!breakpointMatches(breakpoints, cpu, 0x220), "Equal condition rejects mismatch");

    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::NotEqual, 9);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "NotEqual condition matches");
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::NotEqual, 10);
    expect(!breakpointMatches(breakpoints, cpu, 0x220), "NotEqual condition rejects equal");

    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Less, 11);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Less condition matches");
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Less, 10);
    expect(!breakpointMatches(breakpoints, cpu, 0x220), "Less condition rejects equal");

    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Greater, 9);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Greater condition matches");
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Greater, 10);
    expect(!breakpointMatches(breakpoints, cpu, 0x220), "Greater condition rejects equal");

    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::LessEqual, 10);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "LessEqual condition matches boundary");
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::LessEqual, 9);
    expect(!breakpointMatches(breakpoints, cpu, 0x220), "LessEqual condition rejects greater");

    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::GreaterEqual, 10);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "GreaterEqual condition matches boundary");
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::GreaterEqual, 11);
    expect(!breakpointMatches(breakpoints, cpu, 0x220), "GreaterEqual condition rejects less");
}

void runRegisterConditionTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    cpu.V[15] = 42;
    setBreakpointCondition(breakpoints, 0x220, 15, ConditionOperator::Equal, 42);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Condition reads VF");

    cpu.I = 0x345;
    setBreakpointCondition(breakpoints, 0x220, 16, ConditionOperator::Equal, 0x345);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Condition reads I");

    cpu.pc = 0x220;
    setBreakpointCondition(breakpoints, 0x220, 17, ConditionOperator::Equal, 0x220);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Condition reads PC");

    cpu.sp = 3;
    setBreakpointCondition(breakpoints, 0x220, 18, ConditionOperator::Equal, 3);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Condition reads SP");

    cpu.delayTimer = 20;
    setBreakpointCondition(breakpoints, 0x220, 19, ConditionOperator::Equal, 20);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Condition reads delay timer");

    cpu.soundTimer = 30;
    setBreakpointCondition(breakpoints, 0x220, 20, ConditionOperator::Equal, 30);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Condition reads sound timer");
}

void runConditionManagementTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    cpu.V[0] = 10;
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Equal, 5);
    expect(!breakpointMatches(breakpoints, cpu, 0x220), "Condition is initially false");
    expect(!breakpointMatches(breakpoints, cpu, 0x240), "Condition does not match a different address");

    // Overwriting an existing condition replaces the previous one.
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Equal, 10);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Overwriting condition replaces previous rule");

    clearBreakpointCondition(breakpoints, 0x220);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Clearing condition restores unconditional breakpoint");
    expect(!breakpointMatches(breakpoints, cpu, 0x240), "Cleared condition does not affect other addresses");
}

void runRemoveConditionTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    cpu.V[0] = 10;
    setBreakpointCondition(breakpoints, 0x220, 0, ConditionOperator::Equal, 5);

    removeBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x220);
    expect(breakpointMatches(breakpoints, cpu, 0x220), "Removing and re-adding breakpoint clears its old condition");
}

// Memory-write breakpoint tests

void runMemoryWriteAddTests() {
    Breakpoints breakpoints;

    addMemoryWriteBreakpoint(breakpoints, 0x300);
    expect(hasMemoryWriteBreakpoint(breakpoints, 0x300), "Add memory-write breakpoint");
    expect(breakpoints.memoryWriteAddresses.size() == 1, "Adding memory-write breakpoint increases size");

    addMemoryWriteBreakpoint(breakpoints, 0x320);
    expect(hasMemoryWriteBreakpoint(breakpoints, 0x320), "Add second memory-write breakpoint");
    expect(breakpoints.memoryWriteAddresses.size() == 2, "Two memory-write breakpoints are stored");
}

void runMemoryWriteDuplicateTests() {
    Breakpoints breakpoints;

    addMemoryWriteBreakpoint(breakpoints, 0x300);
    addMemoryWriteBreakpoint(breakpoints, 0x300);
    expect(breakpoints.memoryWriteAddresses.size() == 1, "Duplicate memory-write breakpoint is not added");
    expect(hasMemoryWriteBreakpoint(breakpoints, 0x300), "Original memory-write breakpoint remains");
}

void runMemoryWriteAddressBoundTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    constexpr std::uint16_t lastValid = MEMORY_SIZE - 1;
    addMemoryWriteBreakpoint(breakpoints, lastValid);
    expect(hasMemoryWriteBreakpoint(breakpoints, lastValid), "Address at MEMORY_SIZE - 1 is accepted");

    cpu.memoryWrites = {lastValid};
    expect(memoryWriteBreakpointMatches(breakpoints, cpu), "Last valid memory address triggers breakpoint");

    Breakpoints invalid;
    addMemoryWriteBreakpoint(invalid, MEMORY_SIZE);
    expect(invalid.memoryWriteAddresses.empty(), "Address at MEMORY_SIZE is rejected");

    addMemoryWriteBreakpoint(invalid, MEMORY_SIZE + 1);
    expect(invalid.memoryWriteAddresses.empty(), "Address beyond memory is rejected");
}

void runMemoryWriteRemoveTests() {
    Breakpoints breakpoints;

    addMemoryWriteBreakpoint(breakpoints, 0x300);
    addMemoryWriteBreakpoint(breakpoints, 0x320);

    removeMemoryWriteBreakpoint(breakpoints, 0x300);
    expect(!hasMemoryWriteBreakpoint(breakpoints, 0x300), "Remove memory-write breakpoint");
    expect(hasMemoryWriteBreakpoint(breakpoints, 0x320), "Removing one preserves other memory-write breakpoints");
    expect(breakpoints.memoryWriteAddresses.size() == 1, "Removing memory-write breakpoint decreases size");

    removeMemoryWriteBreakpoint(breakpoints, 0x999);
    expect(breakpoints.memoryWriteAddresses.size() == 1, "Removing nonexistent memory-write breakpoint changes nothing");

    addMemoryWriteBreakpoint(breakpoints, 0x300);
    expect(hasMemoryWriteBreakpoint(breakpoints, 0x300), "Re-adding removed memory-write breakpoint works");
}

void runMemoryWriteMatchTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    addMemoryWriteBreakpoint(breakpoints, 0x300);
    expect(!memoryWriteBreakpointMatches(breakpoints, cpu), "No write events do not trigger memory-write breakpoint");

    cpu.memoryWrites = {0x301, 0x302};
    expect(!memoryWriteBreakpointMatches(breakpoints, cpu), "Writes to unwatched addresses do not trigger breakpoint");

    cpu.memoryWrites = {0x301, 0x300, 0x302};
    std::uint16_t hitAddress = 0;
    expect(memoryWriteBreakpointMatches(breakpoints, cpu, &hitAddress), "Write to watched address triggers breakpoint");
    expect(hitAddress == 0x300, "Memory-write breakpoint returns the matching address");
}

void runMemoryWriteSameValueTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    addMemoryWriteBreakpoint(breakpoints, 0x300);
    cpu.memory[0x300] = 0x42;
    cpu.memoryWrites.push_back(0x300);
    expect(memoryWriteBreakpointMatches(breakpoints, cpu), "Same-value write still triggers memory-write breakpoint");
}

void runMemoryWriteMultipleMatchTests() {
    Breakpoints breakpoints;
    CPU cpu{};

    addMemoryWriteBreakpoint(breakpoints, 0x302);
    addMemoryWriteBreakpoint(breakpoints, 0x304);
    cpu.memoryWrites = {0x301, 0x302, 0x304};

    std::uint16_t hitAddress = 0;
    expect(memoryWriteBreakpointMatches(breakpoints, cpu, &hitAddress), "Multiple watched writes trigger breakpoint");
    expect(hitAddress == 0x302, "First matching write address is returned");
}

} // namespace

int main() {
    runAddTests();
    runDuplicateTests();
    runHasBreakpointTests();
    runEmptyTests();
    runRemoveTests();
    runRemoveEdgeTests();
    runMultipleRemoveTests();
    runReAddTests();
    runUnconditionalMatchTests();
    runComparisonTests();
    runRegisterConditionTests();
    runConditionManagementTests();
    runRemoveConditionTests();

    runMemoryWriteAddTests();
    runMemoryWriteDuplicateTests();
    runMemoryWriteAddressBoundTests();
    runMemoryWriteRemoveTests();
    runMemoryWriteMatchTests();
    runMemoryWriteSameValueTests();
    runMemoryWriteMultipleMatchTests();

    if (testsFailed == 0) {
        std::cout << "All " << testsRun << " breakpoint tests passed.\n";
        return 0;
    }

    std::cerr << testsFailed << " of " << testsRun << " breakpoint tests failed.\n";
    return 1;
}

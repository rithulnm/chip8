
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

    expect(
        hasBreakpoint(breakpoints, 0x220),
        "Add a breakpoint"
    );

    expect(
        breakpoints.addresses.size() == 1,
        "Adding a breakpoint increases the size"
    );

    addBreakpoint(breakpoints, 0x240);

    expect(
        hasBreakpoint(breakpoints, 0x240),
        "Add a second breakpoint"
    );

    expect(
        breakpoints.addresses.size() == 2,
        "Two different breakpoints are stored"
    );
}

void runDuplicateTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x220);

    expect(
        breakpoints.addresses.size() == 1,
        "Duplicate breakpoint is not added"
    );

    expect(
        hasBreakpoint(breakpoints, 0x220),
        "Original breakpoint still exists after duplicate addition"
    );
}

void runHasBreakpointTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x240);
    addBreakpoint(breakpoints, 0x280);

    expect(
        hasBreakpoint(breakpoints, 0x220),
        "Find first breakpoint"
    );

    expect(
        hasBreakpoint(breakpoints, 0x240),
        "Find middle breakpoint"
    );

    expect(
        hasBreakpoint(breakpoints, 0x280),
        "Find last breakpoint"
    );

    expect(
        !hasBreakpoint(breakpoints, 0x260),
        "Address without breakpoint returns false"
    );

    expect(
        !hasBreakpoint(breakpoints, 0x000),
        "Address zero returns false when not stored"
    );
}

void runEmptyTests() {
    Breakpoints breakpoints;

    expect(
        breakpoints.addresses.empty(),
        "Breakpoint list starts empty"
    );

    expect(
        !hasBreakpoint(breakpoints, 0x220),
        "Empty breakpoint list returns false"
    );

    removeBreakpoint(breakpoints, 0x220);

    expect(
        breakpoints.addresses.empty(),
        "Removing from an empty list changes nothing"
    );
}

void runRemoveTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x240);
    addBreakpoint(breakpoints, 0x280);

    removeBreakpoint(breakpoints, 0x240);

    expect(
        !hasBreakpoint(breakpoints, 0x240),
        "Remove a breakpoint"
    );

    expect(
        breakpoints.addresses.size() == 2,
        "Removing a breakpoint decreases the size"
    );

    expect(
        hasBreakpoint(breakpoints, 0x220),
        "Removing a breakpoint preserves earlier entries"
    );

    expect(
        hasBreakpoint(breakpoints, 0x280),
        "Removing a breakpoint preserves later entries"
    );
}

void runRemoveEdgeTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);

    removeBreakpoint(breakpoints, 0x999);

    expect(
        breakpoints.addresses.size() == 1,
        "Removing a nonexistent breakpoint changes nothing"
    );

    removeBreakpoint(breakpoints, 0x220);

    expect(
        breakpoints.addresses.empty(),
        "Removing the only breakpoint leaves an empty list"
    );

    removeBreakpoint(breakpoints, 0x220);

    expect(
        breakpoints.addresses.empty(),
        "Removing an already removed breakpoint is safe"
    );
}

void runMultipleRemoveTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x240);
    addBreakpoint(breakpoints, 0x280);

    removeBreakpoint(breakpoints, 0x220);
    removeBreakpoint(breakpoints, 0x280);

    expect(
        breakpoints.addresses.size() == 1,
        "Multiple removals leave the correct number of breakpoints"
    );

    expect(
        hasBreakpoint(breakpoints, 0x240),
        "Multiple removals preserve the remaining breakpoint"
    );
}

void runReAddTests() {
    Breakpoints breakpoints;

    addBreakpoint(breakpoints, 0x220);
    removeBreakpoint(breakpoints, 0x220);
    addBreakpoint(breakpoints, 0x220);

    expect(
        breakpoints.addresses.size() == 1,
        "Re-adding a removed breakpoint works"
    );

    expect(
        hasBreakpoint(breakpoints, 0x220),
        "Re-added breakpoint can be found"
    );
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

    if (testsFailed == 0) {
        std::cout << "All " << testsRun << " breakpoint tests passed.\n";
        return 0;
    }

    std::cerr << testsFailed << " of " << testsRun
              << " breakpoint tests failed.\n";

    return 1;
}

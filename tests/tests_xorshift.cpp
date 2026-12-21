#include "xorshift.hpp"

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

void runSameSeedTests() {
    constexpr std::uint32_t seed = 12345;
    Xorshift32 rng1(seed);
    Xorshift32 rng2(seed);

    expect(rng1.next() == rng2.next(), "Same seed: first number matches");
    expect(rng1.next() == rng2.next(), "Same seed: second number matches");
    expect(rng1.next() == rng2.next(), "Same seed: third number matches");
}

void runDifferentSeedTests() {
    Xorshift32 rng1(12345);
    Xorshift32 rng2(54321);

    expect(rng1.next() != rng2.next(), "Different seeds produce different first outputs");
}

void runResetTests() {
    Xorshift32 rng(12345);
    const std::uint32_t first = rng.next();
    const std::uint32_t second = rng.next();
    const std::uint32_t third = rng.next();

    rng.reset(12345);
    expect(rng.next() == first, "Reset reproduces first number");
    expect(rng.next() == second, "Reset reproduces second number");
    expect(rng.next() == third, "Reset reproduces third number");
}

void runZeroSeedTests() {
    Xorshift32 rng(0);
    expect(rng.state == Xorshift32::FALLBACK_SEED, "Zero seed uses fallback");

    const std::uint32_t number = rng.next();
    expect(number != 0, "Zero seed generates nonzero number");
    expect(rng.state == number, "State matches generated number after zero seed");

    Xorshift32 resetRng(12345);
    resetRng.reset(0);
    expect(resetRng.state == Xorshift32::FALLBACK_SEED, "Reset with zero uses fallback");
}

void runStateAdvancementTests() {
    Xorshift32 rng(12345);
    const std::uint32_t oldState = rng.state;
    const std::uint32_t number = rng.next();

    expect(rng.state != oldState, "State changes after next()");
    expect(number == rng.state, "Generated number equals new state");
}

void runNextByteTests() {
    Xorshift32 rng1(12345);
    Xorshift32 rng2(12345);

    bool allMatch = true;
    for (int i = 0; i < 16; ++i) {
        const std::uint8_t byte = rng1.nextByte();
        const std::uint8_t expected = static_cast<std::uint8_t>(rng2.next() >> 24);
        if (byte != expected) {
            allMatch = false;
            break;
        }
    }
    expect(allMatch, "nextByte returns upper 8 bits consistently across calls");
}

void runNeverZeroTests() {
    Xorshift32 rng(12345);
    bool stayedNonZero = true;
    for (int i = 0; i < 1000; ++i) {
        if (rng.next() == 0) {
            stayedNonZero = false;
            break;
        }
    }
    expect(stayedNonZero, "Xorshift32 never produces zero over 1000 steps");
}

} // namespace

int main() {
    runSameSeedTests();
    runDifferentSeedTests();
    runResetTests();
    runZeroSeedTests();
    runStateAdvancementTests();
    runNextByteTests();
    runNeverZeroTests();

    if (testsFailed == 0) {
        std::cout << "All " << testsRun << " xorshift tests passed.\n";
        return 0;
    }

    std::cerr << testsFailed << " of " << testsRun << " xorshift tests failed.\n";
    return 1;
}

#include "xorshift.hpp"
#include <iostream>

static int failures = 0;

static void check(const char* name, bool passed) {
    if (passed) {
        std::cout << "PASS: " << name << '\n';
    }
    else {
        std::cout << "FAIL: " << name << '\n';
        failures++;
    }
}

int main() {

    std::cout << "Same Seed\n" ;
    {
        uint32_t seed = 12345;

        Xorshift32 rng1 (seed);
        Xorshift32 rng2(seed);

        check("First number matches", rng1.next() == rng2.next());
        check("Second number matches", rng1.next() == rng2.next());
        check("Third number matches", rng1.next() == rng2.next());

    }
    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "Reset\n" ;
    {
        Xorshift32 rng(12345);
        std::uint32_t first = rng.next();
        rng.next();
        rng.next();

        rng.reset(12345);

        check("Reset reproduces first number", rng.next() == first);
    }
    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "Zero Seed\n";
    {
        Xorshift32 rng(0);

        check("Zero seed uses fallback", rng.state == Xorshift32::FALLBACK_SEED);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "State Advancement\n";
    {
        Xorshift32 rng(12345);

        std::uint32_t oldState = rng.state;
        std::uint32_t number = rng.next();

        check("State changes after next()", rng.state != oldState);
        check("Generated number equals new state", number == rng.state); 
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "Zero Seed Generation\n";
    {
        Xorshift32 rng(0);

        std::uint32_t number = rng.next();

        check("Zero seed generates nonzero number", number != 0);
        check("State matches generated number", rng.state == number);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "Zero Reset\n";
    {
        Xorshift32 rng(12345);

        rng.reset(0);

        check("Reset with zero uses fallback",
            rng.state == Xorshift32::FALLBACK_SEED);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "Next Byte\n";
    {
        Xorshift32 rng1(12345);
        Xorshift32 rng2(12345);

        std::uint8_t byte = rng1.nextByte();
        std::uint8_t expected =
            static_cast<std::uint8_t>(rng2.next() >> 24);

        check("nextByte returns upper 8 bits", byte == expected);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    
    std::cout << "\n" << failures << " test(s) failed.\n";
    return failures != 0;
}
#include "disassembler.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct DisassemblyTest {
    std::uint16_t opcode;
    const char* name;
    const char* expected;
};

int testsRun = 0;
int testsFailed = 0;

Quirks makeBaseQuirks() {
    Quirks quirks{};

    // Set every quirk explicitly so these tests do not depend on defaults.
    quirks.shiftUsesVY = false;
    quirks.loadStoreIncrementsI = false;
    quirks.clipSprites = true;
    quirks.jumpUsesVX = true;
    quirks.logicResetsVF = false;
    quirks.displayWait = false;

    return quirks;
}

void expectDisassembly(
    const char* testName,
    std::uint16_t opcode,
    const std::string& expected,
    const Quirks& quirks
) {
    ++testsRun;

    const std::string actual = disassemble(opcode, quirks);

    if (actual == expected) {
        return;
    }

    ++testsFailed;
    std::cerr << "FAIL: " << testName
              << " (opcode 0x"
              << std::uppercase << std::hex
              << std::setw(4) << std::setfill('0') << opcode
              << std::dec << ")\n"
              << "  Expected: " << expected << "\n"
              << "  Actual:   " << actual << "\n";
}

void expectControlFlow(
    const char* testName,
    std::uint16_t opcode,
    std::uint16_t address,
    ControlFlowType expectedType,
    std::uint16_t expectedTarget,
    std::uint16_t expectedNextAddress,
    std::uint16_t expectedSkipAddress,
    const Quirks& quirks
) {
    ++testsRun;

    const ControlFlowInfo actual = getControlFlow(opcode, address, quirks);

    if (actual.type == expectedType &&
        static_cast<std::uint16_t>(actual.target) == expectedTarget &&
        actual.nextAddress == expectedNextAddress &&
        actual.skipAddress == expectedSkipAddress) {
        return;
    }

    ++testsFailed;

    std::cerr << "FAIL: " << testName
              << " (opcode 0x"
              << std::uppercase << std::hex
              << std::setw(4) << std::setfill('0') << opcode
              << std::dec << ")\n"
              << "  Expected type: " << static_cast<int>(expectedType)
              << ", target: 0x" << std::hex << expectedTarget
              << ", next: 0x" << expectedNextAddress
              << ", skip: 0x" << expectedSkipAddress << std::dec << "\n"
              << "  Actual type:   " << static_cast<int>(actual.type)
              << ", target: 0x" << std::hex << actual.target
              << ", next: 0x" << actual.nextAddress
              << ", skip: 0x" << actual.skipAddress << std::dec << "\n";
}

void runInstructionTests() {
    const Quirks quirks = makeBaseQuirks();

    // The 35 CHIP-8 instruction forms supported by this emulator.
    // SYS is included because the disassembler recognises 0NNN, even though
    // the emulator ignores that instruction family during execution.
    const std::vector<DisassemblyTest> cases = {
        {0x0123, "SYS",                  "SYS 0x123"},
        {0x00E0, "CLS",                  "CLS"},
        {0x00EE, "RET",                  "RET"},
        {0x1234, "JP",                   "JP 0x234"},
        {0x2234, "CALL",                 "CALL 0x234"},
        {0x31AB, "SE immediate",         "SE V1, 0xAB"},
        {0x41AB, "SNE immediate",        "SNE V1, 0xAB"},
        {0x5120, "SE registers",         "SE V1, V2"},
        {0x61AB, "LD immediate",         "LD V1, 0xAB"},
        {0x71AB, "ADD immediate",        "ADD V1, 0xAB"},
        {0x8120, "LD registers",         "LD V1, V2"},
        {0x8121, "OR",                   "OR V1, V2"},
        {0x8122, "AND",                  "AND V1, V2"},
        {0x8123, "XOR",                  "XOR V1, V2"},
        {0x8124, "ADD registers",        "ADD V1, V2"},
        {0x8125, "SUB",                  "SUB V1, V2"},
        {0x8126, "SHR",                  "SHR V1"},
        {0x8127, "SUBN",                 "SUBN V1, V2"},
        {0x812E, "SHL",                  "SHL V1"},
        {0x9120, "SNE registers",        "SNE V1, V2"},
        {0xA234, "LD I",                 "LD I, 0x234"},
        {0xB234, "JP with VX",           "JP V2, 0x234"},
        {0xC1AB, "RND",                  "RND V1, 0xAB"},
        {0xD125, "DRW",                  "DRW V1, V2, 0x5 [clip]"},
        {0xE19E, "SKP",                  "SKP V1"},
        {0xE1A1, "SKNP",                 "SKNP V1"},
        {0xF107, "LD from delay timer",  "LD V1, DT"},
        {0xF115, "LD to delay timer",    "LD DT, V1"},
        {0xF118, "LD to sound timer",    "LD ST, V1"},
        {0xF11E, "ADD I",                "ADD I, V1"},
        {0xF10A, "Wait for key",         "LD V1, K"},
        {0xF129, "LD font",              "LD F, V1"},
        {0xF133, "LD BCD",               "LD B, V1"},
        {0xF155, "Store registers",      "LD [I], V1"},
        {0xF165, "Load registers",       "LD V1, [I]"}
    };

    for (const DisassemblyTest& test : cases) {
        expectDisassembly(test.name, test.opcode, test.expected, quirks);
    }
}

void runInvalidOpcodeTests() {
    const Quirks quirks = makeBaseQuirks();

    const std::vector<DisassemblyTest> cases = {
        {0x5121, "Invalid 5XYN", "INVALID 0x5121"},
        {0x9121, "Invalid 9XYN", "INVALID 0x9121"},

        // 8XYN is only valid for N = 0, 1, 2, 3, 4, 5, 6, 7, or E.
        {0x8128, "Invalid 8XY8", "INVALID 0x8128"},
        {0x8129, "Invalid 8XY9", "INVALID 0x8129"},
        {0x812A, "Invalid 8XYA", "INVALID 0x812A"},
        {0x812B, "Invalid 8XYB", "INVALID 0x812B"},
        {0x812C, "Invalid 8XYC", "INVALID 0x812C"},
        {0x812D, "Invalid 8XYD", "INVALID 0x812D"},
        {0x812F, "Invalid 8XYF", "INVALID 0x812F"},

        {0xE100, "Invalid EXNN",  "INVALID 0xE100"},
        {0xE1FF, "Invalid EXFF",  "INVALID 0xE1FF"},
        {0xF100, "Invalid FX00",  "INVALID 0xF100"},
        {0xF1FF, "Invalid FXFF",  "INVALID 0xF1FF"}
    };

    for (const DisassemblyTest& test : cases) {
        expectDisassembly(test.name, test.opcode, test.expected, quirks);
    }
}

void runQuirkTests() {
    // Shift source quirk.
    {
        Quirks quirks = makeBaseQuirks();
        quirks.shiftUsesVY = true;

        expectDisassembly(
            "SHR uses VY when shiftUsesVY is enabled",
            0x8126,
            "SHR V1, V2",
            quirks
        );
        expectDisassembly(
            "SHL uses VY when shiftUsesVY is enabled",
            0x812E,
            "SHL V1, V2",
            quirks
        );
    }

    // Logic operations clearing VF.
    {
        Quirks quirks = makeBaseQuirks();
        quirks.logicResetsVF = true;

        expectDisassembly("OR announces VF reset",  0x8121, "OR V1, V2 [VF=0]", quirks);
        expectDisassembly("AND announces VF reset", 0x8122, "AND V1, V2 [VF=0]", quirks);
        expectDisassembly("XOR announces VF reset", 0x8123, "XOR V1, V2 [VF=0]", quirks);
    }

    // BNNN jump-register quirk.
    {
        Quirks quirks = makeBaseQuirks();
        quirks.jumpUsesVX = false;

        expectDisassembly(
            "BNNN uses V0 when jumpUsesVX is disabled",
            0xB234,
            "JP V0, 0x234",
            quirks
        );
    }

    // Display-wait quirk.
    {
        Quirks quirks = makeBaseQuirks();
        quirks.displayWait = true;

        expectDisassembly(
            "DRW announces display wait",
            0xD125,
            "DRW V1, V2, 0x5 [WAIT] [clip]",
            quirks
        );
    }

    // Sprite clipping/wrapping quirk.
    {
        Quirks quirks = makeBaseQuirks();
        quirks.clipSprites = false;

        expectDisassembly(
            "DRW announces wrapping when clipping is disabled",
            0xD125,
            "DRW V1, V2, 0x5 [wrap]",
            quirks
        );
    }

    // Verify that both DRW annotations can appear together.
    {
        Quirks quirks = makeBaseQuirks();
        quirks.displayWait = true;
        quirks.clipSprites = false;

        expectDisassembly(
            "DRW displays both wait and wrap annotations",
            0xD125,
            "DRW V1, V2, 0x5 [WAIT] [wrap]",
            quirks
        );
    }

    // FX55/FX65 increment I by X + 1 when enabled.
    {
        Quirks quirks = makeBaseQuirks();
        quirks.loadStoreIncrementsI = true;

        expectDisassembly(
            "FX55 announces I increment",
            0xF155,
            "LD [I], V1 [I+=2]",
            quirks
        );
        expectDisassembly(
            "FX65 announces I increment",
            0xF165,
            "LD V1, [I] [I+=2]",
            quirks
        );
        expectDisassembly(
            "FX55 announces full V0-VF range increment",
            0xFF55,
            "LD [I], VF [I+=16]",
            quirks
        );
        expectDisassembly(
            "FX65 announces full V0-VF range increment",
            0xFF65,
            "LD VF, [I] [I+=16]",
            quirks
        );
    }
}

void runFormattingTests() {
    const Quirks quirks = makeBaseQuirks();

    expectDisassembly("Two-digit zero padding", 0x6000, "LD V0, 0x00", quirks);
    expectDisassembly("Two-digit uppercase hex", 0x600F, "LD V0, 0x0F", quirks);
    expectDisassembly("Three-digit zero padding", 0xA001, "LD I, 0x001", quirks);
    expectDisassembly("Three-digit uppercase hex", 0xA0AF, "LD I, 0x0AF", quirks);
    expectDisassembly("One-digit zero padding", 0xD000, "DRW V0, V0, 0x0 [clip]", quirks);
    expectDisassembly("Four-digit invalid opcode", 0x8ABC, "INVALID 0x8ABC", quirks);
}


void runRegisterNotationTests() {
    const Quirks quirks = makeBaseQuirks();
    const char* hexDigits = "0123456789ABCDEF";

    // Verify every combination of X and Y uses CHIP-8 register notation V0..VF.
    for (unsigned int x = 0; x < 16; ++x) {
        for (unsigned int y = 0; y < 16; ++y) {
            const std::uint16_t opcode = static_cast<std::uint16_t>(
                0x8000 | (x << 8) | (y << 4)
            );

            std::string expected = "LD V";
            expected += hexDigits[x];
            expected += ", V";
            expected += hexDigits[y];

            expectDisassembly(
                "Register names use hexadecimal digits",
                opcode,
                expected,
                quirks
            );
        }
    }
}
void runControlFlowTests() {
    const Quirks quirks = makeBaseQuirks();

    // Direct jumps.
    expectControlFlow(
        "JP has a direct destination",
        0x1345, 0x0200,
        ControlFlowType::Jump,
        0x0345, 0, 0,
        quirks
    );

    // Subroutine calls.
    expectControlFlow(
        "CALL has a direct destination",
        0x2456, 0x0200,
        ControlFlowType::Call,
        0x0456, 0, 0,
        quirks
    );

    // Immediate conditional skips.
    expectControlFlow(
        "SE immediate has two possible next addresses",
        0x3105, 0x0200,
        ControlFlowType::ConditionalSkip,
        0, 0x0202, 0x0204,
        quirks
    );

    expectControlFlow(
        "SNE immediate has two possible next addresses",
        0x4105, 0x0300,
        ControlFlowType::ConditionalSkip,
        0, 0x0302, 0x0304,
        quirks
    );

    // Register conditional skips.
    expectControlFlow(
        "SE registers has two possible next addresses",
        0x5120, 0x0400,
        ControlFlowType::ConditionalSkip,
        0, 0x0402, 0x0404,
        quirks
    );

    expectControlFlow(
        "SNE registers has two possible next addresses",
        0x9120, 0x0500,
        ControlFlowType::ConditionalSkip,
        0, 0x0502, 0x0504,
        quirks
    );

    // Key conditional skips.
    expectControlFlow(
        "SKP has two possible next addresses",
        0xE19E, 0x0600,
        ControlFlowType::ConditionalSkip,
        0, 0x0602, 0x0604,
        quirks
    );

    expectControlFlow(
        "SKNP has two possible next addresses",
        0xE1A1, 0x0700,
        ControlFlowType::ConditionalSkip,
        0, 0x0702, 0x0704,
        quirks
    );

    // Dynamic jump.
    expectControlFlow(
        "BNNN is a dynamic jump",
        0xB234, 0x0800,
        ControlFlowType::DynamicJump,
        0, 0, 0,
        quirks
    );

    // Dynamic jump with the V0 quirk.
    {
        Quirks v0Quirks = quirks;
        v0Quirks.jumpUsesVX = false;

        expectControlFlow(
            "BNNN remains dynamic when using V0",
            0xB234, 0x0800,
            ControlFlowType::DynamicJump,
            0, 0, 0,
            v0Quirks
        );
    }

    // Ordinary instructions.
    expectControlFlow(
        "LD immediate has no special control flow",
        0x6105, 0x0200,
        ControlFlowType::None,
        0, 0, 0,
        quirks
    );

    expectControlFlow(
        "RET is not classified as a direct jump",
        0x00EE, 0x0200,
        ControlFlowType::None,
        0, 0, 0,
        quirks
    );

    // Invalid conditional skip encodings.
    expectControlFlow(
        "Invalid 5XYN is not a conditional skip",
        0x5121, 0x0200,
        ControlFlowType::None,
        0, 0, 0,
        quirks
    );

    expectControlFlow(
        "Invalid 9XYN is not a conditional skip",
        0x9121, 0x0200,
        ControlFlowType::None,
        0, 0, 0,
        quirks
    );

    expectControlFlow(
        "Invalid EXNN is not a conditional skip",
        0xE100, 0x0200,
        ControlFlowType::None,
        0, 0, 0,
        quirks
    );
}
} // namespace

int main() {
    runInstructionTests();
    runInvalidOpcodeTests();
    runQuirkTests();
    runFormattingTests();
    runRegisterNotationTests();
    runControlFlowTests();

    if (testsFailed == 0) {
        std::cout << "All " << testsRun << " disassembler tests passed.\n";
        return 0;
    }

    std::cerr << testsFailed << " of " << testsRun << " disassembler tests failed.\n";
    return 1;
}
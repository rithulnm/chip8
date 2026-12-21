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
    quirks.shiftUsesVY = false;
    quirks.loadStoreIncrementsI = false;
    quirks.clipSprites = true;
    quirks.jumpUsesVX = true;
    quirks.logicResetsVF = false;
    quirks.displayWait = false;
    return quirks;
}

Quirks makeAllEnabledQuirks() {
    Quirks quirks{};
    quirks.shiftUsesVY = true;
    quirks.loadStoreIncrementsI = true;
    quirks.clipSprites = true;
    quirks.jumpUsesVX = true;
    quirks.logicResetsVF = true;
    quirks.displayWait = true;
    return quirks;
}

const char* toString(ControlFlowType type) {
    switch (type) {
        case ControlFlowType::None:            return "None";
        case ControlFlowType::Jump:            return "Jump";
        case ControlFlowType::Call:            return "Call";
        case ControlFlowType::ConditionalSkip: return "ConditionalSkip";
        case ControlFlowType::DynamicJump:     return "DynamicJump";
    }
    return "Unknown";
}

void printHex(std::ostream& os, std::uint16_t value, int width = 4) {
    os << "0x" << std::uppercase << std::hex
       << std::setw(width) << std::setfill('0') << value
       << std::dec;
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
    std::cerr << "FAIL: " << testName << " (opcode ";
    printHex(std::cerr, opcode);
    std::cerr << ")\n"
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
        actual.target == expectedTarget &&
        actual.nextAddress == expectedNextAddress &&
        actual.skipAddress == expectedSkipAddress) {
        return;
    }

    ++testsFailed;
    std::cerr << "FAIL: " << testName << " (opcode ";
    printHex(std::cerr, opcode);
    std::cerr << " at ";
    printHex(std::cerr, address);
    std::cerr << ")\n"
              << "  Expected: type=" << toString(expectedType)
              << ", target="; printHex(std::cerr, expectedTarget);
    std::cerr << ", next="; printHex(std::cerr, expectedNextAddress);
    std::cerr << ", skip="; printHex(std::cerr, expectedSkipAddress);
    std::cerr << "\n"
              << "  Actual:   type=" << toString(actual.type)
              << ", target="; printHex(std::cerr, static_cast<std::uint16_t>(actual.target));
    std::cerr << ", next="; printHex(std::cerr, actual.nextAddress);
    std::cerr << ", skip="; printHex(std::cerr, actual.skipAddress);
    std::cerr << "\n";
}

void runInstructionTests() {
    const Quirks quirks = makeBaseQuirks();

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
        {0x8128, "Invalid 8XY8", "INVALID 0x8128"},
        {0x8129, "Invalid 8XY9", "INVALID 0x8129"},
        {0x812A, "Invalid 8XYA", "INVALID 0x812A"},
        {0x812B, "Invalid 8XYB", "INVALID 0x812B"},
        {0x812C, "Invalid 8XYC", "INVALID 0x812C"},
        {0x812D, "Invalid 8XYD", "INVALID 0x812D"},
        {0x812F, "Invalid 8XYF", "INVALID 0x812F"},
        {0xE100, "Invalid EXNN", "INVALID 0xE100"},
        {0xE1FF, "Invalid EXFF", "INVALID 0xE1FF"},
        {0xF100, "Invalid FX00", "INVALID 0xF100"},
        {0xF1FF, "Invalid FXFF", "INVALID 0xF1FF"}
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
        expectDisassembly("SHR uses VY", 0x8126, "SHR V1, V2", quirks);
        expectDisassembly("SHL uses VY", 0x812E, "SHL V1, V2", quirks);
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
        expectDisassembly("BNNN uses V0", 0xB234, "JP V0, 0x234", quirks);
    }

    // Display-wait and clip/wrap quirks.
    {
        Quirks waitOnly = makeBaseQuirks();
        waitOnly.displayWait = true;
        expectDisassembly("DRW wait + clip", 0xD125, "DRW V1, V2, 0x5 [WAIT] [clip]", waitOnly);

        Quirks wrapOnly = makeBaseQuirks();
        wrapOnly.clipSprites = false;
        expectDisassembly("DRW wrap", 0xD125, "DRW V1, V2, 0x5 [wrap]", wrapOnly);

        Quirks both = makeBaseQuirks();
        both.displayWait = true;
        both.clipSprites = false;
        expectDisassembly("DRW wait + wrap", 0xD125, "DRW V1, V2, 0x5 [WAIT] [wrap]", both);
    }

    // FX55/FX65 increment I by X + 1 (boundaries: X=0, X=1, X=F).
    {
        Quirks quirks = makeBaseQuirks();
        quirks.loadStoreIncrementsI = true;
        expectDisassembly("FX55 I+=1",  0xF055, "LD [I], V0 [I+=1]",  quirks);
        expectDisassembly("FX65 I+=1",  0xF065, "LD V0, [I] [I+=1]",  quirks);
        expectDisassembly("FX55 I+=2",  0xF155, "LD [I], V1 [I+=2]",  quirks);
        expectDisassembly("FX65 I+=2",  0xF165, "LD V1, [I] [I+=2]",  quirks);
        expectDisassembly("FX55 I+=16", 0xFF55, "LD [I], VF [I+=16]", quirks);
        expectDisassembly("FX65 I+=16", 0xFF65, "LD VF, [I] [I+=16]", quirks);
    }

    // Unrelated instructions must stay unchanged when all quirks are enabled.
    {
        const Quirks all = makeAllEnabledQuirks();
        expectDisassembly("LD unaffected by quirks",  0x61AB, "LD V1, 0xAB",  all);
        expectDisassembly("ADD unaffected by quirks", 0x8124, "ADD V1, V2",   all);
        expectDisassembly("SUB unaffected by quirks", 0x8125, "SUB V1, V2",   all);
    }
}

void runFormattingTests() {
    const Quirks quirks = makeBaseQuirks();
    expectDisassembly("SYS zero padding",         0x0000, "SYS 0x000",              quirks);
    expectDisassembly("Two-digit zero padding",   0x6000, "LD V0, 0x00",            quirks);
    expectDisassembly("Two-digit uppercase hex",  0x600F, "LD V0, 0x0F",            quirks);
    expectDisassembly("Three-digit zero padding", 0xA001, "LD I, 0x001",            quirks);
    expectDisassembly("Three-digit uppercase hex",0xA0AF, "LD I, 0x0AF",            quirks);
    expectDisassembly("One-digit zero padding",   0xD000, "DRW V0, V0, 0x0 [clip]", quirks);
    expectDisassembly("Four-digit invalid opcode",0x8ABC, "INVALID 0x8ABC",         quirks);
}

void runRegisterNotationTests() {
    const Quirks quirks = makeBaseQuirks();
    const char* hexDigits = "0123456789ABCDEF";

    for (unsigned int x = 0; x < 16; ++x) {
        for (unsigned int y = 0; y < 16; ++y) {
            const std::uint16_t opcode = static_cast<std::uint16_t>(
                0x8000 | (x << 8) | (y << 4)
            );
            std::string expected = "LD V";
            expected += hexDigits[x];
            expected += ", V";
            expected += hexDigits[y];
            expectDisassembly("Register names use hex digits", opcode, expected, quirks);
        }
    }
}

void runControlFlowTests() {
    const Quirks quirks = makeBaseQuirks();

    // Direct jumps & calls.
    expectControlFlow("JP direct",   0x1345, 0x0200, ControlFlowType::Jump, 0x0345, 0, 0, quirks);
    expectControlFlow("CALL direct", 0x2456, 0x0200, ControlFlowType::Call, 0x0456, 0, 0, quirks);

    // Conditional skips.
    expectControlFlow("SE imm",   0x3105, 0x0200, ControlFlowType::ConditionalSkip, 0, 0x0202, 0x0204, quirks);
    expectControlFlow("SNE imm",  0x4105, 0x0300, ControlFlowType::ConditionalSkip, 0, 0x0302, 0x0304, quirks);
    expectControlFlow("SE reg",   0x5120, 0x0400, ControlFlowType::ConditionalSkip, 0, 0x0402, 0x0404, quirks);
    expectControlFlow("SNE reg",  0x9120, 0x0500, ControlFlowType::ConditionalSkip, 0, 0x0502, 0x0504, quirks);
    expectControlFlow("SKP",      0xE19E, 0x0600, ControlFlowType::ConditionalSkip, 0, 0x0602, 0x0604, quirks);
    expectControlFlow("SKNP",     0xE1A1, 0x0700, ControlFlowType::ConditionalSkip, 0, 0x0702, 0x0704, quirks);

    // Dynamic jump (both VX and V0 modes).
    expectControlFlow("BNNN dynamic (VX)", 0xB234, 0x0800, ControlFlowType::DynamicJump, 0, 0, 0, quirks);
    {
        Quirks v0Quirks = quirks;
        v0Quirks.jumpUsesVX = false;
        expectControlFlow("BNNN dynamic (V0)", 0xB234, 0x0800, ControlFlowType::DynamicJump, 0, 0, 0, v0Quirks);
    }

    // Non-control-flow and ignored/invalid instructions.
    expectControlFlow("LD imm",       0x6105, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("CLS",          0x00E0, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("RET",          0x00EE, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("SYS",          0x0123, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("LD V1, K",     0xF10A, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("Invalid 5XYN", 0x5121, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("Invalid 9XYN", 0x9121, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("Invalid EXNN", 0xE100, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
    expectControlFlow("Invalid FXNN", 0xF1FF, 0x0200, ControlFlowType::None, 0, 0, 0, quirks);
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

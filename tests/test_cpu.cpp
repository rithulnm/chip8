#include "cpu.hpp"

#include <cstdint>
#include <iostream>

namespace {

int testsRun = 0;
int testsFailed = 0;

void check(const char* name, int expected, int actual) {
    ++testsRun;
    if (expected == actual) {
        return;
    }

    ++testsFailed;
    std::cerr << "FAIL: " << name
              << " (expected " << expected
              << ", got " << actual << ")\n";
}

void loadInstruction(CPU& cpu, std::uint16_t opcode) {
    cpu.memory[PROGRAM_START] = static_cast<std::uint8_t>(opcode >> 8);
    cpu.memory[PROGRAM_START + 1] = static_cast<std::uint8_t>(opcode & 0xFF);
    cpu.pc = PROGRAM_START;
}

void test6XNN() {
    {
        CPU cpu;
        loadInstruction(cpu, 0x6A2B);
        executeInstruction(cpu);
        check("6XNN sets register", 0x2B, cpu.V[0xA]);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x6A00);
        executeInstruction(cpu);
        check("6XNN sets zero", 0x00, cpu.V[0xA]);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x6AFF);
        executeInstruction(cpu);
        check("6XNN sets max", 0xFF, cpu.V[0xA]);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x6FFF);
        executeInstruction(cpu);
        check("6XNN sets VF to max", 0xFF, cpu.V[0xF]);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x6001);
        executeInstruction(cpu);
        check("6XNN sets V0", 0x01, cpu.V[0x0]);
    }
}

void test7XNN() {
    {
        CPU cpu;
        cpu.V[0xA] = 10;
        loadInstruction(cpu, 0x7A05);
        executeInstruction(cpu);
        check("7XNN normal addition", 15, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 250;
        loadInstruction(cpu, 0x7A0A);
        executeInstruction(cpu);
        check("7XNN overflow wraps", 4, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 255;
        loadInstruction(cpu, 0x7A01);
        executeInstruction(cpu);
        check("7XNN max overflow wraps to 0", 0, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 42;
        loadInstruction(cpu, 0x7A00);
        executeInstruction(cpu);
        check("7XNN add zero", 42, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 33;
        loadInstruction(cpu, 0x7A05);
        executeInstruction(cpu);
        check("7XNN does not modify VF", 33, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 250;
        loadInstruction(cpu, 0x7F0A);
        executeInstruction(cpu);
        check("7XNN destination is VF", 4, cpu.V[0xF]);
    }
}

void testJumpsCallsReturns() {
    // 1NNN
    {
        CPU cpu;
        loadInstruction(cpu, 0x1345);
        executeInstruction(cpu);
        check("1NNN normal jump", 0x345, cpu.pc);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x1000);
        executeInstruction(cpu);
        check("1NNN jump to zero", 0x000, cpu.pc);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x1FFF);
        executeInstruction(cpu);
        check("1NNN max address", 0xFFF, cpu.pc);
    }

    // 2NNN and 00EE
    {
        CPU cpu;
        loadInstruction(cpu, 0x2345);
        executeInstruction(cpu);
        check("2NNN sets PC", 0x345, cpu.pc);
        check("2NNN pushes return address", 0x202, cpu.stack[0]);
        check("2NNN increments SP", 1, cpu.sp);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x00EE);
        cpu.stack[0] = 0x350;
        cpu.sp = 1;
        executeInstruction(cpu);
        check("00EE restores PC", 0x350, cpu.pc);
        check("00EE decrements SP", 0, cpu.sp);
    }
    {
        CPU cpu;
        cpu.memory[0x200] = 0x23;
        cpu.memory[0x201] = 0x45;
        cpu.memory[0x345] = 0x00;
        cpu.memory[0x346] = 0xEE;
        cpu.pc = 0x200;
        executeInstruction(cpu);
        executeInstruction(cpu);
        check("CALL/RET pair restores PC", 0x202, cpu.pc);
        check("CALL/RET pair restores SP", 0, cpu.sp);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x00EE);
        cpu.sp = 0;
        check("00EE empty stack rejected", false, executeInstruction(cpu));
        check("00EE SP unchanged on underflow", 0, cpu.sp);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x2345);
        cpu.sp = STACK_SIZE;
        check("2NNN full stack rejected", false, executeInstruction(cpu));
        check("2NNN SP unchanged on overflow", STACK_SIZE, cpu.sp);
    }
    {
        CPU cpu;
        cpu.memory[0x200] = 0x23;
        cpu.memory[0x201] = 0x45;
        cpu.memory[0x345] = 0x23;
        cpu.memory[0x346] = 0x67;
        cpu.memory[0x347] = 0x00;
        cpu.memory[0x348] = 0xEE;
        cpu.memory[0x367] = 0x00;
        cpu.memory[0x368] = 0xEE;
        cpu.pc = 0x200;
        executeInstruction(cpu);
        executeInstruction(cpu);
        executeInstruction(cpu);
        executeInstruction(cpu);
        check("Nested CALL/RET restores PC", 0x202, cpu.pc);
        check("Nested CALL/RET restores SP", 0, cpu.sp);
        check("Nested CALL/RET stack[0]", 0x202, cpu.stack[0]);
    }
}

void testSkips() {
    // 3XNN / 4XNN
    {
        CPU cpu;
        cpu.V[0xA] = 0x0A;
        loadInstruction(cpu, 0x3A0A);
        executeInstruction(cpu);
        check("3XNN equal skips", 0x204, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0x09;
        loadInstruction(cpu, 0x3A0A);
        executeInstruction(cpu);
        check("3XNN unequal does not skip", 0x202, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0x09;
        loadInstruction(cpu, 0x4A0A);
        executeInstruction(cpu);
        check("4XNN unequal skips", 0x204, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0x0A;
        loadInstruction(cpu, 0x4A0A);
        executeInstruction(cpu);
        check("4XNN equal does not skip", 0x202, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 0x0A;
        loadInstruction(cpu, 0x3F0A);
        executeInstruction(cpu);
        check("3XNN VF as source", 0x204, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 0x0A;
        loadInstruction(cpu, 0x4F0A);
        executeInstruction(cpu);
        check("4XNN VF as source", 0x202, cpu.pc);
    }

    // 5XY0 / 9XY0
    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x05;
        loadInstruction(cpu, 0x5AB0);
        executeInstruction(cpu);
        check("5XY0 equal skips", 0x204, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x06;
        loadInstruction(cpu, 0x5AB0);
        executeInstruction(cpu);
        check("5XY0 unequal does not skip", 0x202, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x06;
        loadInstruction(cpu, 0x9AB0);
        executeInstruction(cpu);
        check("9XY0 unequal skips", 0x204, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x05;
        loadInstruction(cpu, 0x9AB0);
        executeInstruction(cpu);
        check("9XY0 equal does not skip", 0x202, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 0x05;
        loadInstruction(cpu, 0x5FF0);
        executeInstruction(cpu);
        check("5XY0 X and Y both VF", 0x204, cpu.pc);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x5AB1);
        check("5XYN invalid low nibble rejected", false, executeInstruction(cpu));
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0x9AB1);
        check("9XYN invalid low nibble rejected", false, executeInstruction(cpu));
    }
}

void testANNNAndBNNN() {
    {
        CPU cpu;
        loadInstruction(cpu, 0xA345);
        executeInstruction(cpu);
        check("ANNN normal address", 0x345, cpu.I);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0xA000);
        executeInstruction(cpu);
        check("ANNN zero address", 0x000, cpu.I);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0xAFFF);
        executeInstruction(cpu);
        check("ANNN max address", 0xFFF, cpu.I);
    }

    // BNNN (default: jumpUsesVX = true)
    {
        CPU cpu;
        cpu.V[0x3] = 0x0A;
        loadInstruction(cpu, 0xB300);
        executeInstruction(cpu);
        check("BNNN normal offset (VX)", 0x30A, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0x3] = 0x00;
        loadInstruction(cpu, 0xB300);
        executeInstruction(cpu);
        check("BNNN zero offset (VX)", 0x300, cpu.pc);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 0xFF;
        loadInstruction(cpu, 0xBFFF);
        executeInstruction(cpu);
        check("BNNN max offset (VX)", 0x10FE, cpu.pc);
    }
    // BNNN quirk: jumpUsesVX = false (uses V0)
    {
        CPU cpu;
        cpu.quirks.jumpUsesVX = false;
        cpu.V[0x0] = 0x05;
        cpu.V[0x3] = 0x0A;
        loadInstruction(cpu, 0xB300);
        executeInstruction(cpu);
        check("BNNN quirk uses V0", 0x305, cpu.pc);
    }
}

void test8XY() {
    // 8XY0
    {
        CPU cpu;
        cpu.V[0xA] = 42;
        cpu.V[0xB] = 99;
        loadInstruction(cpu, 0x8AB0);
        executeInstruction(cpu);
        check("8XY0 assignment", 99, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 42;
        loadInstruction(cpu, 0x8AA0);
        executeInstruction(cpu);
        check("8XY0 X equals Y", 42, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 42;
        cpu.V[0xA] = 99;
        loadInstruction(cpu, 0x8AF0);
        executeInstruction(cpu);
        check("8XY0 Y is VF", 42, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 42;
        loadInstruction(cpu, 0x8FA0);
        executeInstruction(cpu);
        check("8XY0 X is VF", 42, cpu.V[0xF]);
    }

    // 8XY1, 8XY2, 8XY3
    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        loadInstruction(cpu, 0x8AB1);
        executeInstruction(cpu);
        check("8XY1 OR", 0b11101110, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        loadInstruction(cpu, 0x8AB2);
        executeInstruction(cpu);
        check("8XY2 AND", 0b10001000, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        loadInstruction(cpu, 0x8AB3);
        executeInstruction(cpu);
        check("8XY3 XOR", 0b01100110, cpu.V[0xA]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        cpu.V[0xF] = 77;
        cpu.quirks.logicResetsVF = false;
        loadInstruction(cpu, 0x8AB1);
        executeInstruction(cpu);
        check("8XY1 preserves VF when quirk disabled", 77, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        cpu.V[0xF] = 77;
        cpu.quirks.logicResetsVF = true;
        loadInstruction(cpu, 0x8AB1);
        executeInstruction(cpu);
        check("8XY1 resets VF when quirk enabled", 0, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        cpu.V[0xF] = 77;
        cpu.quirks.logicResetsVF = true;
        loadInstruction(cpu, 0x8AB2);
        executeInstruction(cpu);
        check("8XY2 resets VF when quirk enabled", 0, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        cpu.V[0xF] = 77;
        cpu.quirks.logicResetsVF = true;
        loadInstruction(cpu, 0x8AB3);
        executeInstruction(cpu);
        check("8XY3 resets VF when quirk enabled", 0, cpu.V[0xF]);
    }

    // 8XY4
    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xB] = 20;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("8XY4 normal sum", 30, cpu.V[0xA]);
        check("8XY4 normal carry", 0, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 200;
        cpu.V[0xB] = 100;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("8XY4 overflow sum", 44, cpu.V[0xA]);
        check("8XY4 overflow carry", 1, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 255;
        cpu.V[0xB] = 255;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("8XY4 max sum", 254, cpu.V[0xA]);
        check("8XY4 max carry", 1, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 200;
        cpu.V[0xA] = 100;
        loadInstruction(cpu, 0x8FA4);
        executeInstruction(cpu);
        check("8XY4 X is VF flag-last", 1, cpu.V[0xF]);
    }

    // 8XY5
    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xB] = 3;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("8XY5 no borrow result", 7, cpu.V[0xA]);
        check("8XY5 no borrow flag", 1, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 3;
        cpu.V[0xB] = 10;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("8XY5 borrow result", 249, cpu.V[0xA]);
        check("8XY5 borrow flag", 0, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 5;
        cpu.V[0xB] = 5;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("8XY5 equal result", 0, cpu.V[0xA]);
        check("8XY5 equal flag", 1, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 10;
        cpu.V[0xA] = 3;
        loadInstruction(cpu, 0x8FA5);
        executeInstruction(cpu);
        check("8XY5 X is VF flag-last", 1, cpu.V[0xF]);
    }

    // 8XY7
    {
        CPU cpu;
        cpu.V[0xA] = 3;
        cpu.V[0xB] = 10;
        loadInstruction(cpu, 0x8AB7);
        executeInstruction(cpu);
        check("8XY7 no borrow result", 7, cpu.V[0xA]);
        check("8XY7 no borrow flag", 1, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xB] = 3;
        loadInstruction(cpu, 0x8AB7);
        executeInstruction(cpu);
        check("8XY7 borrow result", 249, cpu.V[0xA]);
        check("8XY7 borrow flag", 0, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 3;
        cpu.V[0xA] = 10;
        loadInstruction(cpu, 0x8FA7);
        executeInstruction(cpu);
        check("8XY7 X is VF flag-last", 1, cpu.V[0xF]);
    }

    // 8XY6 (modern VX + quirk VY)
    {
        CPU cpu;
        cpu.V[0xA] = 0b00000100;
        cpu.V[0xB] = 0b00000011;
        cpu.quirks.shiftUsesVY = false;
        loadInstruction(cpu, 0x8AB6);
        executeInstruction(cpu);
        check("8XY6 VX shift result", 0b00000010, cpu.V[0xA]);
        check("8XY6 VX shift flag", 0, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b00000100;
        cpu.V[0xB] = 0b00000011;
        cpu.quirks.shiftUsesVY = true;
        loadInstruction(cpu, 0x8AB6);
        executeInstruction(cpu);
        check("8XY6 VY quirk result", 0b00000001, cpu.V[0xA]);
        check("8XY6 VY quirk flag", 1, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 0b00000011;
        loadInstruction(cpu, 0x8FA6);
        executeInstruction(cpu);
        check("8XY6 X is VF flag-last", 1, cpu.V[0xF]);
    }

    // 8XYE (modern VX + quirk VY)
    {
        CPU cpu;
        cpu.V[0xA] = 0b01000000;
        cpu.V[0xB] = 0b10000001;
        cpu.quirks.shiftUsesVY = false;
        loadInstruction(cpu, 0x8ABE);
        executeInstruction(cpu);
        check("8XYE VX shift result", 0b10000000, cpu.V[0xA]);
        check("8XYE VX shift flag", 0, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xA] = 0b01000000;
        cpu.V[0xB] = 0b10000001;
        cpu.quirks.shiftUsesVY = true;
        loadInstruction(cpu, 0x8ABE);
        executeInstruction(cpu);
        check("8XYE VY quirk result", 0b00000010, cpu.V[0xA]);
        check("8XYE VY quirk flag", 1, cpu.V[0xF]);
    }
    {
        CPU cpu;
        cpu.V[0xF] = 0b10000000;
        loadInstruction(cpu, 0x8FAE);
        executeInstruction(cpu);
        check("8XYE X is VF flag-last", 1, cpu.V[0xF]);
    }
}

void testCXNN() {
    {
        CPU cpu;
        bool allZero = true;
        for (int i = 0; i < 100; ++i) {
            cpu.V[0xA] = 123;
            loadInstruction(cpu, 0xCA00);
            executeInstruction(cpu);
            if (cpu.V[0xA] != 0) allZero = false;
        }
        check("CXNN mask 0x00 always zero", true, allZero);
    }
    {
        CPU cpu;
        bool maskOk = true;
        for (int i = 0; i < 100; ++i) {
            loadInstruction(cpu, 0xCAAA);
            executeInstruction(cpu);
            if ((cpu.V[0xA] & static_cast<std::uint8_t>(~0xAA)) != 0) maskOk = false;
        }
        check("CXNN arbitrary mask 0xAA", true, maskOk);
    }
    {
        CPU cpu1;
        CPU cpu2;
        cpu1.rng.reset(12345);
        cpu2.rng.reset(12345);
        loadInstruction(cpu1, 0xCAFF);
        loadInstruction(cpu2, 0xCAFF);
        executeInstruction(cpu1);
        executeInstruction(cpu2);
        check("CXNN same seed produces same result", cpu1.V[0xA], cpu2.V[0xA]);
    }
    {
        CPU cpu;
        cpu.rng.reset(12345);
        Xorshift32 expectedRng(12345);
        const std::uint8_t expected = expectedRng.nextByte() & 0x0F;
        loadInstruction(cpu, 0xCA0F);
        executeInstruction(cpu);
        check("CXNN matches Xorshift32::nextByte", expected, cpu.V[0xA]);
    }
}

void testTimers() {
    {
        CPU cpu;
        cpu.delayTimer = 120;
        loadInstruction(cpu, 0xF507);
        executeInstruction(cpu);
        check("FX07 loads delay timer", 120, cpu.V[0x5]);
        check("FX07 preserves delay timer", 120, cpu.delayTimer);
    }
    {
        CPU cpu;
        cpu.V[0x5] = 120;
        loadInstruction(cpu, 0xF515);
        executeInstruction(cpu);
        check("FX15 sets delay timer", 120, cpu.delayTimer);
        check("FX15 preserves register", 120, cpu.V[0x5]);
    }
    {
        CPU cpu;
        cpu.V[0x5] = 60;
        loadInstruction(cpu, 0xF518);
        executeInstruction(cpu);
        check("FX18 sets sound timer", 60, cpu.soundTimer);
        check("FX18 preserves register", 60, cpu.V[0x5]);
    }
    {
        CPU cpu;
        cpu.delayTimer = 1;
        cpu.soundTimer = 1;
        tickTimers(cpu);
        check("tickTimers delay 1->0", 0, cpu.delayTimer);
        check("tickTimers sound 1->0", 0, cpu.soundTimer);
        tickTimers(cpu);
        check("tickTimers delay clamps at 0", 0, cpu.delayTimer);
        check("tickTimers sound clamps at 0", 0, cpu.soundTimer);
    }
}

void testFX0A() {
    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 1;
        cpu.V[1] = 42;
        handleKeyPress(cpu);
        check("FX0A no key still waiting", 1, cpu.waitingForKey);
        check("FX0A no key register unchanged", 42, cpu.V[1]);
    }
    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 1;
        cpu.keyPressed[5] = true;
        handleKeyPress(cpu);
        check("FX0A stores pressed key", 5, cpu.V[1]);
        check("FX0A clears waiting", 0, cpu.waitingForKey);
        check("FX0A consumes key event", 0, cpu.keyPressed[5]);
    }
    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 2;
        cpu.keys[5] = true;
        cpu.keyPressed[5] = true;
        handleKeyPress(cpu);
        check("FX0A preserves held key state", 1, cpu.keys[5]);
    }
    {
        CPU cpu;
        cpu.waitingForKey = false;
        cpu.keyRegister = 1;
        cpu.keyPressed[5] = true;
        handleKeyPress(cpu);
        check("FX0A idle does not write V", 0, cpu.V[1]);
        check("FX0A idle does not consume key", 1, cpu.keyPressed[5]);
    }
    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 1;
        cpu.keyPressed[3] = true;
        cpu.keyPressed[5] = true;
        handleKeyPress(cpu);
        check("FX0A chooses lowest pressed key", 3, cpu.V[1]);
        check("FX0A consumes selected key", 0, cpu.keyPressed[3]);
        check("FX0A leaves other key event", 1, cpu.keyPressed[5]);
    }
    {
        CPU cpu;
        loadInstruction(cpu, 0xF10A);
        check("FX0A executes", 1, executeInstruction(cpu));
        check("FX0A enters waiting", 1, cpu.waitingForKey);
        check("FX0A stores destination reg", 1, cpu.keyRegister);
        check("FX0A advances PC", PROGRAM_START + 2, cpu.pc);
    }
    {
        CPU cpu;
        cpu.keyPressed[5] = true;
        loadInstruction(cpu, 0xF10A);
        executeInstruction(cpu);
        check("FX0A clears stale key press", 0, cpu.keyPressed[5]);
        check("FX0A still waiting after stale key", 1, cpu.waitingForKey);
    }
}

void testFX29() {
    CPU cpu;
    const std::uint8_t digits[] = { 0x0, 0x1, 0x5, 0xA, 0xF };
    const std::uint16_t addrs[] = { 0x050, 0x055, 0x069, 0x082, 0x09B };

    for (std::size_t i = 0; i < 5; ++i) {
        cpu.V[0] = digits[i];
        loadInstruction(cpu, 0xF029);
        executeInstruction(cpu);
        check("FX29 font address", addrs[i], cpu.I);
    }

    cpu.V[2] = 16;
    loadInstruction(cpu, 0xF229);
    check("FX29 masks value to hex digit", 1, executeInstruction(cpu));
    check("FX29 masked address", 0x050, cpu.I);
}

void testFX33() {
    CPU cpu;
    loadInstruction(cpu, 0xF333);
    cpu.I = 0x300;
    cpu.V[3] = 147;
    executeInstruction(cpu);
    check("FX33 hundreds", 1, cpu.memory[0x300]);
    check("FX33 tens", 4, cpu.memory[0x301]);
    check("FX33 ones", 7, cpu.memory[0x302]);

    loadInstruction(cpu, 0xF333);
    cpu.I = 0x300;
    cpu.V[3] = 255;
    executeInstruction(cpu);
    check("FX33 max hundreds", 2, cpu.memory[0x300]);
    check("FX33 max tens", 5, cpu.memory[0x301]);
    check("FX33 max ones", 5, cpu.memory[0x302]);

    loadInstruction(cpu, 0xF333);
    cpu.I = 0x300;
    cpu.V[3] = 0;
    executeInstruction(cpu);
    check("FX33 zero hundreds", 0, cpu.memory[0x300]);
    check("FX33 zero tens", 0, cpu.memory[0x301]);
    check("FX33 zero ones", 0, cpu.memory[0x302]);

    loadInstruction(cpu, 0xF333);
    cpu.I = MEMORY_SIZE - 3;
    cpu.V[3] = 123;
    check("FX33 last valid location", 1, executeInstruction(cpu));
    check("FX33 writes last byte", 3, cpu.memory[MEMORY_SIZE - 1]);

    loadInstruction(cpu, 0xF333);
    cpu.I = MEMORY_SIZE - 2;
    check("FX33 rejects out of bounds", 0, executeInstruction(cpu));
}

void testFX55AndFX65() {
    // FX55 default (I unchanged)
    {
        CPU cpu;
        cpu.quirks.loadStoreIncrementsI = false;
        loadInstruction(cpu, 0xF255);
        cpu.I = 0x300;
        cpu.V[0] = 10;
        cpu.V[1] = 20;
        cpu.V[2] = 30;
        check("FX55 executes", 1, executeInstruction(cpu));
        check("FX55 stores V0", 10, cpu.memory[0x300]);
        check("FX55 stores V1", 20, cpu.memory[0x301]);
        check("FX55 stores V2", 30, cpu.memory[0x302]);
        check("FX55 leaves I unchanged", 0x300, cpu.I);
    }
    // FX55 quirk (I increments by X + 1)
    {
        CPU cpu;
        cpu.quirks.loadStoreIncrementsI = true;
        loadInstruction(cpu, 0xF255);
        cpu.I = 0x300;
        executeInstruction(cpu);
        check("FX55 quirk increments I", 0x303, cpu.I);
    }
    // FX55 bounds
    {
        CPU cpu;
        loadInstruction(cpu, 0xF055);
        cpu.I = MEMORY_SIZE - 1;
        cpu.V[0] = 99;
        check("FX55 final byte allowed", 1, executeInstruction(cpu));
        check("FX55 final byte value", 99, cpu.memory[MEMORY_SIZE - 1]);

        loadInstruction(cpu, 0xF155);
        cpu.I = MEMORY_SIZE - 1;
        check("FX55 rejects out of bounds", 0, executeInstruction(cpu));
    }

    // FX65 default (I unchanged)
    {
        CPU cpu;
        cpu.quirks.loadStoreIncrementsI = false;
        loadInstruction(cpu, 0xF265);
        cpu.I = 0x300;
        cpu.memory[0x300] = 10;
        cpu.memory[0x301] = 20;
        cpu.memory[0x302] = 30;
        check("FX65 executes", 1, executeInstruction(cpu));
        check("FX65 loads V0", 10, cpu.V[0]);
        check("FX65 loads V1", 20, cpu.V[1]);
        check("FX65 loads V2", 30, cpu.V[2]);
        check("FX65 leaves I unchanged", 0x300, cpu.I);
    }
    // FX65 quirk (I increments by X + 1)
    {
        CPU cpu;
        cpu.quirks.loadStoreIncrementsI = true;
        loadInstruction(cpu, 0xF265);
        cpu.I = 0x300;
        executeInstruction(cpu);
        check("FX65 quirk increments I", 0x303, cpu.I);
    }
    // FX65 bounds
    {
        CPU cpu;
        loadInstruction(cpu, 0xF065);
        cpu.I = MEMORY_SIZE - 1;
        cpu.memory[MEMORY_SIZE - 1] = 77;
        check("FX65 final byte allowed", 1, executeInstruction(cpu));
        check("FX65 final reg value", 77, cpu.V[0]);

        loadInstruction(cpu, 0xF165);
        cpu.I = MEMORY_SIZE - 1;
        check("FX65 rejects out of bounds", 0, executeInstruction(cpu));
    }
}

void testFontInitialization() {
    CPU cpu;
    check("Font first byte", 0xF0, cpu.memory[FONT_START]);
    check("Font second byte", 0x90, cpu.memory[FONT_START + 1]);
    check("Font last char first byte", 0xF0, cpu.memory[FONT_START + 75]);
    check("Font last char last byte", 0x80, cpu.memory[FONT_START + 79]);
    check("Memory before font is zero", 0, cpu.memory[FONT_START - 1]);
    check("Memory after font is zero", 0, cpu.memory[FONT_START + 80]);
}

} // namespace

int main() {
    test6XNN();
    test7XNN();
    testJumpsCallsReturns();
    testSkips();
    testANNNAndBNNN();
    test8XY();
    testCXNN();
    testTimers();
    testFX0A();
    testFX29();
    testFX33();
    testFX55AndFX65();
    testFontInitialization();

    if (testsFailed == 0) {
        std::cout << "All " << testsRun << " CPU tests passed.\n";
        return 0;
    }

    std::cerr << testsFailed << " of " << testsRun << " CPU tests failed.\n";
    return 1;
}

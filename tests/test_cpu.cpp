#include "cpu.hpp"
#include <iostream>

static int failures = 0;

static void check(const char* name, int expected, int actual) {
    if (expected == actual) {
        std::cout << "PASS: " << name << "\n";
    }
    else {
        std::cout << "FAIL: " << name << " (expected " << expected << ", got " << actual << ")\n";
        failures++;
    }
}

static void loadInstruction(CPU& cpu, std::uint16_t opcode) {
    cpu.memory[PROGRAM_START] = opcode >> 8;
    cpu.memory[PROGRAM_START + 1] = opcode & 0xFF;
    cpu.pc = PROGRAM_START;
    cpu.romEnd = PROGRAM_START + 2;
}

int main() {
    std::cout << "6XNN\n";
    {
        CPU cpu;
        loadInstruction(cpu, 0x6A2B);
        executeInstruction(cpu);
        check("Set Register", 0x2B, cpu.V[0xA]);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x6A00);
        executeInstruction(cpu);
        check("Set Register to Zero", 0x00, cpu.V[0xA]);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x6AFF);
        executeInstruction(cpu);
        check("Set Register to Maximum", 0xFF, cpu.V[0xA]);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x6FFF);
        executeInstruction(cpu);
        check("Set Register to Max at F", 0xFF, cpu.V[0xF]);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x6001);
        executeInstruction(cpu);
        check("Set Register to 1 at Reg0", 0x01, cpu.V[0x0]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";


    std::cout << "7XNN\n";
    {
        CPU cpu;
        cpu.V[0xA] = 10;
        loadInstruction(cpu, 0x7A05);
        executeInstruction(cpu);
        check("Normal Addition", 15, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 250;
        loadInstruction(cpu, 0x7A0A);
        executeInstruction(cpu);
        check("Overflow wraps around", 4, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 255;
        loadInstruction(cpu, 0x7A01);
        executeInstruction(cpu);
        check("Maximum Overflow", 0, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 42;
        loadInstruction(cpu, 0x7A00);
        executeInstruction(cpu);
        check("Adding Zero", 42, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 33;
        loadInstruction(cpu, 0x7A05);
        executeInstruction(cpu);
        check("Does not modify VF", 33, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 250;
        loadInstruction(cpu, 0x7F0A);
        executeInstruction(cpu);
        check("Destination itself is VF", 4, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "1NNN\n";
    {
        CPU cpu;
        loadInstruction(cpu, 0x1345);
        executeInstruction(cpu);
        check("Normal Jump", 0x345, cpu.pc);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x1000);
        executeInstruction(cpu);
        check("Jump to Zero", 0x000, cpu.pc);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x1FFF);
        executeInstruction(cpu);
        check("Maximum address target", 0xFFF, cpu.pc);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";
    
    std::cout << "2NNN and 00EE\n";
    {
        CPU cpu;
        loadInstruction(cpu, 0x2345);
        executeInstruction(cpu);
        check("Normal Call PC", 0x345, cpu.pc);
        check("Normal Call Stack", 0x202, cpu.stack[0]);
        check("Normal Call SP", 1, cpu.sp);
        std::cout << "\n";
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x00EE);
        cpu.stack[0] = 0x350;
        cpu.sp = 1;
        executeInstruction(cpu);
        check("Normal Return PC", 0x350, cpu.pc);
        check("Normal Return SP", 0, cpu.sp);
        std::cout << "\n";
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x00EE);
        cpu.stack[0] = 0x350;
        cpu.sp = 1;
        executeInstruction(cpu);
        check("Normal Return PC", 0x350, cpu.pc);
        check("Normal Return SP", 0, cpu.sp);
        std::cout << "\n";
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << failures << " test(s) failed\n";
    return failures == 0 ? 0 : 1;
}
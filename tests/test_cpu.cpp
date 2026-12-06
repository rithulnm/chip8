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
        cpu.memory[0x200] = 0x23;
        cpu.memory[0x201] = 0x45;
        cpu.memory[0x345] = 0x00;
        cpu.memory[0x346] = 0xEE;
        cpu.romEnd = 0x347;
        cpu.pc = 0x200;

        executeInstruction(cpu);
        executeInstruction(cpu);

        check("Call-Return Pairing PC", 0x202, cpu.pc);
        check("Call-Return Pairing SP", 0, cpu.sp);
        std::cout << "\n";
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x00EE);
        cpu.sp = 0;
        bool result = executeInstruction(cpu);
        check("Empty Stack Return Rejected", false, result);
        check("SP Unchanged After Underflow", 0, cpu.sp);
        std::cout << "\n";
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0x2345);
        cpu.sp = STACK_SIZE;
        bool result = executeInstruction(cpu);
        check("Full Stack Call Rejected", false, result);
        check("SP Unchanged After Overflow", STACK_SIZE, cpu.sp);
        std::cout << "\n";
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
        
        cpu.romEnd = 0x369;
        cpu.pc = 0x200;

        executeInstruction(cpu);
        executeInstruction(cpu);
        executeInstruction(cpu);
        executeInstruction(cpu);

        check("Nested Calls Restore PC", 0x202, cpu.pc);
        check("Nested Calls Restore SP", 0, cpu.sp);
        check("Nested Calls Stack Order", 0x202, cpu.stack[0]);
        std::cout << "\n";
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";


    std::cout << "3XNN and 4XNN\n";
    {
        CPU cpu;
        cpu.V[0xA] = 0xA;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x3A0A);
        executeInstruction(cpu);
        check("Equal -> Skip ", 0x204, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0x09;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x3A0A);
        executeInstruction(cpu);
        check("Not Equal -> No Skip ", 0x202, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0x09;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x4A0A);
        executeInstruction(cpu);
        check("Not Equal -> Skip ", 0x204, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0xA;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x4A0A);
        executeInstruction(cpu);
        check("Equal -> No Skip ", 0x202, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0xA;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x3F0A);
        executeInstruction(cpu);
        check("VF as Source(3NNN) ", 0x204, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0xA;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x4F0A);
        executeInstruction(cpu);
        check("VF as Source(4NNN) ", 0x202, cpu.pc);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "5XY0 and 9XY0\n";

    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x05;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x5AB0);
        executeInstruction(cpu);
        check("Equal Reg-> Skip ", 0x204, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x06;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x5AB0);
        executeInstruction(cpu);
        check("UnEqual Reg-> No Skip ", 0x202, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x06;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x9AB0);
        executeInstruction(cpu);
        check("UnEqual Reg-> Skip ", 0x204, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0x05;
        cpu.V[0xB] = 0x05;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x9AB0);
        executeInstruction(cpu);
        check("Equal Reg-> No Skip ", 0x202, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0x05;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x5FF0);
        executeInstruction(cpu);
        check("X and Y both VF ", 0x204, cpu.pc);
    }

    {
        CPU cpu;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x5AB1);
        bool result = executeInstruction(cpu);
        check("X and Y both VF ", false, result);
    }

    {
        CPU cpu;
        cpu.pc = 0x200;
        loadInstruction(cpu, 0x9AB1);
        bool result = executeInstruction(cpu);
        check("X and Y both VF ", false, result);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";


    std::cout << "ANNN\n";

    {
        CPU cpu;
        loadInstruction(cpu, 0xA345);
        executeInstruction(cpu);
        check("Normal Address", 0x345, cpu.I);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0xA000);
        executeInstruction(cpu);
        check("Zero Address", 0x000, cpu.I);
    }

    {
        CPU cpu;
        loadInstruction(cpu, 0xAFFF);
        executeInstruction(cpu);
        check("Zero Address", 0xFFF, cpu.I);
    }


    std::cout << "------------------------------------------------------------------------------------------------\n";


    std::cout << "BNNN\n";

    {
        CPU cpu;
        cpu.V[0x0] = 0xA;
        loadInstruction(cpu, 0xB300);
        executeInstruction(cpu);
        check("Normal offset", 0x30A, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0x0] = 0x0;
        loadInstruction(cpu, 0xB300);
        executeInstruction(cpu);
        check("Zero offset", 0x300, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0x0] = 0xFF;
        loadInstruction(cpu, 0xBFFF);
        executeInstruction(cpu);
        check("Max offset", 0x10FE, cpu.pc);
    }



    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "8XY0\n";

    {
        CPU cpu;
        cpu.V[0xA] = 42;
        cpu.V[0xB] = 99;
        loadInstruction(cpu, 0x8AB0);
        executeInstruction(cpu);
        check("Normal Assignment", 99, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 42;
        loadInstruction(cpu, 0x8AA0);
        executeInstruction(cpu);
        check("X Equals Y", 42, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 42;
        cpu.V[0xA] = 99;
        loadInstruction(cpu, 0x8AF0);
        executeInstruction(cpu);
        check("Y Is VF", 42, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 42;
        loadInstruction(cpu, 0x8FA0);
        executeInstruction(cpu);
        check("X Is VF", 42, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "8XY1, 8XY2 and 8XY3\n";

    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        loadInstruction(cpu, 0x8AB1);
        executeInstruction(cpu);
        check("OR", 0b11101110, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        loadInstruction(cpu, 0x8AB2);
        executeInstruction(cpu);
        check("AND", 0b10001000, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        loadInstruction(cpu, 0x8AB3);
        executeInstruction(cpu);
        check("XOR", 0b01100110, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0;
        cpu.V[0xB] = 0;
        loadInstruction(cpu, 0x8AB1);
        executeInstruction(cpu);
        check("OR With Zero Operands", 0, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 255;
        cpu.V[0xB] = 255;
        loadInstruction(cpu, 0x8AB2);
        executeInstruction(cpu);
        check("AND With Maximum Operands", 255, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 255;
        cpu.V[0xB] = 255;
        loadInstruction(cpu, 0x8AB3);
        executeInstruction(cpu);
        check("XOR With Equal Maximum Operands", 0, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b10101010;
        loadInstruction(cpu, 0x8AA1);
        executeInstruction(cpu);
        check("X Equals Y OR", 0b10101010, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        cpu.V[0xF] = 77;
        loadInstruction(cpu, 0x8AB1);
        executeInstruction(cpu);
        check("Bitwise Operation Leaves VF Unchanged", 77, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0b10101010;
        cpu.V[0xB] = 0b11001100;
        loadInstruction(cpu, 0x8FB1);
        executeInstruction(cpu);
        check("Bitwise Destination Is VF", 0b11101110, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "8XY4\n";

    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xB] = 20;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("Normal Addition Result", 30, cpu.V[0xA]);
        check("Normal Addition Carry", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 200;
        cpu.V[0xB] = 100;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("Addition Carry Result", 44, cpu.V[0xA]);
        check("Addition Carry Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 255;
        cpu.V[0xB] = 1;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("Maximum Overflow Result", 0, cpu.V[0xA]);
        check("Maximum Overflow Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0;
        cpu.V[0xB] = 0;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("Zero Addition Result", 0, cpu.V[0xA]);
        check("Zero Addition Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 100;
        cpu.V[0xB] = 0;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("Adding Zero Result", 100, cpu.V[0xA]);
        check("Adding Zero Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 255;
        cpu.V[0xB] = 255;
        loadInstruction(cpu, 0x8AB4);
        executeInstruction(cpu);
        check("Maximum Operands Result", 254, cpu.V[0xA]);
        check("Maximum Operands Carry", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 10;
        loadInstruction(cpu, 0x8AA4);
        executeInstruction(cpu);
        check("X Equals Y Addition Result", 20, cpu.V[0xA]);
        check("X Equals Y Addition Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 200;
        cpu.V[0xA] = 100;
        loadInstruction(cpu, 0x8FA4);
        executeInstruction(cpu);
        check("X Is VF Flag-Last Convention", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xF] = 20;
        loadInstruction(cpu, 0x8AF4);
        executeInstruction(cpu);
        check("Y Is VF Addition Result", 30, cpu.V[0xA]);
        check("Y Is VF Addition Carry", 0, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "8XY5\n";

    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xB] = 3;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("No Borrow Result", 7, cpu.V[0xA]);
        check("No Borrow Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 3;
        cpu.V[0xB] = 10;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("Borrow Result", 249, cpu.V[0xA]);
        check("Borrow Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 5;
        cpu.V[0xB] = 5;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("Equal Operands Result", 0, cpu.V[0xA]);
        check("Equal Operands No Borrow Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0;
        cpu.V[0xB] = 1;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("Underflow Result", 255, cpu.V[0xA]);
        check("Underflow Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 255;
        cpu.V[0xB] = 1;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("Large Minus Small Result", 254, cpu.V[0xA]);
        check("Large Minus Small Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 100;
        cpu.V[0xB] = 0;
        loadInstruction(cpu, 0x8AB5);
        executeInstruction(cpu);
        check("Subtract Zero Result", 100, cpu.V[0xA]);
        check("Subtract Zero Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 5;
        loadInstruction(cpu, 0x8AA5);
        executeInstruction(cpu);
        check("X Equals Y Subtraction Result", 0, cpu.V[0xA]);
        check("X Equals Y Subtraction Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 10;
        cpu.V[0xA] = 3;
        loadInstruction(cpu, 0x8FA5);
        executeInstruction(cpu);
        check("X Is VF Flag-Last Convention", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xF] = 3;
        loadInstruction(cpu, 0x8AF5);
        executeInstruction(cpu);
        check("Y Is VF Subtraction Result", 7, cpu.V[0xA]);
        check("Y Is VF Subtraction Flag", 1, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "8XY7\n";

    {
        CPU cpu;
        cpu.V[0xA] = 3;
        cpu.V[0xB] = 10;
        loadInstruction(cpu, 0x8AB7);
        executeInstruction(cpu);
        check("Reverse Subtraction No Borrow Result", 7, cpu.V[0xA]);
        check("Reverse Subtraction No Borrow Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 10;
        cpu.V[0xB] = 3;
        loadInstruction(cpu, 0x8AB7);
        executeInstruction(cpu);
        check("Reverse Subtraction Borrow Result", 249, cpu.V[0xA]);
        check("Reverse Subtraction Borrow Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 5;
        cpu.V[0xB] = 5;
        loadInstruction(cpu, 0x8AB7);
        executeInstruction(cpu);
        check("Reverse Subtraction Equal Result", 0, cpu.V[0xA]);
        check("Reverse Subtraction Equal Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 1;
        cpu.V[0xB] = 0;
        loadInstruction(cpu, 0x8AB7);
        executeInstruction(cpu);
        check("Reverse Subtraction Underflow Result", 255, cpu.V[0xA]);
        check("Reverse Subtraction Underflow Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 1;
        cpu.V[0xB] = 255;
        loadInstruction(cpu, 0x8AB7);
        executeInstruction(cpu);
        check("Reverse Subtraction Large Minus Small Result", 254, cpu.V[0xA]);
        check("Reverse Subtraction Large Minus Small Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 5;
        loadInstruction(cpu, 0x8AA7);
        executeInstruction(cpu);
        check("X Equals Y Reverse Subtraction Result", 0, cpu.V[0xA]);
        check("X Equals Y Reverse Subtraction Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 3;
        cpu.V[0xA] = 10;
        loadInstruction(cpu, 0x8FA7);
        executeInstruction(cpu);
        check("X Is VF Reverse Subtraction Flag-Last", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 3;
        cpu.V[0xF] = 10;
        loadInstruction(cpu, 0x8AF7);
        executeInstruction(cpu);
        check("Y Is VF Reverse Subtraction Result", 7, cpu.V[0xA]);
        check("Y Is VF Reverse Subtraction Flag", 1, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "8XY6\n";

    {
        CPU cpu;
        cpu.V[0xA] = 0b00000010;
        loadInstruction(cpu, 0x8AA6);
        executeInstruction(cpu);
        check("Shift Right", 0b00000001, cpu.V[0xA]);
        check("Shift Right Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b00000011;
        loadInstruction(cpu, 0x8AA6);
        executeInstruction(cpu);
        check("Shift Right Bit Out", 0b00000001, cpu.V[0xA]);
        check("Shift Right Bit Out Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b10000000;
        loadInstruction(cpu, 0x8AA6);
        executeInstruction(cpu);
        check("Shift Right High Bit", 0b01000000, cpu.V[0xA]);
        check("Shift Right High Bit Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b00000001;
        loadInstruction(cpu, 0x8AA6);
        executeInstruction(cpu);
        check("Shift Right Lowest Bit", 0, cpu.V[0xA]);
        check("Shift Right Lowest Bit Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0;
        loadInstruction(cpu, 0x8AA6);
        executeInstruction(cpu);
        check("Shift Right Zero", 0, cpu.V[0xA]);
        check("Shift Right Zero Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0b00000011;
        loadInstruction(cpu, 0x8FA6);
        executeInstruction(cpu);
        check("Shift Right X Is VF Flag-Last", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b00000011;
        loadInstruction(cpu, 0x8AA6);
        executeInstruction(cpu);
        check("Shift Right X Equals Y", 0b00000001, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b00000100;
        cpu.V[0xB] = 0b00000011;
        loadInstruction(cpu, 0x8AB6);
        executeInstruction(cpu);
        check("Modern VX Shift Convention", 0b00000010, cpu.V[0xA]);
        check("Modern VX Shift Flag", 0, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "8XYE\n";

    {
        CPU cpu;
        cpu.V[0xA] = 0b00000001;
        loadInstruction(cpu, 0x8AAE);
        executeInstruction(cpu);
        check("Shift Left", 0b00000010, cpu.V[0xA]);
        check("Shift Left Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b10000000;
        loadInstruction(cpu, 0x8AAE);
        executeInstruction(cpu);
        check("Shift Left High Bit Out", 0, cpu.V[0xA]);
        check("Shift Left High Bit Out Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b01000000;
        loadInstruction(cpu, 0x8AAE);
        executeInstruction(cpu);
        check("Shift Left Normal", 0b10000000, cpu.V[0xA]);
        check("Shift Left Normal Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b11111111;
        loadInstruction(cpu, 0x8AAE);
        executeInstruction(cpu);
        check("Shift Left Maximum", 0b11111110, cpu.V[0xA]);
        check("Shift Left Maximum Flag", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0;
        loadInstruction(cpu, 0x8AAE);
        executeInstruction(cpu);
        check("Shift Left Zero", 0, cpu.V[0xA]);
        check("Shift Left Zero Flag", 0, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0b10000000;
        loadInstruction(cpu, 0x8FAE);
        executeInstruction(cpu);
        check("Shift Left X Is VF Flag-Last", 1, cpu.V[0xF]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b00000011;
        loadInstruction(cpu, 0x8AAE);
        executeInstruction(cpu);
        check("Shift Left X Equals Y", 0b00000110, cpu.V[0xA]);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0b01000000;
        cpu.V[0xB] = 0b00000011;
        loadInstruction(cpu, 0x8ABE);
        executeInstruction(cpu);
        check("Modern VX Shift Convention", 0b10000000, cpu.V[0xA]);
        check("Modern VX Shift Flag", 0, cpu.V[0xF]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << "CXNN\n";

    {
        CPU cpu;
        bool allZero = true;
        for (int i = 0; i < 100; i++) {
            cpu.V[0xA] = 123;
            loadInstruction(cpu, 0xCA00);
            executeInstruction(cpu);
            if (cpu.V[0xA] != 0) allZero = false;
        }
        check("AND With Zero Always Produces Zero", true, allZero);
    }

    {
        CPU cpu;
        bool inByteRange = true;
        for (int i = 0; i < 100; i++) {
            loadInstruction(cpu, 0xCAFF);
            executeInstruction(cpu);
            if (cpu.V[0xA] < 0 || cpu.V[0xA] > 255) inByteRange = false;
        }
        check("Random Result Is A Byte", true, inByteRange);
    }

    {
        CPU cpu;
        bool upperNibbleZero = true;
        for (int i = 0; i < 100; i++) {
            loadInstruction(cpu, 0xCA0F);
            executeInstruction(cpu);
            if ((cpu.V[0xA] & 0xF0) != 0) upperNibbleZero = false;
        }
        check("Lower Nibble Mask", true, upperNibbleZero);
    }

    {
        CPU cpu;
        bool lowerNibbleZero = true;
        for (int i = 0; i < 100; i++) {
            loadInstruction(cpu, 0xCAF0);
            executeInstruction(cpu);
            if ((cpu.V[0xA] & 0x0F) != 0) lowerNibbleZero = false;
        }
        check("Upper Nibble Mask", true, lowerNibbleZero);
    }

    {
        CPU cpu;
        bool arbitraryMask = true;
        for (int i = 0; i < 100; i++) {
            loadInstruction(cpu, 0xCAAA);
            executeInstruction(cpu);
            if ((cpu.V[0xA] & static_cast<std::uint8_t>(~0xAA)) != 0) arbitraryMask = false;
        }
        check("Arbitrary Mask", true, arbitraryMask);
    }

    {
        CPU cpu;
        bool otherRegistersUnchanged = true;
        for (int reg = 0; reg < 16; reg++) {
            cpu.V[reg] = 0x5A;
        }
        for (int i = 0; i < 100; i++) {
            loadInstruction(cpu, 0xCA0F);
            executeInstruction(cpu);
            for (int reg = 0; reg < 16; reg++) {
                if (reg != 0xA && cpu.V[reg] != 0x5A) otherRegistersUnchanged = false;
            }
        }
        check("Other Registers Remain Unchanged", true, otherRegistersUnchanged);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";

    std::cout << failures << " test(s) failed\n";
    return failures == 0 ? 0 : 1;
}
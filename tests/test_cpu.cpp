#include "cpu.hpp"
#include <iostream>

static int failures = 0;

static void testFX0A();
static void testFX0AExecution();
static void testFX29();
static void testFX33();
static void testFX55();
static void testFX65();
static void testFontInitialization();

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
        cpu.V[0x3] = 0xA;
        loadInstruction(cpu, 0xB300);
        executeInstruction(cpu);
        check("Normal offset", 0x30A, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0x3] = 0x0;
        loadInstruction(cpu, 0xB300);
        executeInstruction(cpu);
        check("Zero offset", 0x300, cpu.pc);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0xFF;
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

    {
        CPU cpu1;
        CPU cpu2;

        cpu1.rng.reset(12345);
        cpu2.rng.reset(12345);

        loadInstruction(cpu1, 0xCAFF);
        loadInstruction(cpu2, 0xCAFF);

        executeInstruction(cpu1);
        executeInstruction(cpu2);

        check("Same seed produces same CXNN result",
            cpu1.V[0xA], cpu2.V[0xA]);
    }

    {
        CPU cpu;
        cpu.rng.reset(12345);

        Xorshift32 expectedRng(12345);
        std::uint8_t expected = expectedRng.nextByte() & 0x0F;

        loadInstruction(cpu, 0xCA0F);
        executeInstruction(cpu);

        check("CXNN uses RNG nextByte with mask",
            expected, cpu.V[0xA]);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";


    std::cout << "\n\nFXNN\nTimerTests\n";

    std::cout << "FX07\n";
    {
        CPU cpu;
        cpu.delayTimer = 120;
        loadInstruction(cpu, 0xF507);
        executeInstruction(cpu);
        check("Normal Value", 120, cpu.V[0x05]);
    }

    {
        CPU cpu;
        cpu.delayTimer = 120;
        loadInstruction(cpu, 0xF307);
        executeInstruction(cpu);
        check("Setting Value", 120, cpu.V[0x03]);
    }

    {
        CPU cpu;
        cpu.delayTimer = 75;
        loadInstruction(cpu, 0xF207);
        executeInstruction(cpu);
        check("No Modify", 75, cpu.delayTimer);
    }

    std::cout << "\nFX15\n";
    {
        CPU cpu;
        cpu.V[0x05] = 120;
        loadInstruction(cpu, 0xF515);
        executeInstruction(cpu);
        check("Normal Value", 120, cpu.delayTimer);
    }

    {
        CPU cpu;
        cpu.V[0x03] = 0;
        loadInstruction(cpu, 0xF315);
        executeInstruction(cpu);
        check("Zero Value", 0, cpu.delayTimer);
    }

    {
        CPU cpu;
        cpu.V[0x07] = 200;
        loadInstruction(cpu, 0xF715);
        executeInstruction(cpu);
        check("No Modify", 200, cpu.V[7]);
    }

    std::cout << "\nFX18\n";
    {
        CPU cpu;
        cpu.V[0x05] = 60;
        loadInstruction(cpu, 0xF518);
        executeInstruction(cpu);
        check("Normal Value", 60, cpu.soundTimer);
    }

    {
        CPU cpu;
        cpu.V[0x03] = 0;
        loadInstruction(cpu, 0xF318);
        executeInstruction(cpu);
        check("Zero Value", 0, cpu.soundTimer);
    }

    {
        CPU cpu;
        cpu.V[0x07] = 180;
        loadInstruction(cpu, 0xF718);
        executeInstruction(cpu);
        check("No Modify", 180, cpu.V[7]);
    }

    std::cout << "\ntickTimer()\n";
    {
        CPU cpu;
        cpu.delayTimer = 10;
        tickTimers(cpu);
        check("Delay decrements", 9, cpu.delayTimer);
    }

    {
        CPU cpu;
        cpu.soundTimer = 5;
        tickTimers(cpu);
        check("Sound decrements", 4, cpu.soundTimer);
    }

    {
        CPU cpu;
        cpu.delayTimer = 10;
        cpu.soundTimer = 10;
        tickTimers(cpu);
        check("Both ->Delay decrements", 9, cpu.delayTimer);
        check("Both ->Sound decrements", 9, cpu.soundTimer);
    }

    {
        CPU cpu;
        cpu.delayTimer = 0;
        cpu.soundTimer = 0;
        tickTimers(cpu);
        check("Both Zero ->Delay decrements", 0, cpu.delayTimer);
        check("Both Zero->Sound decrements", 0, cpu.soundTimer);
    }

    {
        CPU cpu;
        cpu.delayTimer = 1;
        tickTimers(cpu);
        check("Delay decrements 1", 0, cpu.delayTimer);
        check("Delay decrements 2", 0, cpu.delayTimer);
    }

    {
        CPU cpu;
        cpu.soundTimer = 1;
        tickTimers(cpu);
        check("Sound decrements 1", 0, cpu.soundTimer);
        check("Sound decrements 2", 0, cpu.soundTimer);
    }

    testFX0A();
    testFX0AExecution();

    std::cout << "\nFX29\n";
    {
        CPU cpu;
        cpu.V[0x0] = 0x0;
        loadInstruction(cpu, 0xF029);
        executeInstruction(cpu);
        check("First Font Char", 0x050, cpu.I);
    }

    {
        CPU cpu;
        cpu.V[0x1] = 0x1;
        loadInstruction(cpu, 0xF129);
        executeInstruction(cpu);
        check("Second Font Char", 0x055, cpu.I);
    }

    {
        CPU cpu;
        cpu.V[0x5] = 0x5;
        loadInstruction(cpu, 0xF529);
        executeInstruction(cpu);
        check("First Font Char", 0x069, cpu.I);
    }

    {
        CPU cpu;
        cpu.V[0xA] = 0xA;
        loadInstruction(cpu, 0xFA29);
        executeInstruction(cpu);
        check("First Font Char", 0x082, cpu.I);
    }

    {
        CPU cpu;
        cpu.V[0xF] = 0xF;
        loadInstruction(cpu, 0xFF29);
        executeInstruction(cpu);
        check("First Font Char", 0x09B, cpu.I);
    }

    testFX29();
    testFX33();
    testFX55();
    testFX65();
    testFontInitialization();


    std::cout << "------------------------------------------------------------------------------------------------\n";


    std::cout << failures << " test(s) failed\n";
    return failures == 0 ? 0 : 1;
}


static void testFX0A() {
    std::cout << "\nFX0A\n";

    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 1;
        cpu.V[1] = 42;

        handleKeyPress(cpu);

        check("No key pressed - still waiting", 1, cpu.waitingForKey);
        check("No key pressed - register unchanged", 42, cpu.V[1]);
    }

    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 1;
        cpu.keyPressed[5] = true;

        handleKeyPress(cpu);

        check("Stores pressed key", 5, cpu.V[1]);
        check("Stops waiting after key press", 0, cpu.waitingForKey);
        check("Consumes key press event", 0, cpu.keyPressed[5]);
    }

    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 2;
        cpu.keys[5] = true;
        cpu.keyPressed[5] = true;

        handleKeyPress(cpu);

        check("Held key state preserved", 1, cpu.keys[5]);
    }

    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 3;
        cpu.V[1] = 10;
        cpu.V[2] = 20;
        cpu.V[3] = 30;
        cpu.keyPressed[7] = true;

        handleKeyPress(cpu);

        check("Correct destination register", 7, cpu.V[3]);
        check("Other register 1 unchanged", 10, cpu.V[1]);
        check("Other register 2 unchanged", 20, cpu.V[2]);
    }

    {
        CPU cpu;
        cpu.waitingForKey = false;
        cpu.keyRegister = 1;
        cpu.keyPressed[5] = true;

        handleKeyPress(cpu);

        check("Does nothing when not waiting", 0, cpu.V[1]);
        check("Does not consume key when not waiting", 1, cpu.keyPressed[5]);
    }

    {
        CPU cpu;
        cpu.waitingForKey = true;
        cpu.keyRegister = 1;
        cpu.keyPressed[3] = true;
        cpu.keyPressed[5] = true;

        handleKeyPress(cpu);

        check("Chooses lowest pressed key", 3, cpu.V[1]);
        check("Consumes selected key", 0, cpu.keyPressed[3]);
        check("Leaves other key event", 1, cpu.keyPressed[5]);
    }
}

static void testFX0AExecution() {
    std::cout << "\nFX0A Execution\n";

    {
        CPU cpu;
        loadInstruction(cpu, 0xF10A);

        bool result = executeInstruction(cpu);

        check("FX0A executes successfully", 1, result);
        check("Enters waiting state", 1, cpu.waitingForKey);
        check("Stores destination register", 1, cpu.keyRegister);
        check("PC advances past FX0A", PROGRAM_START + 2, cpu.pc);
    }

    {
        CPU cpu;
        cpu.keyPressed[5] = true;
        loadInstruction(cpu, 0xF10A);

        executeInstruction(cpu);

        check("Clears stale key press", 0, cpu.keyPressed[5]);
        check("Still waiting after stale key", 1, cpu.waitingForKey);
    }

    std::cout << "------------------------------------------------------------------------------------------------\n";
}

static void testFX29() {
    CPU cpu;

    loadInstruction(cpu, 0xF029);
    cpu.V[0] = 0;
    executeInstruction(cpu);
    check("FX29 digit 0", 0x050, cpu.I);

    loadInstruction(cpu, 0xF129);
    cpu.V[1] = 1;
    executeInstruction(cpu);
    check("FX29 digit 1", 0x055, cpu.I);

    loadInstruction(cpu, 0xF529);
    cpu.V[5] = 5;
    executeInstruction(cpu);
    check("FX29 digit 5", 0x069, cpu.I);

    loadInstruction(cpu, 0xFA29);
    cpu.V[0xA] = 10;
    executeInstruction(cpu);
    check("FX29 digit A", 0x082, cpu.I);

    loadInstruction(cpu, 0xFF29);
    cpu.V[0xF] = 15;
    executeInstruction(cpu);
    check("FX29 digit F", 0x09B, cpu.I);

    loadInstruction(cpu, 0xF229);
    cpu.V[2] = 16;
    bool result = executeInstruction(cpu);
    check("FX29 masks value to hexadecimal digit", 1, result);
    check("FX29 masked font address", 0x050, cpu.I);
}

static void testFX33() {
    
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

    check("FX33 maximum hundreds", 2, cpu.memory[0x300]);
    check("FX33 maximum tens", 5, cpu.memory[0x301]);
    check("FX33 maximum ones", 5, cpu.memory[0x302]);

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
    check("FX33 last valid memory location", 1, executeInstruction(cpu));
    check("FX33 writes last valid byte", 3, cpu.memory[MEMORY_SIZE - 1]);

    loadInstruction(cpu, 0xF333);
    cpu.I = MEMORY_SIZE - 2;
    check("FX33 rejects out of bounds", 0, executeInstruction(cpu));
}

static void testFX55() {
    CPU cpu;

    loadInstruction(cpu, 0xF255);
    cpu.I = 0x300;

    cpu.V[0] = 10;
    cpu.V[1] = 20;
    cpu.V[2] = 30;

    check("FX55 executes", 1, executeInstruction(cpu));

    check("FX55 stores V0", 10, cpu.memory[0x300]);
    check("FX55 stores V1", 20, cpu.memory[0x301]);
    check("FX55 stores VX", 30, cpu.memory[0x302]);

    check("FX55 leaves I unchanged", 0x300, cpu.I);

    loadInstruction(cpu, 0xF055);
    cpu.I = MEMORY_SIZE - 1;
    cpu.V[0] = 99;

    check("FX55 stores at final memory byte", 1, executeInstruction(cpu));
    check("FX55 final byte value", 99, cpu.memory[MEMORY_SIZE - 1]);

    loadInstruction(cpu, 0xF155);
    cpu.I = MEMORY_SIZE - 1;

    check("FX55 rejects out of bounds", 0, executeInstruction(cpu));
}

static void testFX65() {
    CPU cpu;

    loadInstruction(cpu, 0xF265);
    cpu.I = 0x300;

    cpu.memory[0x300] = 10;
    cpu.memory[0x301] = 20;
    cpu.memory[0x302] = 30;

    check("FX65 executes", 1, executeInstruction(cpu));

    check("FX65 loads V0", 10, cpu.V[0]);
    check("FX65 loads V1", 20, cpu.V[1]);
    check("FX65 loads VX", 30, cpu.V[2]);

    check("FX65 leaves I unchanged", 0x300, cpu.I);

    loadInstruction(cpu, 0xF065);
    cpu.I = MEMORY_SIZE - 1;
    cpu.memory[MEMORY_SIZE - 1] = 77;

    check("FX65 loads from final memory byte", 1, executeInstruction(cpu));
    check("FX65 final register value", 77, cpu.V[0]);

    loadInstruction(cpu, 0xF165);
    cpu.I = MEMORY_SIZE - 1;

    check("FX65 rejects out of bounds", 0, executeInstruction(cpu));
}

static void testFontInitialization() {
    CPU cpu;

    check("Font first byte", 0xF0, cpu.memory[FONT_START]);
    check("Font second byte", 0x90, cpu.memory[FONT_START + 1]);

    check("Font last character first byte",
          0xF0, cpu.memory[FONT_START + 75]);

    check("Font last character last byte",
          0x80, cpu.memory[FONT_START + 79]);

    check("Memory before font remains zero",
          0, cpu.memory[FONT_START - 1]);

    check("Memory after font remains zero",
          0, cpu.memory[FONT_START + 80]);
}
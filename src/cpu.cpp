#include "cpu.hpp"
#include "fonts.hpp"

#include <fstream>
#include <iostream>

namespace {
    void drawSprite(CPU& cpu, std::uint8_t x, std::uint8_t y, std::uint8_t n){
        for (int i=0; i<n; i++){   
            std::uint8_t val = cpu.memory[cpu.I + i];
            
            for (int pos = 7; pos >= 0; pos--){
                int screenX = x + (7 - pos);
                int screenY = y + i;

                if (cpu.quirks.clipSprites) {
                    if (screenX >= WIDTH || screenY >= HEIGHT) continue;
                }
                else {
                    screenX %= WIDTH;
                    screenY %= HEIGHT;
                }

                std::uint8_t spriteBit = (val >> pos) & 1;
        
                if (spriteBit == 1 && cpu.disp[screenY][screenX] == 1) {
                    cpu.V[0xF] = 1;
                }

                cpu.disp[screenY][screenX] ^= spriteBit;
            }
        }
    }

    bool execute0xF(CPU& cpu, std::uint8_t x, std::uint8_t nn){
        if (nn == 0x07){
            cpu.V[x] = cpu.delayTimer;
        }
        else if (nn == 0x15){
                cpu.delayTimer = cpu.V[x];
        }
        else if (nn == 0x18){
                cpu.soundTimer = cpu.V[x];
        }
        else if (nn == 0x1E){
            cpu.I += cpu.V[x];
        }
        else if (nn == 0x0A){
            cpu.keyPressed.fill(false);
            cpu.waitingForKey = true;
            cpu.keyLatched = false;
            cpu.keyRegister = x;
        }
        else if (nn == 0x29){
            cpu.I = FONT_START + ((cpu.V[x] & 0x0F) * 5);
        }
        else if (nn == 0x33){
            if (cpu.I > MEMORY_SIZE - 3){
                cpu.fault = CPUFault::MemoryOutOfRange;
                return false;
            }

            std::uint8_t n = cpu.V[x];

            cpu.memoryWrites.push_back(cpu.I);
            cpu.memory[cpu.I] = n / 100;

            cpu.memoryWrites.push_back(cpu.I + 1);
            cpu.memory[cpu.I + 1] = (n / 10) % 10;

            cpu.memoryWrites.push_back(cpu.I + 2);
            cpu.memory[cpu.I + 2] = n % 10;
        }
        else if (nn == 0x55) {
            if (cpu.I + x >= MEMORY_SIZE){
                cpu.fault = CPUFault::MemoryOutOfRange;
                return false;
            }

            for (int i = 0; i <= x; i++) {
                cpu.memoryWrites.push_back(cpu.I + i);
                cpu.memory[cpu.I + i] = cpu.V[i];
            }
            if (cpu.quirks.loadStoreIncrementsI) {
                cpu.I += x + 1;
            }
        }
        else if (nn == 0x65) {
            if (cpu.I + x >= MEMORY_SIZE){
                cpu.fault = CPUFault::MemoryOutOfRange;
                return false;
            }

            for (int i = 0; i <= x; i++) {
                cpu.V[i] = cpu.memory[cpu.I + i];
            }
            if (cpu.quirks.loadStoreIncrementsI) {
                cpu.I += x + 1;
            }
        }
        else{
            cpu.fault = CPUFault::UnknownOpcode;
            return false;
        }
        return true;
    }
}

bool resetCPU(CPU& cpu, const char* filename) {
    cpu.romSize = 0;
    cpu.rng.reset(cpu.initialSeed);
    cpu.fault = CPUFault::None;
    cpu.V.fill(0);
    cpu.pc = PROGRAM_START;
    cpu.I = 0;
    cpu.stack.fill(0);
    cpu.sp = 0;

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            cpu.disp[y][x] = 0;
        }
    }

    cpu.delayTimer = 0;
    cpu.soundTimer = 0;
    cpu.cyclesInFrame = 0;

    cpu.keys.fill(false);
    cpu.keyPressed.fill(false);
    cpu.waitingForKey = false;
    cpu.keyLatched = false;
    cpu.latchedKey = 0;
    cpu.keyRegister = 0;

    cpu.drawReady = false;
    cpu.drawWaiting = false;

    cpu.memory.fill(0);
    cpu.memoryWrites.clear();

    for (size_t i = 0; i < FONT_SIZE; i++) {
        cpu.memory[FONT_START + i] = FONT[i];
    }

    return loadROM(cpu, filename);
}

bool loadROM(CPU& cpu, const char* filename){
    std::ifstream fin(filename, std::ios::binary);

    if (!fin) {
        std::cout << "Failed to open ROM\n";
        return false;
    }

    fin.read(reinterpret_cast<char*>(&cpu.memory[PROGRAM_START]), MEMORY_SIZE - PROGRAM_START);

    std::streamsize bytesRead = fin.gcount();
    
    if (fin.peek() != EOF) {
        std::cout << "ROM is too large to fit in memory\n";
        return false;
    }

    if (bytesRead == 0) {
        std::cout << "ROM is empty\n";
        return false;
    }

    cpu.romSize = static_cast<std::uint16_t>(bytesRead);
    std::cout << "ROM loaded: " << bytesRead << " bytes\n";
    
    return true;
}

bool executeInstruction(CPU& cpu){
    cpu.memoryWrites.clear();

    if (cpu.pc >= MEMORY_SIZE - 1) {
        cpu.fault = CPUFault::PCOutOfRange;
        return false;
    }

    std::uint16_t opcode = (cpu.memory[cpu.pc] << 8) | cpu.memory[cpu.pc + 1];

    std::uint8_t family = (opcode & 0xF000) >> 12;

    if (family == 0xD && cpu.quirks.displayWait && !cpu.drawReady) {
        cpu.drawWaiting = true;
        return true;
    }

    cpu.pc += 2;

    std::uint8_t X = (opcode & 0x0F00) >> 8;
    std::uint8_t Y = (opcode & 0x00F0) >> 4;
    std::uint8_t N = (opcode & 0x000F);

    std::uint8_t NN = opcode & 0x00FF;
    std::uint16_t NNN = opcode & 0x0FFF;


    switch(family){

        case 0x0:{
            if (opcode == 0x00E0){
                for (int y = 0; y < HEIGHT; y++){
                    for (int x = 0; x < WIDTH; x++){
                        cpu.disp[y][x] = 0;
                    }
                }
            }

            else if (opcode == 0x00EE) {
                if (cpu.sp == 0) {
                    cpu.fault = CPUFault::StackUnderflow;
                    return false;
                }
                cpu.pc = cpu.stack[--cpu.sp];
            }
            else {
                //ignore 0NNN instructions
            }
            break;
        }

        case 0x1:{
            cpu.pc = NNN;
            break;
        }

        case 0x2:{
            if (cpu.sp >= cpu.stack.size()){
                cpu.fault = CPUFault::StackOverflow;
                return false;
            }

            cpu.stack[cpu.sp++] = cpu.pc;
            cpu.pc = NNN;
            break;
        }

        case 0x3:{
            if (cpu.V[X] == NN) cpu.pc += 2;
            break;
        }
        
        case 0x4:{
            if (cpu.V[X] != NN) cpu.pc += 2;
            break;
        }

        case 0x5:{
            if (N != 0) {
                cpu.fault = CPUFault::UnknownOpcode;
                return false;
            }
            if (cpu.V[X] == cpu.V[Y]) cpu.pc +=2;
            break;
        }

        case 0x6:{
            cpu.V[X] = NN;
            break;
        }

        case 0x7:{
            cpu.V[X] += NN;
            break;
        }

        case 0x8:{
            switch (N){
                case 0:{
                    cpu.V[X] = cpu.V[Y];
                    break;
                }
                case 1:{
                    cpu.V[X] |= cpu.V[Y];
                    if (cpu.quirks.logicResetsVF) {
                        cpu.V[0xF] = 0;
                    }
                    break;
                }
                case 2:{
                    cpu.V[X] &= cpu.V[Y];
                    if (cpu.quirks.logicResetsVF) {
                        cpu.V[0xF] = 0;
                    }
                    break;
                }
                case 3:{
                    cpu.V[X] ^= cpu.V[Y];
                    if (cpu.quirks.logicResetsVF) {
                        cpu.V[0xF] = 0;
                    }
                    break;
                }
                case 4:{
                    std::uint16_t sum = cpu.V[X] + cpu.V[Y];
                    std::uint8_t result = sum & 0xFF;
                    std::uint8_t carry = sum > 0xFF;

                    cpu.V[X] = result;
                    cpu.V[0xF] = carry;
                    break;
                }
                case 5:{
                    std::uint8_t result = cpu.V[X] - cpu.V[Y];
                    std::uint8_t carry = cpu.V[X] >= cpu.V[Y];

                    cpu.V[X] = result;
                    cpu.V[0xF] = carry;
                    break;
                }
                case 6:{
                    if (cpu.quirks.shiftUsesVY) cpu.V[X] = cpu.V[Y];
                    std::uint8_t value = cpu.V[X];

                    cpu.V[X] = value >> 1;
                    cpu.V[0xF] = (value & 0b0000'0001);
                    break;
                }
                case 0xE:{
                    if (cpu.quirks.shiftUsesVY) cpu.V[X] = cpu.V[Y];
                    std::uint8_t value = cpu.V[X];

                    cpu.V[X] = value << 1;
                    cpu.V[0xF] = (value & 0b1000'0000) >> 7;
                    break;
                }
                case 7:{
                    std::uint8_t result = cpu.V[Y] - cpu.V[X];
                    std::uint8_t carry = cpu.V[Y] >= cpu.V[X];

                    cpu.V[X] = result;
                    cpu.V[0xF] = carry;
                    break;
                }
                default:{
                    cpu.fault = CPUFault::UnknownOpcode;
                    return false;
                }
            }
            break;
        }

        case 0x9:{
            if (N != 0) {
                cpu.fault = CPUFault::UnknownOpcode;
                return false;
            }
            if (cpu.V[X] != cpu.V[Y]) cpu.pc +=2;
            break;
        }

        case 0xA:{
            cpu.I = NNN;
            break;
        }

        case 0xB:{
            if (cpu.quirks.jumpUsesVX) cpu.pc = cpu.V[X] + NNN;
            else cpu.pc = cpu.V[0] + NNN;
            break;
        }

        case 0xC:{
            cpu.V[X] = cpu.rng.nextByte() & NN;
            break;
        }
            
        case 0xD:{
            if (cpu.quirks.displayWait) {
                cpu.drawReady = false;
                cpu.drawWaiting = false;
            }
        
            std::uint8_t x_coord = cpu.V[X] % WIDTH;
            std::uint8_t y_coord = cpu.V[Y] % HEIGHT;


            cpu.V[0xF] = 0;
            if (cpu.I + N > MEMORY_SIZE){
                cpu.fault = CPUFault::MemoryOutOfRange;
                return false;
            }

            drawSprite(cpu, x_coord, y_coord, N);

            break;
        }

        case 0xE: {
            if (NN != 0x9E && NN != 0xA1) {
                cpu.fault = CPUFault::UnknownOpcode;
                return false;
            }

            std::uint8_t key = cpu.V[X] & 0x0F;
            bool pressed = cpu.keys[key];

            if (NN == 0x9E && pressed) {
                cpu.pc += 2;
            }
            else if (NN == 0xA1 && !pressed) {
                cpu.pc += 2;
            }

            break;
        }

        case 0xF:{
            return execute0xF(cpu, X, NN);
            break;
        }


        default:{
            cpu.fault = CPUFault::UnknownOpcode;
            return false;
        }
    }
    
    return true;
}

void tickTimers(CPU& cpu){
    if (cpu.delayTimer > 0) cpu.delayTimer--;
    if (cpu.soundTimer > 0) cpu.soundTimer--;
}

void handleKeyPress(CPU& cpu){
    if (!cpu.waitingForKey) return;

    if (!cpu.keyLatched) {
        for (int i = 0; i < 16; i++) {
            if (cpu.keyPressed[i]) {
                cpu.latchedKey = i;
                cpu.keyLatched = true;
                cpu.keyPressed[i] = false;
                break;
            }
        }
    }

    if (cpu.keyLatched && !cpu.keys[cpu.latchedKey]) {
        cpu.V[cpu.keyRegister] = cpu.latchedKey;
        cpu.waitingForKey = false;
        cpu.keyLatched = false;
    }
}

CPU::CPU()
    : initialSeed(Xorshift32::generateSeed()),
      rng(initialSeed) {

    for (size_t i = 0; i < FONT_SIZE; i++) {
        memory[FONT_START + i] = FONT[i];
    }
}

bool setQuirks(CPU& cpu, const std::string& preset){
    if (preset == "chip8"){
        cpu.quirks.shiftUsesVY = true;
        cpu.quirks.loadStoreIncrementsI = true;
        cpu.quirks.clipSprites = true;
        cpu.quirks.jumpUsesVX = false;
        cpu.quirks.logicResetsVF = true;
        cpu.quirks.displayWait = true;
    }
    else if (preset == "chip48" || preset == "schip"){
        cpu.quirks.shiftUsesVY = false;
        cpu.quirks.loadStoreIncrementsI = false;
        cpu.quirks.clipSprites = true;
        cpu.quirks.jumpUsesVX = true;
        cpu.quirks.logicResetsVF = false;
        cpu.quirks.displayWait = false;
    }
    else if (preset == "custom"){
        cpu.quirks.shiftUsesVY = false;
        cpu.quirks.loadStoreIncrementsI = false;
        cpu.quirks.clipSprites = false;
        cpu.quirks.jumpUsesVX = false;
        cpu.quirks.logicResetsVF = false;
        cpu.quirks.displayWait = false;

    }
    else{
        return false;
    }
    return true;
}
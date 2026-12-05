#include "cpu.hpp"
#include <fstream>
#include <iostream>

bool loadROM(CPU& cpu, const char* filename){
    std::ifstream fin(filename, std::ios::binary);

    if (!fin) {
        std::cout << "Failed to open ROM\n";
        return false;
    }

    fin.read(reinterpret_cast<char*>(&cpu.memory[PROGRAM_START]), MEMORY_SIZE - PROGRAM_START);

    std::streamsize bytesRead = fin.gcount();

    if (bytesRead == 0) {
        std::cout << "ROM is empty\n";
        return false;
    }

    cpu.romEnd = PROGRAM_START + bytesRead;
    std::cout << "ROM loaded: " << bytesRead << " bytes\n";

    
    return true;
}

bool executeInstruction(CPU& cpu){
    if (cpu.pc < PROGRAM_START || cpu.pc + 1 >= cpu.romEnd) {
        return false;
    }

    std::uint16_t opcode = (cpu.memory[cpu.pc] << 8) | cpu.memory[cpu.pc + 1];
    cpu.pc += 2;

    std::uint8_t family = (opcode & 0xF000) >> 12;
    std::uint8_t X = (opcode & 0x0F00) >> 8;
    std::uint8_t Y = (opcode & 0x00F0) >> 4;
    std::uint8_t N = (opcode & 0x000F);

    std::uint8_t NN = opcode & 0x00FF;
    std::uint16_t NNN = opcode & 0x0FFF;


    switch(family){

        case 0x0:{
            if (opcode == 0x00E0)
            {
                for (int y = 0; y < HEIGHT; y++)
                {
                    for (int x = 0; x < WIDTH; x++)
                    {
                        cpu.disp[y][x] = 0;
                    }
                }
            }
            break;
        }

        case 0x1:{
            cpu.pc = NNN;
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

        case 0xA:{
            cpu.I = NNN;
            break;
        }
            
        case 0xD:{
            uint8_t x_coord = cpu.V[X] % WIDTH;
            uint8_t y_coord = cpu.V[Y] % HEIGHT;


            cpu.V[0xF] = 0;
            if (cpu.I + N > MEMORY_SIZE){
                return false;
            }

            for (int i=0; i<N; i++){
                
                uint8_t val = cpu.memory[cpu.I + i];
                
                for (int pos = 7; pos >= 0; pos--){
                    int screenX = (x_coord + (7 - pos)) % WIDTH;
                    int screenY = (y_coord + i) % HEIGHT;

                    uint8_t spriteBit = (val >> pos) & 1;
            
                    if (spriteBit == 1 && cpu.disp[screenY][screenX] == 1) {
                        cpu.V[0xF] = 1;
                    }

                    cpu.disp[screenY][screenX] ^= spriteBit;
                }
            }

            break;
        }
    }
    
    return true;
}